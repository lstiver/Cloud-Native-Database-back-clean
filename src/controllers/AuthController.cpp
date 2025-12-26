#include "controllers/AuthController.h"
#include "utils/JwtUtils.h"
#include "utils/PasswordUtils.h"
#include <crow/json.h>

void AuthController::setupRoutes(crow::App<crow::CORSHandler>& app) {
    CROW_ROUTE(app, "/auth/login").methods("POST"_method)([this](const crow::request& req) {
        return this->login(req);
    });
    CROW_ROUTE(app, "/logout").methods("POST"_method)([this](const crow::request& req) {
        return this->logout(req);
    });
    CROW_ROUTE(app, "/getuserInfo").methods("POST"_method)([this](const crow::request& req) {
        return this->getuserinfo(req);
    });
    CROW_ROUTE(app, "/changepassword").methods("POST"_method)([this](const crow::request& req) {
        return this->changepassword(req);
    });
}

crow::response AuthController::login(const crow::request& req) {
    try {
        auto json = crow::json::load(req.body);
        if (!json || !json.has("account") || !json.has("password") || !json.has("role")) {
            crow::json::wvalue error;
            error["code"] = 400;
            error["msg"] = "参数错误";
            auto res = crow::response(200, error.dump());
            res.set_header("Content-Type", "application/json");
            return res;
        }

        string account = json["account"].s();
        string password = json["password"].s();
        string role = json["role"].s();

        string res_password = dbManager.getpasswordByAccount(account,role);
        if (res_password.empty()) {
            crow::json::wvalue error;
            error["code"] = 401;
            error["msg"] = role + "用户不存在";
            auto res = crow::response(200, error.dump());
            res.set_header("Content-Type", "application/json");
            return res;
        } else if (password != res_password){
            crow::json::wvalue error;
            error["code"] = 401;
            error["msg"] = "密码错误";
            auto res = crow::response(200, error.dump());
            res.set_header("Content-Type", "application/json");
            return res;
        }

        string token = JwtUtils::generateToken(account);
        if(token_manager.storeUserToken(account,token,86400)){
            cerr<<"储存token成功！"<<endl;
            cout<<token<<endl;
        } else{
            cerr<<"储存token失败！"<<endl;
        }
            
        crow::json::wvalue response;
        response["code"] = 200;
        response["msg"] = "登录成功";
        response["token"] = token;
        auto res = crow::response(response.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    } catch (const exception& e) {
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = "服务器内部错误";
        auto res = crow::response(500, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    }
}

crow::response AuthController::getuserinfo(const crow::request& req){
    try{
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
        
        crow::json::wvalue response;
        response["code"] = 200;
        response["data"] = dbManager.getuserinfo(account);
        auto res = crow::response(200, response.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    }catch(const exception& e){
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = "服务器内部错误: " + string(e.what());
        auto res = crow::response(500, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    }
}


crow::response AuthController::changepassword(const crow::request& req){
    try{
        auto json = crow::json::load(req.body);
        if (!json || !json.has("newPassword")) {
            crow::json::wvalue error;
            error["code"] = 400;
            error["msg"] = "缺少newPassword参数";
            auto res = crow::response(200, error.dump());
            res.set_header("Content-Type", "application/json");
            return res;
        }
        std::string newPassword = json["newPassword"].s();
        std::cout<<newPassword<<endl;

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
        
        crow::json::wvalue response;
        std::string result = dbManager.changepassword(account,newPassword);
        if(result == "success") {
            response["code"] = 200;
        } else{
            response["code"] = 500;
        }
        response["data"] = result;
        auto res = crow::response(200, response.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    }catch(const exception& e){
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = "服务器内部错误: " + string(e.what());
        auto res = crow::response(500, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    }
}


crow::response AuthController::logout(const crow::request& req){
    try {
        auto token = req.get_header_value("Authorization");
        if (token.empty()) {
            crow::json::wvalue error;
            error["code"] = 401;
            error["msg"] = "Unauthorized: Missing token";
            return crow::response(401, error.dump());
        }

            // 去掉 "Bearer " 前缀
        if(token.length() < 7){
            crow::json::wvalue error;
            error["code"] = 401;
            error["msg"] = "格式错误";
            cout<<"1"<<endl;
            return crow::response(401, error.dump());
        }

        token = token.substr(7);
        // 验证 Token
        std::string account = token_manager.validateUserToken(token);
        // 检查 Token 是否在redis中
        if(account.empty()){
            crow::json::wvalue error;
            error["code"] = 401;
            error["msg"] = "Unauthorized: Invalid token或者Token已失效";
            return crow::response(401, error.dump());
        }

        crow::json::wvalue response;
        response["code"] = 200;
        // 将 Token 删除
        token_manager.deleteUserToken(token);
        return crow::response(200, response.dump());
    } catch (const exception& e) {
        // 4. 捕获数据库或其他逻辑异常
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = "服务器内部错误: " + string(e.what());
        auto res = crow::response(500, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
    }
}