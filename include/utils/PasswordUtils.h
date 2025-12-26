#pragma once
#include <string>

class PasswordUtils {
public:
    // 验证密码
    static bool validatePassword(const std::string& inputPassword, const std::string& storedPassword);
};