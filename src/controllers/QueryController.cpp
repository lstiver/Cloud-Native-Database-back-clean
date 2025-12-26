#include "controllers/QueryController.h"

void QueryController::setupQueryRoutes(crow::App<crow::CORSHandler>& app, std::shared_ptr<Aws::S3::S3Client> awsClient) {
  CROW_ROUTE(app, "/query").methods("POST"_method)([this,awsClient](const crow::request& req) {
    try {
      auto token = req.get_header_value("Authorization");
      if (token.empty()) {
        return crow::response(401, "Unauthorized: Missing token");
      }
      // 去掉 "Bearer " 前缀
      if(token.length() < 7){
        crow::json::wvalue error;
        error["code"] = 401;
        error["msg"] = "格式错误";
        return crow::response(401, error.dump());
      }
      token = token.substr(7);
      // 验证 Token
      std::string account = token_manager.validateUserToken(token);
      if (account.empty()) {
        return crow::response(401, "Unauthorized: Invalid token");
      }
      auto json = crow::json::load(req.body);
      if (!json || !json.has("sqlquery") || !json.has("totalTime") || !json.has("bucket") || !json.has("pageNum")) {
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = "参数错误";
        auto res = crow::response(400, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
      }

      std::string sqlquery = json["sqlquery"].s();
      std::string database = json["bucket"].s();
      int totalTime = json["totalTime"].i();
      int pageNum = json["pageNum"].i();
      QueryResult result;
        
      // 检查缓存中是否已经有该账户的查询结果
      auto it = resultCache.find(sqlquery);
      if (it != resultCache.end()) {
        result = it->second;
      } else {
        // 缓存中没有，执行查询并缓存结果
        result = ExeQuery(sqlquery,account,database,totalTime,awsClient);
        resultCache[sqlquery] = result;
      }

      if(result.getinfo()!="success!"){
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = result.getinfo();
        auto res = crow::response(400, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
      }
      
      std::string str = dbManager.updatebilldata(account);
      if(str != "success") {
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = str;
        auto res = crow::response(500, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
      }
      auto fullResult = result.getresult();
      int totalRows = fullResult->num_rows();
      int startIndex = (pageNum - 1) * pageSize;
      int endIndex = std::min(startIndex + pageSize, totalRows);
      if (startIndex >= totalRows) {
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = "请求的页码超出范围";
        auto res = crow::response(400, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
      }
      std::shared_ptr<arrow::Table> paginatedTable = fullResult->Slice(startIndex, endIndex - startIndex);

      crow::json::wvalue response;
      response["code"] = 200;
      response["msg"] = result.getinfo();
      std::string bucket = account+"/"+database;
      response["data"] = translateResult(paginatedTable, bucket);
      response["total"] = totalRows;
      response["pageNum"] = pageNum;
      response["pageSize"] = pageSize;

      auto res = crow::response(200, response.dump());
      res.set_header("Content-Type", "application/json");
      return res;
    } catch (const exception& e) {
      crow::json::wvalue error;
      error["code"] = 500;
      error["msg"] = e.what();
      auto res = crow::response(500, error.dump());
      res.set_header("Content-Type", "application/json");
      return res;
    }
  });
}

QueryResult QueryController::ExeQuery(string& query, string& bucket, string& database, int& totalTime,std::shared_ptr<Aws::S3::S3Client> awsClient) {
  vector<string>col1;
  vector<string>col2;
  vector<string>column_name;
  high_resolution_clock::time_point beginTime = high_resolution_clock::now();

  //获得分解后的子查询
  string path = bucket + "/" + database;
  auto query_result = split_sparql_query(path, query,column_name); 
  int index = 0;
  vector<vector<QueryInfo>>selectQuery;
  for (const auto& row : query_result) {
    auto timeAndCost = getTimeAndCost(bucket, database, row, index,awsClient);
    selectQuery.emplace_back(std::move(timeAndCost));
    index++;
    cout<<"第"<<index<<"个子查询"<<endl;
  }
    cout<<index<<endl;
  //计算排列组合所有的可能情况
  auto perms = Descarte(std::move(selectQuery));

  double Cost = numeric_limits<double>::infinity();
  bool timeflag = false;
  unique_ptr<vector<QueryInfo>> min = nullptr;
  // 计算每种组合的总时间和总成本，选择小于totaltime的组合中cost最少的组合
  for (auto& perm : perms) {
    double queryTime = 0;
    double queryCost = 0;
    for (const auto& it : perm) {
      if (it.time > 0) {
        queryTime += it.time;
        queryCost += it.cost;
      } else {
      // 组合中有一个负时间值，跳出当前组合
        queryTime = queryCost = 0;
        break;
      }
    }
    if(queryTime < totalTime){
      timeflag = true;
      if(queryCost <= Cost){
        Cost = queryCost;
        min = make_unique<vector<QueryInfo>>(std::move(perm));
      }
    }
  }
  sort(min->begin(), min->end(), compareByTime);
  if(min == nullptr) {
    spdlog::error("子查询组合为空");
    exit(1);
  }
  getOrder(min);

  high_resolution_clock::time_point begin = high_resolution_clock::now();
  QueryResult result;
  set<string> tag;
  string subject,object;
  bool flag = false;
  if (true) {
    index = 0;
    if (min != nullptr) {
      for (const auto& it : *min){
        cout<<"==================================query"<<index<<"=================================="<<endl;
        subject = it.subject;
        object = it.object;

        if(subject.find("?") != string::npos && tag.count(subject) > 0){
            col1.emplace_back(subject);
            col2.emplace_back("subject");
        } else {
            col2.emplace_back(subject);
        }
          
        if(object.find("?") != string::npos && tag.count(object) > 0){
            col1.emplace_back(object);
            col2.emplace_back("object");
        } else {
          col2.emplace_back(object);
        }
                
        int method = 1;
        string keyName;
        keyName = database + "/" + it.keyName +".csv";
        cout<<"第"<<index+1<<"个查询"<<keyName<<endl;
        switch(method){
          //getObject
          case 1:{
            auto temp = getObject(bucket, keyName, awsClient, col2, it.size);
            if(index == 0){
              result = temp;
              flag = true;
            } else {
              result = merge(result, temp, col1,col2);
            }
            spdlog::info("Numbers of result: {}", result.getresult()->num_rows());
          high_resolution_clock::time_point overallEnd = high_resolution_clock::now();
          milliseconds overallTime = chrono::duration_cast<milliseconds>(overallEnd - begin);
          cout<<"getObject总耗时："<<overallTime.count()<<"ms"<<endl;
          break;  
          }
          //s3SelectIndex
          case 2:{
          auto temp = s3SelectbyIndex(bucket, keyName, awsClient, col2, it.start, it.end);
            // 使用迭代器循环删除不包含'?'的元素
            if(index == 0){
              result = temp;
            } else {
              for (auto it = col2.begin(); it != col2.end();) {
                 if (*it != "subject" && *it != "object" && it->find("?") == std::string::npos) {
                  it = col2.erase(it);  // 删除元素并更新迭代器
                } else {
                  ++it;  // 如果符合条件移动到下一个元素
                }
              }
              result = merge(result, temp, col1,col2);
            }
          }
            break;
          //s3Select
          case 3:{
            // high_resolution_clock::time_point begin = high_resolution_clock::now();
            auto temp = s3Select(bucket, keyName, awsClient, col2);
            // 使用迭代器循环删除不包含'?'的元素
            if(index == 0){
              result = temp;
            } else {
              for (auto it = col2.begin(); it != col2.end();) {
                 if (*it != "subject" && *it != "object" && it->find("?") == std::string::npos) {
                  it = col2.erase(it);  // 删除元素并更新迭代器
                } else {
                  ++it;  // 如果符合条件移动到下一个元素
                }
              }
              result = merge(result, temp, col1,col2);
            }
            break;
          }
          //getObjectByIndex
          case 4:{
           auto temp = getObjectbyIndex(bucket, keyName, awsClient, col2, it.start, it.end);
            if(index == 0){
              result = temp;
              flag = true;
            } else {
              result = merge(result, temp, col1,col2);
            }
            spdlog::info("Numbers of result: {}", result.getresult()->num_rows());
          high_resolution_clock::time_point overallEnd = high_resolution_clock::now();
          milliseconds overallTime = chrono::duration_cast<milliseconds>(overallEnd - begin);
          cout<<"getObjectbyIndex总耗时："<<overallTime.count()<<"ms"<<endl;
          }
            break;
          default:
            spdlog::error("query",index,"Error!");
        }
        index++;
        if(subject.find("?") != string::npos && tag.count(subject) == 0){
          tag.insert(subject);
          
        }
        if(object.find("?") != string::npos && tag.count(object)==0){
          tag.insert(object);
        }
        cout<<endl;
        col1.clear();
        col2.clear();
      }
    }
  } else {
      cout << "No valid combinations found" << endl;
  }
  
  shared_ptr<arrow::Table> tmp = result.getresult();
  if(index == 1 && flag) {
    if(subject.find("?") == string::npos) {
      tmp = filter(result.getresult(),subject,object,column_name);
    } else if(object.find("?") == string::npos){
      tmp = filter(result.getresult(),object,subject,column_name);
    }
  }
  int number = 0;
  if(tmp != nullptr) {
    number = tmp->num_rows();
  }
  index = tmp->num_columns();
  vector<int>columns;
  columns.reserve(index);
  auto colname = tmp->ColumnNames();
  for(const string& col : column_name){
    for(int i =0;i < index; i++){
      if(col == colname[i]) {
        columns.emplace_back(i);
      }
    }
  }
  result.setinfo("success!");
  result.setresult(tmp->SelectColumns(columns).ValueOrDie());
  spdlog::info("Numbers of result: {}", number);
  high_resolution_clock::time_point endTime = high_resolution_clock::now();
  milliseconds timeInterval = chrono::duration_cast<milliseconds>(endTime - begin);
  cout<<"总耗时："<<timeInterval.count()<<"ms"<<endl;
  return result;
}