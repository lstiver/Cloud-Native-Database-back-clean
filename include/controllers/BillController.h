#pragma once
#include <crow.h>
#include "crow/middlewares/cors.h"  // 确保包含 CORS 中间件头文件
#include "db/DatabaseManager.h"
#include "utils/HiredisUtils.h"
using namespace std;

class BillController {
private:
    DatabaseManager& dbManager;
    RedisSessionManager token_manager;
public:
    BillController(crow::App<crow::CORSHandler>& app, DatabaseManager& db) 
        : dbManager(db) 
    {
        setupRoutes(app);
    }

    void setupRoutes(crow::App<crow::CORSHandler>& app);
};