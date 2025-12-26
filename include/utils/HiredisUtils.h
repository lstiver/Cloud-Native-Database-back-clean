#pragma once
#include <string>
#include <hiredis/hiredis.h>
#include <stdexcept>
#include <iostream>

class RedisSessionManager {
public:
    RedisSessionManager(const std::string& prefix = "") 
        : keyPrefix(prefix.empty() ? "" : prefix + ":") {
        context = redisConnect("127.0.0.1", 6379);
        if (context == nullptr || context->err) {
            throw std::runtime_error("Redis连接失败: " + 
                std::string(context ? context->errstr : "无法连接"));
        }
    }

    ~RedisSessionManager() {
        redisFree(context);
    }

    // 验证码相关操作
    bool storeSMSCode(const std::string& phone, const std::string& code, int expire);
    bool getSMSCode(const std::string& phone, std::string& code);
    bool setSMSCodeUsed(const std::string& phone);
    bool isSMSCodeUsed(const std::string& phone);
    
    // Token相关操作
    bool storeUserToken(const std::string& userId, const std::string& token, int expire);
    std::string validateUserToken(const std::string& token);
    bool deleteUserToken(const std::string& token);

private:
    redisContext* context;
    std::string keyPrefix;

    std::string makeSMSCodeKey(const std::string& phone);
    std::string makeSMSUsedKey(const std::string& phone);
    std::string makeUserTokenKey(const std::string& token);
};