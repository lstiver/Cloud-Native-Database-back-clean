#include "controllers/BillController.h"

void BillController::setupRoutes(crow::App<crow::CORSHandler>& app) {
    CROW_ROUTE(app, "/billdata").methods("GET"_method)([this](const crow::request& req){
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
        crow::json::wvalue response;
        response["msg"] = "success!";
        response["data"] = dbManager.getbilldata(account);
        crow::response res(200,response.dump());
        res.add_header("Content-Type", "application/json");
        return res;
      } catch (const exception& e) {
        crow::json::wvalue error;
        error["code"] = 500;
        error["msg"] = "服务器内部错误";
        auto res = crow::response(500, error.dump());
        res.set_header("Content-Type", "application/json");
        return res;
      }
    });
}