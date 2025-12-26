#pragma once
#include <crow.h>
#include "crow/middlewares/cors.h"  // 确保包含 CORS 中间件头文件
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <set>
#include <algorithm>
#include <iterator>
#include <functional>
#include <leveldb/db.h>
#include "servies/translate.h"
#include "servies/sort.h"
#include "servies/query.h"
#include "servies/merge.h"
#include "servies/order.h"
#include "utils/QueryResult.h"
#include "utils/AwsClientUtils.h"
#include "utils/HiredisUtils.h"
#include "db/DatabaseManager.h"
using namespace std;

class QueryController{
private:
    int pageSize = 20;
    // 缓存查询结果，键为查询语句，值为查询到的文件夹列表
    std::unordered_map<std::string, QueryResult> resultCache;
    RedisSessionManager token_manager;
    DatabaseManager& dbManager;
    QueryResult ExeQuery(string& query, string& bucket, string& database, int& totalTime, std::shared_ptr<Aws::S3::S3Client> awsClient);
public:
    QueryController(crow::App<crow::CORSHandler>& app, std::shared_ptr<Aws::S3::S3Client> awsClient, DatabaseManager& db) 
        : dbManager(db) 
    {
        setupQueryRoutes(app,awsClient);
    }
    
    void setupQueryRoutes(crow::App<crow::CORSHandler>& app,std::shared_ptr<Aws::S3::S3Client> awsClient);
};