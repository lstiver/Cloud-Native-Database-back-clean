#include "servies/order.h"

void getOrder(unique_ptr<vector<QueryInfo>>& min){
    if (min->empty()) return;
    vector<QueryInfo> doQueriesData;
    doQueriesData.emplace_back((*min)[0]); // 第一个查询直接添加
    vector<QueryInfo> un_read((*min).begin() + 1, (*min).end()); // 剩下的查询
    set<string>queryTag;
    string subject = (*min)[0].subject;
    string object = (*min)[0].object;
    if(subject.find("?") != string::npos) queryTag.insert(subject);
    if(object.find("?") != string::npos) queryTag.insert(object);

    size_t index = (*min).size()-1;
    // 遍历查询
    for (; index > 0; --index) {
        bool matched = false;

        // 遍历剩下的查询
        for (size_t j = 0; j < index; ++j) {
            set<string> intersection_result;
            QueryInfo& other_query = un_read[j];
            subject = other_query.subject;
            object = other_query.object;
            set<string> other_query_variables;
            if(subject.find("?") != string::npos) other_query_variables.insert(subject);
            if(object.find("?") != string::npos) other_query_variables.insert(object);
            set_intersection(queryTag.begin(), queryTag.end(), 
                             other_query_variables.begin(), other_query_variables.end(),
                             inserter(intersection_result, intersection_result.begin()));

            // 完全相同的变量集
            if (other_query_variables == queryTag) {
                queryTag.insert(other_query_variables.begin(), other_query_variables.end());
                doQueriesData.emplace_back(other_query);
                un_read.erase(un_read.begin() + j);  // 尽量减少 erase 操作
                matched = true;
                break;
            }
            // 子集判断，检查是否是当前集合的子集
            else if (includes(queryTag.begin(), queryTag.end(), other_query_variables.begin(), other_query_variables.end())) {
                // queryTag.insert(other_query_variables.begin(), other_query_variables.end());
                doQueriesData.emplace_back(other_query);
                un_read.erase(un_read.begin() + j);
                matched = true;
                break;
            }
            // 交集判断
            else if (!intersection_result.empty()) {
                queryTag.insert(other_query_variables.begin(), other_query_variables.end());
                doQueriesData.emplace_back(other_query);
                un_read.erase(un_read.begin() + j);
                matched = true;
                break;
            }
        }

        // 如果没有匹配到查询，跳过该次循环
        if (!matched) {
          cout<<"未匹配到查询"<<endl;
          continue;
        }
    }

    // 打印结果
    min->clear();
    min->reserve(doQueriesData.size());
    for (auto& item : doQueriesData) {
        min->emplace_back(std::move(item)); // 显式移动
    }
    // // 将 doQueriesData 中的内容移动到 min 中
    // min->assign(std::make_move_iterator(doQueriesData.begin()),
    //             std::make_move_iterator(doQueriesData.end()));
    
}
// void getOrder(std::unique_ptr<std::vector<QueryInfo>>& min) {
//     if (min->empty()) return;

//     std::vector<QueryInfo> doQueriesData;
//     doQueriesData.emplace_back((*min)[0]); // 触发拷贝构造或移动构造

//     std::vector<QueryInfo> un_read(min->begin() + 1, min->end());
//     std::set<std::string> queryTag;

//     // 初始化 queryTag
//     auto& first = (*min)[0];
//     if (first.subject.find("?") != std::string::npos) queryTag.insert(first.subject);
//     if (first.object.find("?") != std::string::npos) queryTag.insert(first.object);

//     // 使用安全迭代逻辑
//     while (!un_read.empty()) {
//         bool matched = false;
//         for (auto it = un_read.begin(); it != un_read.end(); ++it) {
//             std::set<std::string> other_vars;
//             if (it->subject.find("?") != std::string::npos) other_vars.insert(it->subject);
//             if (it->object.find("?") != std::string::npos) other_vars.insert(it->object);

//             // 判断条件
//             if (other_vars == queryTag || std::includes(queryTag.begin(), queryTag.end(), other_vars.begin(), other_vars.end())) {
//                 queryTag.insert(other_vars.begin(), other_vars.end());
//                 doQueriesData.emplace_back(std::move(*it)); // 使用移动语义
//                 un_read.erase(it);
//                 matched = true;
//                 break;
//             }
//         }

//         if (!matched) {
//             std::cout << "未匹配到查询" << std::endl;
//             break; // 避免无限循环
//         }
//     }

//     // 移动数据到 min
//     min->clear();
//     min->reserve(doQueriesData.size());
//     for (auto& item : doQueriesData) {
//         min->emplace_back(std::move(item)); // 显式移动
//     }
// }