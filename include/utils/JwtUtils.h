#pragma once
#include <string>

class JwtUtils {
public:
    // 生成JWT令牌（示例用固定密钥，生产环境需替换为动态密钥）
    static std::string generateToken(const std::string& username);
    
    // 验证JWT令牌
    static bool validateToken(const std::string& token, std::string& username);
};