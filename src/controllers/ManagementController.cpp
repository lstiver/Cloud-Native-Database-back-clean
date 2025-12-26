#include "controllers/ManagementController.h"

void ManagementController::setupRoutes(crow::App<crow::CORSHandler>& app) {
    // 添加用户
    CROW_ROUTE(app, "/users").methods("POST"_method)([this](const crow::request& req) {
        return this->handleAddUser(req);
    });

    // 获取所有用户
    CROW_ROUTE(app, "/getAllUsers").methods("GET"_method)([this](const crow::request& req) {
        return this->handleGetAllUsers(req);
    });

    // 更新用户（带URL参数）
    CROW_ROUTE(app, "/updateuser").methods("PUT"_method)([this](const crow::request& req) {
        return this->handleUpdateUser(req);
    });

    // 删除用户（带URL参数）
    CROW_ROUTE(app, "/users/<string>").methods("DELETE"_method)([this](const crow::request& req, std::string account) {
        return this->handleDeleteUser(req, account);
    });

    // 获取用戶所有数据库信息
    CROW_ROUTE(app, "/getmetadata/<string>").methods("GET"_method)([this](const crow::request& req, std::string account) {
        return this->getmetadata(req, account);
    });
}

crow::response ManagementController::handleAddUser(const crow::request& req) {
    try {
        auto json = crow::json::load(req.body);
        if (!json || !json.has("phone") || !json.has("password") ||!json.has("role")) {
            auto res =  crow::response(400, "缺少必要参数");
            res.set_header("Content-Type", "application/json");
            return res;
        }
        
        std::string phone = json["phone"].s();
        std::string role = json["role"].s();
        std::string password = json["password"].s();
        
        // 检查是否已注册
        if(!dbManager.getpasswordByAccount(phone,"user").empty()){
            auto res = crow::response(400, "用户已注册");
            res.set_header("Content-Type", "application/json");
            return res;
        }
        
        std::string msg = dbManager.insertDataToMySQL(phone,password,role);
        if(msg == "success"){
            crow::json::wvalue response;
            response["code"] = 200;
            response["msg"] = "success";
            auto res = crow::response(200, response.dump());
            res.set_header("Content-Type", "application/json");
            return res;
        }
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = msg;
        auto res = crow::response(401, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    } catch (const std::exception& e) {
        return crow::response(500, e.what());
    }
}

crow::response ManagementController::handleGetAllUsers(const crow::request& req) {
    try {        
        crow::json::wvalue response;
        response["code"] = 200;
        response["data"] = dbManager.GetAllUser();
        auto res = crow::response(200, response.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    } catch (const std::exception& e) {
        return crow::response(500, e.what());
    }
}

crow::response ManagementController::handleUpdateUser(const crow::request& req) {
    try {
        // 解析请求体为 JSON
        auto json = crow::json::load(req.body);
        if (!json) {
            return crow::response(400, "Invalid JSON data");
        }

        // 验证必要的字段
        if (!json.has("phone") || !json.has("role")) {
            return crow::response(400, "Missing required fields");
        }

        std::string account = json["phone"].s();
        std::string role = json["role"].s();

        crow::json::wvalue response;
        response["code"] = 200;
        response["data"] = dbManager.updateRole(account,role);
        auto res = crow::response(200, response.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    }
    catch (const std::exception& e) {
        return crow::response(500, e.what());
    }
}

crow::response ManagementController::handleDeleteUser(const crow::request& req, std::string account) {
    try {        
        crow::json::wvalue response;
        response["code"] = 200;
        response["data"] = dbManager.deleteByAccount(account);
        auto res = crow::response(200, response.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    } catch (const std::exception& e) {
        return crow::response(500, e.what());
    }
}

crow::response ManagementController::getmetadata(const crow::request& req, std::string account) {
    try {        
        crow::json::wvalue response;
        response["code"] = 200;
        response["data"] = dbManager.getmetadata(account);
        auto res = crow::response(200, response.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    } catch (const std::exception& e) {
        return crow::response(500, e.what());
    }
}