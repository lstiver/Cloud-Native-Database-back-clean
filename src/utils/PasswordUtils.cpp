#include "utils/PasswordUtils.h"
#include <algorithm> 
#include <iostream>

bool PasswordUtils::validatePassword(const std::string& inputPassword, const std::string& storedPassword) {
    return inputPassword == storedPassword;
}