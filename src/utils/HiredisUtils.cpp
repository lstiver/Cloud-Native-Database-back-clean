#include "utils/HiredisUtils.h"

std::string RedisSessionManager::makeSMSCodeKey(const std::string& phone) {
    return keyPrefix + "sms:code:" + phone;
}

std::string RedisSessionManager::makeSMSUsedKey(const std::string& phone) {
    return keyPrefix + "sms:used:" + phone;
}

std::string RedisSessionManager::makeUserTokenKey(const std::string& token) {
    return keyPrefix + "user:token:" + token;
}

bool RedisSessionManager::storeSMSCode(const std::string& phone, const std::string& code, int expire) {
    std::string codeKey = makeSMSCodeKey(phone);
    std::string usedKey = makeSMSUsedKey(phone);
    
    redisReply* reply = (redisReply*)redisCommand(context,
        "MULTI\n"
        "SET %s %s\n"
        "EXPIRE %s %d\n"
        "SET %s 0\n"
        "EXPIRE %s %d\n"
        "EXEC",
        codeKey.c_str(), code.c_str(),
        codeKey.c_str(), expire,
        usedKey.c_str(),
        usedKey.c_str(), expire);
    
    bool success = (reply != nullptr && reply->type != REDIS_REPLY_ERROR);
    freeReplyObject(reply);
    return success;
}

bool RedisSessionManager::getSMSCode(const std::string& phone, std::string& code) {
    redisReply* reply = (redisReply*)redisCommand(context, 
        "GET %s", makeSMSCodeKey(phone).c_str());
    
    if (reply && reply->type == REDIS_REPLY_STRING) {
        code = reply->str;
        freeReplyObject(reply);
        return true;
    }
    
    freeReplyObject(reply);
    return false;
}

bool RedisSessionManager::setSMSCodeUsed(const std::string& phone) {
    redisReply* reply = (redisReply*)redisCommand(context,
        "SET %s 1", makeSMSUsedKey(phone).c_str());
    
    bool success = (reply != nullptr && reply->type != REDIS_REPLY_ERROR);
    freeReplyObject(reply);
    return success;
}

bool RedisSessionManager::isSMSCodeUsed(const std::string& phone) {
    redisReply* reply = (redisReply*)redisCommand(context,
        "GET %s", makeSMSUsedKey(phone).c_str());
    
    if (reply && reply->type == REDIS_REPLY_STRING) {
        bool used = std::string(reply->str) == "1";
        freeReplyObject(reply);
        return used;
    }
    
    freeReplyObject(reply);
    return false;
}

bool RedisSessionManager::storeUserToken(const std::string& userId, const std::string& token, int expire) {
    std::string tokenKey = makeUserTokenKey(token);
    
    redisReply* reply = (redisReply*)redisCommand(context,
        "SET %s %s EX %d", tokenKey.c_str(), userId.c_str(), expire);
    
    bool success = (reply != nullptr && reply->type != REDIS_REPLY_ERROR);
    freeReplyObject(reply);
    return success;
}

std::string RedisSessionManager::validateUserToken(const std::string& token) {
    redisReply* reply = (redisReply*)redisCommand(context,
        "GET %s", makeUserTokenKey(token).c_str());
    
    if (reply && reply->type == REDIS_REPLY_STRING) {
        std::string userId = reply->str;
        freeReplyObject(reply);
        return userId;
    }
    
    freeReplyObject(reply);
    return "";
}

bool RedisSessionManager::deleteUserToken(const std::string& token) {
    redisReply* reply = (redisReply*)redisCommand(context,
        "DEL %s", makeUserTokenKey(token).c_str());
    
    bool success = (reply != nullptr && reply->type == REDIS_REPLY_INTEGER && reply->integer == 1);
    freeReplyObject(reply);
    return success;
}