#include "servies/translate.h"

bool compareByTime(const QueryInfo& a, const QueryInfo& b) {
    return a.time < b.time;
}

// 打开 LevelDB 数据库
leveldb::DB* openLevelDB(const string& dbPath) {
    leveldb::DB* db;
    leveldb::Options options;
    options.create_if_missing = false;
    leveldb::Status status = leveldb::DB::Open(options, dbPath, &db);
    if (!status.ok() || db == nullptr) {
        spdlog::error("Failed to open database at {}. Error: {}", dbPath, status.ToString());
        exit(1);
    }
    return db;
}

vector<vector<string>> split_sparql_query(string& bucket, string& query, vector<string>& column_name) {
  string dbPath = "../../S3Upload/data/" + bucket + "/index";
  cout<<dbPath<<endl;
  // 打开levedb
  leveldb::DB* db = openLevelDB(dbPath);
  vector<vector<string>> query_result;
    
  size_t openBrace = query.find('{');  
  size_t closeBrace = query.find('}');
  if (openBrace != string::npos && closeBrace != string::npos) {
    // 提取 { 之前的内容
    string beforeBrace = query.substr (0, openBrace);
    size_t start = beforeBrace.find_first_not_of ("\t\n");
    size_t end = beforeBrace.find_last_not_of ("\t\n");
    if (start != string::npos && end != string::npos) {
      beforeBrace = beforeBrace.substr (start, end - start + 1);
      stringstream ss(beforeBrace);
      string token;
      while (ss >> token) {
        if (token[0] == '?') {
            column_name.emplace_back(token);
          }
        }
      }
    // 提取 {} 内的内容
    string insideBrace = query.substr (openBrace + 1, closeBrace - openBrace - 1);
    stringstream ss (insideBrace);
    string part;
    while (getline (ss, part, '\n')) {
      start = part.find_first_not_of ("\t\n");
      end = part.find_last_not_of (". ");
      if (start != string::npos && end != string::npos) {
        part = part.substr (start, end - start + 1);
        // cout<<part<<endl;
        if (!part.empty ()) {
          istringstream stream(part);
          vector<string> tmp;
          int i = 0;
          bool flag1 = false;
          bool flag2 = false;
          string word;
          leveldb::Status status;
          
          while (stream >> word) {
            // cout<<word<<endl;
            if (!word.empty() && word[0] == '?') {
              if (i == 0) {
                flag1 = true;
              } else {
                flag2 = true;
              }
            } else {
              // 确保字符串长度足够进行截取
              if (word.length() >= 2) {
                word = word.substr(1, word.length() - 2);
              }
              string t;
              status = db->Get(leveldb::ReadOptions(), word, &t);
              if (!status.ok()) {
                word = "<" + word + ">";
                status = db->Get(leveldb::ReadOptions(), word, &t);
              }
              if (status.ok()) {
                word = t;
              } else {
                cerr << "Key:" << word << " not found." << endl;
                std::cerr << "Failed to get value: " << status.ToString() << std::endl;
                // 不直接退出，可选择跳过当前子查询或进行其他处理
                continue; 
              }
            }
            tmp.emplace_back(word);
            i++;
          }

          string sql;
          if (flag1 && flag2) {
            sql = "SELECT * FROM s3object s";
            tmp.emplace_back("");
          } else if (flag1) {
            if (tmp.size() > 2) {
              sql = "SELECT s.subject FROM s3object s WHERE s.object = '" + tmp[2] + "'";
              tmp.emplace_back(tmp[2]);
            }
          } else {
            if (tmp.size() > 0) {
              sql = "SELECT s.subject FROM s3object s WHERE s.subject = '" + tmp[0] + "'";
              tmp.emplace_back(tmp[0]);
            }
          }
          if (!sql.empty()) {
            tmp.emplace_back(sql);
            cout<<sql<<endl;
            query_result.emplace_back(tmp);
          }
        }
      }
    }
  }
  delete db;
  return query_result;
}

vector<QueryInfo> getTimeAndCost(const string &bucket, 
                                 const string &database,
                                 const vector<string> & row, 
                                 int index, 
                                 shared_ptr<Aws::S3::S3Client> awsClient){
  auto[size,start,end] = getRange(bucket,database,row[1],row[3],awsClient);
  size_t total=0; //用来记录查询totallength
  vector<QueryInfo>time_and_cost;
  // 根据获得的size，start，end来估算cost和time
  if(end == 0){
    total = size;
  } else {
    total = end -start;
  }
  double totallength = static_cast<float>(total)/1024/1024/1024;

  QueryInfo query1;
  query1.subject = row[0];
  query1.object = row[2];
  query1.keyName = row[1];
  query1.size = size;
  query1.start = start;
  query1.end = end;
   
  query1.method= 1;  // Using integer values for keys to represent "getObject"
  query1.time = size * 0.0000675351;
  query1.cost = 0;
  query1.index = index;
  time_and_cost.emplace_back(query1);

  query1.method= 2;  // Using integer values for keys to represent "s3SelectIndex"
  query1.time = total * 0.0000132183;
  query1.cost = totallength * (0.002 + 0.0007) + 0.002 * totallength;
  if (end > 0) {
      time_and_cost.emplace_back(query1);
  }

  query1.method= 3;  // Using integer values for keys to represent "s3Select"
  query1.time = size * 0.0000440919;
  query1.cost = totallength * 0.0007 + 0.002 * (size / 1024 / 1024 / 1024);
  time_and_cost.emplace_back(query1);

  query1.method= 4;  // Using integer values for keys to represent "getObjectByIndex"
  query1.time = total * 0.0000168287;
  query1.cost = 0;
  if (end > 0) {
      time_and_cost.emplace_back(query1);
  }
   for (const auto& query : time_and_cost) {
        cout << "key: " << query.method << ", time: " << query.time << ", cost: " << query.cost << ", index: " << query.index << endl;
    }
    cout << "Total: " << total << endl;
  return time_and_cost;;
}

crow::json::wvalue translateResult(shared_ptr<arrow::Table> table,string& bucket) {
    // 打开LevelDB数据库
    const string dbPath = "../../S3Upload/data/" + bucket + "/result_index";
    leveldb::DB* db = openLevelDB(dbPath);

    crow::json::wvalue result;
    // 存储列名
    const int64_t num_columns = table->num_columns();
    crow::json::wvalue column_names = crow::json::wvalue::list();
    for (int64_t i = 0; i < num_columns; ++i) {
        column_names[i] = table->field(i)->name();
    }
    result["columns"] = move(column_names);

    // 存储行数据
    const int64_t num_rows = table->num_rows();
    const int num_threads = thread::hardware_concurrency();
    vector<thread> threads;
    mutex json_mutex; // 保护 JSON 数据
    vector<crow::json::wvalue> row_data(num_rows);

    // 定义线程处理函数
    auto processRows = [&](int64_t start_row, int64_t end_row) {
        leveldb::ReadOptions read_options; // 每个线程独立的ReadOptions
        for (int64_t row = start_row; row < end_row; ++row) {
            crow::json::wvalue row_json;
            for (int64_t col = 0; col < num_columns; ++col) {
                auto column = table->column(col);
                std::string colname = table->field(col)->name();
                int64_t row_in_chunk = row;
                for (int64_t chunk_idx = 0; chunk_idx < column->num_chunks(); ++chunk_idx) {
                    auto chunk = column->chunk(chunk_idx);
                    if (row_in_chunk < chunk->length()) {
                        auto scalar = chunk->GetScalar(row_in_chunk).ValueOrDie();
                        string value;
                        leveldb::Status s = db->Get(read_options, scalar->ToString(), &value);
                        if (s.ok()) {
                            row_json[colname] = value;
                        } else {
                            row_json[colname] = "[ERROR]";
                        }
                        break;
                    } else {
                        row_in_chunk -= chunk->length();
                    }
                }
            }
            {
                lock_guard<mutex> lock(json_mutex);
                row_data[row] = move(row_json);
            }
        }
    };

    // 分配行区间到线程
    const int64_t rows_per_thread = num_rows / num_threads;
    for (int i = 0; i < num_threads; ++i) {
        const int64_t start = i * rows_per_thread;
        const int64_t end = (i == num_threads - 1) ? num_rows : start + rows_per_thread;
        threads.emplace_back(processRows, start, end);
    }

    // 等待所有线程完成
    for (auto& t : threads) {
        t.join();
    }

    crow::json::wvalue rows = crow::json::wvalue::list();
    for (size_t i = 0; i < row_data.size(); ++i) {
        rows[i] = move(row_data[i]);
    }
    result["rows"] = move(rows);

    delete db;
    return result;
}

void printResult(const shared_ptr<arrow::Table> table, string& bucket) {
    // 打开LevelDB数据库
    const string dbPath = "/data/"+bucket+"/index";
    leveldb::DB* db = openLevelDB(dbPath);

    // 输出列名（单线程部分）
    const int64_t num_columns = table->num_columns();
    for (int64_t i = 0; i < num_columns; ++i) {
        cout << table->field(i)->name() << " ";
    }
    cout << endl;

    // 多线程处理行数据
    const int64_t num_rows = table->num_rows();
    const int num_threads = thread::hardware_concurrency();
    vector<thread> threads;
    mutex cout_mutex; // 保护cout

    // 定义线程处理函数
    auto processRows = [&](int64_t start_row, int64_t end_row) {
        leveldb::ReadOptions read_options; // 每个线程独立的ReadOptions
        for (int64_t row = start_row; row < end_row; ++row) {
            stringstream row_output;
            for (int64_t col = 0; col < num_columns; ++col) {
                auto column = table->column(col);
                int64_t row_in_chunk = row;
                for (int64_t chunk_idx = 0; chunk_idx < column->num_chunks(); ++chunk_idx) {
                    auto chunk = column->chunk(chunk_idx);
                    if (row_in_chunk < chunk->length()) {
                        auto scalar = chunk->GetScalar(row_in_chunk).ValueOrDie();
                        string value;
                        leveldb::Status s = db->Get(read_options, scalar->ToString(), &value);
                        if (s.ok()) {
                            row_output << value << " ";
                        } else {
                            row_output << "[ERROR] ";
                        }
                        break;
                    } else {
                        row_in_chunk -= chunk->length();
                    }
                }
            }

            // 加锁输出整行
            {
                lock_guard<mutex> lock(cout_mutex);
                cout << row_output.str() << endl;
            }
        }
    };

    // 分配行区间到线程
    const int64_t rows_per_thread = num_rows / num_threads;
    for (int i = 0; i < num_threads; ++i) {
        const int64_t start = i * rows_per_thread;
        const int64_t end = (i == num_threads - 1) ? num_rows : start + rows_per_thread;
        threads.emplace_back(processRows, start, end);
    }

    // 等待所有线程完成
    for (auto& t : threads) {
        t.join();
    }

    delete db;
}

// vector<vector<string>> get_query(string& bucket, string& str, vector<string>& column_name){
//   string dbPath = "/data/" + bucket + "/index";
//   // 打开levedb
//   leveldb::DB* db = openLevelDB(dbPath);

//   istringstream query(str);
//   string line;
//   vector<string> column;
//   vector<vector<string>> query_result;
//   int index = 0;
  
//   /*这段代码是取出查询列名的*/
//   getline(query,line);
  
//   istringstream stream(line);
//   string word;
//   if (stream >> word) {// 跳过第一个单词
//     while (stream >> word) {// 开始读取剩下的单词
//       column.emplace_back(word);
//     }
//   }
//   getline(query, line);

//   /*对剩下的子查询做分解*/
//   while (getline(query, line)) {
//     cout<<line<<endl;
//     int length = line.length();
//     if(length<=2){
//       break;
//     }
    // line.erase(line.length()-2,2);  //消除每一行的' .'
    // istringstream stream(line);
    // vector<string>tmp; 
    // int i=0;
    // bool flag1 = false;
    // bool flag2 = false;
    // while (stream >> word) {
    //   cout<<word<<endl;
    //   if(!word.empty() && word[0] == '?'){
    //     if(i == 0) {
    //       flag1 = true;
    //     } else{
    //       flag2 = true;
    //     }
    //   } else{
    //     word = word.substr(1, word.length() - 2);
    //     string t;
    //     status = db->Get(leveldb::ReadOptions(), word, &t); 
    //     if (status.ok()) {
    //       word = t;
    //     } else {
    //       word = "<"+word+">";
    //       status = db->Get(leveldb::ReadOptions(), word, &t); 
    //       if (status.ok()) {
    //         word = t;
    //       } else {
    //         cerr << "Key:" << word <<" not found." << endl;
    //         exit(1);
    //       }
            
    //     }
    //   }
    //   tmp.emplace_back(word);//存的顺序是subject，predicate，object
    //   i++;
    // }
    // string sql;
    // if(flag1&&flag2){
    //   sql = "SELECT * FROM s3object s";
    //   tmp.emplace_back(string());
    // } else if(flag1){
    //   sql = "SELECT s.subject FROM s3object s WHERE s.object = '" + tmp[2] + "'";
    //   tmp.emplace_back(tmp[2]);
    // } else {
    //   sql = "SELECT s.subject FROM s3object s WHERE s.subject = '" + tmp[0] + "'";
    //   tmp.emplace_back(tmp[0]);
    // }
    // tmp.emplace_back(sql);
    // //存入sql子查询
    // query_result.emplace_back(tmp);
  // }
//   delete db;
//   return query_result;
// }

// void printResult(const shared_ptr<arrow::Table> table) {
//   int64_t num_columns = table->num_columns();
// int64_t num_rows = table->num_rows();
// // string dbPath = "/home/ec2-user/s3/S3C++/index";
// string dbPath = "/data/watdiv500m/result_index";

//   // 打开levedb
//   leveldb::DB* db;
//   leveldb::Options options;
//   options.create_if_missing = true;
//   leveldb::Status status = leveldb::DB::Open(options, dbPath, &db);
//   if (!status.ok()) {
//     spdlog::error("Failed to open LevelDB: {}", status.ToString());
//     exit(1);
// }
//   if (db == nullptr) {
//     spdlog::error("Database object is null.");
//     exit(1);
// }
// for (int64_t i = 0; i < num_columns; ++i){
//   auto column_name = table->field(i)->name();
//   cout<<column_name<<" ";
// }
// cout<<endl;
// // 遍历每一行
// for (int64_t row = 0; row < num_rows; ++row) {
//     for (int64_t i = 0; i < num_columns; ++i) {
//         // 获取每一列
//         auto column = table->column(i);
        
//         // 确定 row 所在的 chunk
//         int64_t row_in_chunk = row;
//         for (int64_t chunk_index = 0; chunk_index < column->num_chunks(); ++chunk_index) {
//             auto chunked_array = column->chunk(chunk_index);

//             // 检查 row_in_chunk 是否在当前 chunk 的范围内
//             if (row_in_chunk < chunked_array->length()) {
//                 // 获取标量值
//                 auto result = chunked_array->GetScalar(row_in_chunk);
                
//                 if (result.ok()) {
//                     auto scalar = result.ValueOrDie();
//                     string t;
//                     auto status = db->Get(leveldb::ReadOptions(), scalar->ToString(), &t); 
//                     // 打印列名和该行值
//                     cout << t << " ";
//                 } else {
//                     cerr << "Error: " << result.status().ToString() << endl;
//                 }
//                 break;  // 找到对应 chunk，跳出循环
//             } else {
//                 // row_in_chunk 不在当前 chunk 中，减去当前 chunk 的长度，继续查找
//                 row_in_chunk -= chunked_array->length();
//             }
//         }
//     }
//     cout<<endl;
//   }
//   delete db;
// }