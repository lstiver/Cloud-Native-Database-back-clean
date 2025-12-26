#include "utils/SMSVerification.h"
#include "crow/middlewares/cors.h"  // 确保包含 CORS 中间件头文件
#include <crow.h>
#include "db/DatabaseManager.h"
#include <unordered_map>
#include <mutex>

class RegisterController {
private:
    SMSVerification smsVerifier;  // 短信验证模块
    DatabaseManager& dbManager;

public:
    RegisterController(crow::App<crow::CORSHandler>& app, DatabaseManager& db) 
    : smsVerifier(6, 5), dbManager(db)  {
        setupRoutes(app);
    } // 6位验证码，5分钟有效期
    
    // 设置路由
    void setupRoutes(crow::App<crow::CORSHandler>& app);
    
    // 获取验证码接口
    crow::response getVerificationCode(const crow::request& req);
    
    // 注册接口
    crow::response registerUser(const crow::request& req);
};