#pragma once
#include <crow.h>
#include "crow/middlewares/cors.h"  // 确保包含 CORS 中间件头文件
#include "db/DatabaseManager.h"
#include "utils/HiredisUtils.h"
using namespace std;

class AuthController {
private:
    DatabaseManager& dbManager;
    RedisSessionManager token_manager;
public:
    AuthController(crow::App<crow::CORSHandler>& app, DatabaseManager& db) 
        : dbManager(db) 
    {
        setupRoutes(app);
    }

    void setupRoutes(crow::App<crow::CORSHandler>& app);

    crow::response login(const crow::request& req);
    crow::response logout(const crow::request& req);
    crow::response getuserinfo(const crow::request& req);
    crow::response changepassword(const crow::request& req);
};