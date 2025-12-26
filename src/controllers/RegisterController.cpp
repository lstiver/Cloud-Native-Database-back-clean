#include "controllers/RegisterController.h"
#include <regex>

// bool RegisterController::isValidPhoneNumber(const std::string& phone) {
//     // 简单验证中国大陆手机号
//     std::regex pattern("^1[3-9]\\d{9}$");
//     return std::regex_match(phone, pattern);
// }

// bool RegisterController::isPasswordStrong(const std::string& password) {
//     // 至少8位，包含大小写字母和数字
//     if (password.length() < 8) return false;
    
//     bool hasUpper = false, hasLower = false, hasDigit = false;
//     for (char c : password) {
//         if (isupper(c)) hasUpper = true;
//         if (islower(c)) hasLower = true;
//         if (isdigit(c)) hasDigit = true;
//     }
    
//     return hasUpper && hasLower && hasDigit;
// }

void RegisterController::setupRoutes(crow::App<crow::CORSHandler>& app) {
    CROW_ROUTE(app, "/auth/getCaptcha").methods("POST"_method)(
        [this](const crow::request& req) {
            return this->getVerificationCode(req);
        });
    
    CROW_ROUTE(app, "/auth/register").methods("POST"_method)(
        [this](const crow::request& req) {
            return this->registerUser(req);
        });
}

crow::response RegisterController::getVerificationCode(const crow::request& req) {
    try {
        auto json = crow::json::load(req.body);
        if (!json || !json.has("phone")) {
            auto res =  crow::response(400, "缺少手机号参数");
            res.set_header("Content-Type", "application/json");
            return res;
        }
        
        std::string phone = json["phone"].s();
        
        // 发送验证码
        if (smsVerifier.sendVerificationCode(phone)) {
            crow::json::wvalue response;
            response["code"] = 200;
            response["msg"] = "验证码发送成功";
            auto res = crow::response(200, response.dump());
            res.set_header("Content-Type", "application/json");
            return res;
        } else {
            auto res = crow::response(429, "验证码发送过于频繁");
            res.set_header("Content-Type", "application/json");
            return res;
        }
    } catch (const std::exception& e) {
        return crow::response(500, "服务器内部错误");
    }
}

crow::response RegisterController::registerUser(const crow::request& req) {
    try {
        auto json = crow::json::load(req.body);
        if (!json || !json.has("phone") || !json.has("captcha") || !json.has("password")) {
            auto res =  crow::response(400, "缺少必要参数");
            res.set_header("Content-Type", "application/json");
            return res;
        }
        
        std::string phone = json["phone"].s();
        std::string code = json["captcha"].s();
        std::string password = json["password"].s();
        
        // 验证验证码
        if (!smsVerifier.verifyCode(phone, code)) {
            auto res = crow::response(400, "验证码错误或已过期");
            res.set_header("Content-Type", "application/json");
            return res;
        }
        
        // 检查是否已注册
        if(!dbManager.getpasswordByAccount(phone,"user").empty()){
            auto res = crow::response(400, "用户已注册");
            res.set_header("Content-Type", "application/json");
            return res;
        }
        
        std::string msg = dbManager.insertDataToMySQL(phone,password,"user");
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