#pragma once
#include "crow/middlewares/cors.h"  // 确保包含 CORS 中间件头文件
#include <crow.h>
#include "db/DatabaseManager.h"
#include <string>

class ManagementController {
private:
    DatabaseManager& dbManager;
    crow::response handleAddUser(const crow::request& req);
    crow::response handleGetAllUsers(const crow::request& req);
    crow::response handleGetUser(const crow::request& req, std::string account);
    crow::response handleUpdateUser(const crow::request& req);
    crow::response handleDeleteUser(const crow::request& req, std::string account);
    crow::response getmetadata(const crow::request& req, std::string account);

public:
    ManagementController(crow::App<crow::CORSHandler>& app, DatabaseManager& db) 
    : dbManager(db)  {
        setupRoutes(app);
    } 
    // 设置路由
    void setupRoutes(crow::App<crow::CORSHandler>& app);
};    