#include "utils/SMSVerification.h"
#include <iostream>
#include <random>
#include <chrono>
#include <iomanip>
#include <thread>

// 构造函数实现
SMSVerification::SMSVerification(int length, int expiry) 
    : code_length(length), expiry_minutes(expiry) {
    if (code_length < 4 || code_length > 10) {
        throw std::invalid_argument("验证码长度应在4-10位之间");
    }
    if (expiry_minutes < 1 || expiry_minutes > 30) {
        throw std::invalid_argument("过期时间应在1-30分钟之间");
    }
}

// 生成随机验证码实现
std::string SMSVerification::generateCode() {
    std::random_device rd;  // 随机设备
    std::mt19937 gen(rd()); // 随机数引擎
    std::uniform_int_distribution<> dis(0, 9); // 均匀分布(0-9)

    std::string code;
    for (int i = 0; i < code_length; ++i) {
        code += std::to_string(dis(gen)); // 生成每位数字
    }
    return code;
}

// 模拟发送短信实现
void SMSVerification::simulateSendSMS(const std::string& phone, const std::string& code) {
    std::cout << "[短信模拟] 发送至 " << phone << ": 您的验证码是 " << code 
              << "，有效期 " << expiry_minutes << " 分钟\n";
}

// 发送验证码实现
bool SMSVerification::sendVerificationCode(const std::string& phone_number) {
    std::lock_guard<std::mutex> lock(mtx); // 线程安全锁

    // 检查是否已有未过期的验证码
    auto it = codes.find(phone_number);
    if (it != codes.end()) {
        auto now = std::chrono::system_clock::now();
        if (now < it->second.expiration_time && !it->second.used) {
            std::cout << phone_number << " 的验证码已发送，请稍后再试\n";
            return false;
        }
    }

    // 生成新验证码
    std::string code = generateCode();
    auto expiration = std::chrono::system_clock::now() + 
                     std::chrono::minutes(expiry_minutes);

    // 存储验证码
    codes[phone_number] = {code, expiration, false};

    // 模拟发送短信
    simulateSendSMS(phone_number, code);
    
    return true;
}

// 验证验证码实现
bool SMSVerification::verifyCode(const std::string& phone_number, const std::string& user_code) {
    std::lock_guard<std::mutex> lock(mtx); // 线程安全锁

    auto it = codes.find(phone_number);
    if (it == codes.end()) {
        std::cout << phone_number << " 没有找到验证码记录\n";
        return false;
    }

    auto& vc = it->second;
    auto now = std::chrono::system_clock::now();

    // 检查验证码状态
    if (now > vc.expiration_time) {
        std::cout << phone_number << " 的验证码已过期\n";
        return false;
    }

    if (vc.used) {
        std::cout << phone_number << " 的验证码已被使用\n";
        return false;
    }

    if (vc.code != user_code) {
        std::cout << phone_number << " 的验证码不正确\n";
        return false;
    }

    // 标记为已使用
    vc.used = true;
    return true;
}

// 清理过期验证码实现
void SMSVerification::cleanupExpiredCodes() {
    std::lock_guard<std::mutex> lock(mtx);
    auto now = std::chrono::system_clock::now();

    for (auto it = codes.begin(); it != codes.end(); ) {
        if (now > it->second.expiration_time) {
            it = codes.erase(it); // 删除过期验证码
        } else {
            ++it;
        }
    }
}

// 打印验证码信息实现(调试用)
void SMSVerification::printCodeInfo(const std::string& phone_number) {
    std::lock_guard<std::mutex> lock(mtx);
    auto it = codes.find(phone_number);
    if (it != codes.end()) {
        auto& vc = it->second;
        auto now = std::chrono::system_clock::now();
        auto remaining = std::chrono::duration_cast<std::chrono::seconds>(
            vc.expiration_time - now).count();

        std::cout << "手机号: " << phone_number << "\n"
                  << "验证码: " << vc.code << "\n"
                  << "剩余时间: " << remaining << " 秒\n"
                  << "状态: " << (vc.used ? "已使用" : "有效") << "\n";
    } else {
        std::cout << phone_number << " 没有找到验证码记录\n";
    }
}