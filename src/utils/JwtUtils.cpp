#include "utils/JwtUtils.h"
#include <jwt-cpp/jwt.h>  // 需要安装jwt-cpp库

// JWT密钥（示例用固定值，生产环境应从配置读取）
const std::string SECRET_KEY = "your_strong_secret_key_123!";

std::string JwtUtils::generateToken(const std::string& account) {
    auto token = jwt::create()
        .set_issuer("crow-server")
        .set_type("JWS")
        .set_payload_claim("account", jwt::claim(account))
        .set_expires_at(std::chrono::system_clock::now() + std::chrono::hours(24))
        .sign(jwt::algorithm::hs256{SECRET_KEY});
    return token;
}

bool JwtUtils::validateToken(const std::string& token, std::string& account) {
    try {
        auto decoded = jwt::decode(token);
        jwt::verify()
            .allow_algorithm(jwt::algorithm::hs256{SECRET_KEY})
            .with_issuer("crow-server")
            .verify(decoded);
        
        account = decoded.get_payload_claim("account").as_string();
        return true;
    } catch (...) {
        return false;
    }
}