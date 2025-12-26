#include <string>
#include <map>
#include <chrono>
#include <mutex>

class SMSVerification {
private:
    struct VerificationCode {
        std::string code;
        std::chrono::system_clock::time_point expiration_time;
        bool used;
    };

    std::map<std::string, VerificationCode> codes;
    std::mutex mtx;
    int code_length;
    int expiry_minutes;

    std::string generateCode();
    void simulateSendSMS(const std::string& phone, const std::string& code);

public:
    SMSVerification(int length = 6, int expiry = 5);
    
    bool sendVerificationCode(const std::string& phone_number);
    bool verifyCode(const std::string& phone_number, const std::string& user_code);
    void cleanupExpiredCodes();
    void printCodeInfo(const std::string& phone_number);
};