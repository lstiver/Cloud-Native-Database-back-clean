#include "db/DatabaseManager.h"

DatabaseManager::DatabaseManager(const std::string& server, const std::string& user, const std::string& password, const std::string& database) {
    try {
        driver = sql::mysql::get_mysql_driver_instance();
        sql = driver->connect(server, user, password);
        sql->setSchema(database);
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
    }
}

std::string DatabaseManager::getpasswordByAccount(const std::string& account, const std::string& role) {
        std::string result;
        try {
            std::string query = "SELECT password FROM user WHERE phonenumber = ? AND role = ?";
            sql::PreparedStatement *pstmt = sql->prepareStatement(query);
            pstmt->setString(1, account);
            pstmt->setString(2, role);

            sql::ResultSet *res = pstmt->executeQuery();
            if (res->next()) {
                result = res->getString("password");
            }

            delete res;
            delete pstmt;
        } catch (sql::SQLException &e) {
            std::cerr << "# ERR: SQLException in " << __FILE__;
            std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
            std::cerr << "# ERR: " << e.what();
            std::cerr << " (MySQL error code: " << e.getErrorCode();
            std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        }
        std::cout<<result<<std::endl;
        return result;
    }

// 插入数据到 MySQL 数据库的函数
std::string DatabaseManager::insertDataToMySQL(const std::string& phonenumber, const std::string& userPassword, const std::string& role) {
    std::string result;
    try {
        // 创建预编译语句
        sql::PreparedStatement *pstmt;
        pstmt = sql->prepareStatement("INSERT INTO user (phonenumber, password, role, createdtime) VALUES (?, ?, ?,CURDATE())");

        // 设置参数
        pstmt->setString(1, phonenumber);
        pstmt->setString(2, userPassword);
        pstmt->setString(3, role);

        // 执行插入操作
        pstmt->execute();

        // 释放资源
        delete pstmt;
        result = "success";
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        result = e.what();
    }
    return result;
}

//获取账单
crow::json::wvalue DatabaseManager::getbilldata(const std::string& account) {
    crow::json::wvalue result;
    try {
        std::string query = "SELECT year, month, cost, count FROM cost WHERE account = ?";
        sql::PreparedStatement *pstmt = sql->prepareStatement(query);
        pstmt->setString(1, account);

        sql::ResultSet *res = pstmt->executeQuery();
        int index = 0;
        while (res->next()) {
            crow::json::wvalue record_json;
            record_json["year"] = res->getInt("year");
            record_json["month"] = res->getInt("month");
            record_json["cost"] = static_cast<double>(res->getDouble("cost"));
            record_json["count"] = res->getInt("count");

            result[index++] = std::move(record_json);
        }
        
        delete res;
        delete pstmt;
        return result;
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        crow::json::wvalue error;
        error["error"] = e.what();
        return error;
    }
}

//每查询一次更新一次每月账单
std::string DatabaseManager::updatebilldata(const std::string& account){
    std::string result;
    try {
    std::unique_ptr<sql::PreparedStatement> pstmt(
        sql->prepareStatement(
            "INSERT INTO cost (account, year, month, cost, count) VALUES (?, YEAR(CURRENT_DATE), MONTH(CURRENT_DATE), 1.00, 1) "
            "ON DUPLICATE KEY UPDATE cost = cost + 1,"
            "count = count + 1"
        )
    );
    // 设置参数
    pstmt->setString(1, account);
    pstmt->executeUpdate();
    result = "success";
    } catch (sql::SQLException& e) {
        // 处理异常，例如记录日志或返回错误信息
        std::cerr << "Failed to prepare statement: " << e.what() << std::endl;
        result = e.what();
        // 根据具体情况决定是否返回或继续执行
    }
    return result;
}

//获取指定用户详细信息
crow::json::wvalue DatabaseManager::getuserinfo(const std::string& account) {
    crow::json::wvalue result;
    try {
        std::string query = "SELECT * FROM user WHERE phonenumber = ?";
        sql::PreparedStatement *pstmt = sql->prepareStatement(query);
        pstmt->setString(1, account);

        sql::ResultSet *res = pstmt->executeQuery();
        if (res->next()) {
            result["account"] = res->getString("phonenumber");
            result["password"] = res->getString("password");
            result["role"] = res->getString("role");
            result["created_at"] = res->getString("createdtime");
        }

        delete res;
        delete pstmt;
        return result;
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        crow::json::wvalue error;
        error["error"] = e.what();
        return error;
    }
}

//修改用户密码
std::string DatabaseManager::changepassword(const std::string& account,const std::string& newpassword){
    std::string result;
    try {
        // 创建预编译语句
        sql::PreparedStatement *pstmt;
        pstmt = sql->prepareStatement("UPDATE user SET password =? WHERE phonenumber =?");

        // 设置参数
        pstmt->setString(1, newpassword);
        pstmt->setString(2, account);

        // 执行删除操作
        pstmt->execute();
            
        // 释放资源
        delete pstmt;
        result = "success";
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        result = e.what();
    }
    return result;
}

//更新用户信息
std::string DatabaseManager::updateRole(const std::string& account,const std::string& role){
    std::string result;
    try {
        // 创建预编译语句
        sql::PreparedStatement *pstmt;
        pstmt = sql->prepareStatement("UPDATE user SET role =? WHERE phonenumber =?");

        // 设置参数
        pstmt->setString(1, role);
        pstmt->setString(2, account);

        // 执行删除操作
        pstmt->execute();
            
        // 释放资源
        delete pstmt;
        result = "success";
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        result = e.what();
    }
    return result;
}

// 获取所有用户信息
crow::json::wvalue DatabaseManager::GetAllUser(){
    crow::json::wvalue result;
    try {
        // 创建预编译语句
        sql::PreparedStatement *pstmt;
        pstmt = sql->prepareStatement("SELECT * FROM user");

        // 执行查询操作
        sql::ResultSet *res = pstmt->executeQuery();
        int index = 0;
        while (res->next()) {
            crow::json::wvalue record_json;
            record_json["account"] = res->getString("phonenumber");
            record_json["password"] = res->getString("password");
            record_json["role"] = res->getString("role");
            record_json["created_at"] = res->getString("createdtime");
            result[index++] = std::move(record_json);
        }

        // 释放资源
        delete res;
        delete pstmt;
        return result;
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        crow::json::wvalue error;
        error["error"] = e.what();
        return error;
    }
}

//删除数据库信息metadata
std::string DatabaseManager::deletedatabase(const std::string& account, const std::string& dbName){
    std::string result;
    try {
        // 创建预编译语句
        sql::PreparedStatement *pstmt;
        pstmt = sql->prepareStatement("DELETE FROM metadata WHERE owner = ? AND databaseName = ?");

        // 设置参数
        pstmt->setString(1, account);
        pstmt->setString(2, dbName);

        // 执行删除操作
        pstmt->execute();

        // 释放资源
        delete pstmt;
        result = "success";
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        result = e.what();
    }
    return result;
}

//删除用户
std::string DatabaseManager::deleteByAccount(const std::string& account){
    std::string result;
    try {
        // 创建预编译语句
        sql::PreparedStatement *pstmt;
        pstmt = sql->prepareStatement("DELETE FROM user WHERE phonenumber = ?");

        // 设置参数
        pstmt->setString(1, account);

        // 执行删除操作
        pstmt->execute();

        // 释放资源
        delete pstmt;
        result = "success";
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        result = e.what();
    }
    return result;
}

crow::json::wvalue DatabaseManager::getmetadata(const std::string& account){
    crow::json::wvalue result;
    try {
        // 创建预编译语句
        sql::PreparedStatement *pstmt;
        pstmt = sql->prepareStatement("SELECT * FROM metadata WHERE owner = ?");
        pstmt->setString(1, account);

        // 执行查询操作
        sql::ResultSet *res = pstmt->executeQuery();
        int index = 0;
        while (res->next()) {
            crow::json::wvalue record_json;
            record_json["owner"] = res->getString("owner");
            record_json["triples"] = res->getString("triples");
            record_json["predicate"] = res->getString("predicate");
            record_json["databaseName"] = res->getString("databaseName");
            result[index++] = std::move(record_json);
        }

        // 释放资源
        delete res;
        delete pstmt;
        return result;
    } catch (sql::SQLException &e) {
        std::cerr << "# ERR: SQLException in " << __FILE__;
        std::cerr << "(" << __FUNCTION__ << ") on line " << __LINE__ << std::endl;
        std::cerr << "# ERR: " << e.what();
        std::cerr << " (MySQL error code: " << e.getErrorCode();
        std::cerr << ", SQLState: " << e.getSQLState() << " )" << std::endl;
        crow::json::wvalue error;
        error["error"] = e.what();
        return error;
    }
}
