#pragma once
#include <crow/json.h>
#include <mysql_driver.h>
#include <mysql_connection.h>
#include <cppconn/statement.h>
#include <cppconn/prepared_statement.h>
#include <cppconn/resultset.h>
#include <cppconn/exception.h>
// #include <ctime>
#include <iostream>
#include <string>

class DatabaseManager {
private:
    sql::mysql::MySQL_Driver *driver;
    sql::Connection *sql;
public:
    DatabaseManager(const std::string& server, const std::string& user, const std::string& password, const std::string& database);
    ~DatabaseManager() {
        if (sql != nullptr) {
            delete sql;
        }
    }
    
    crow::json::wvalue getbilldata(const std::string& account);
    std::string updatebilldata(const std::string& account);
    std::string getpasswordByAccount(const std::string& account,const std::string& role);
    std::string insertDataToMySQL(const std::string& phonenumber, const std::string& userPassword, const std::string& role);
    crow::json::wvalue GetAllUser();
    crow::json::wvalue getmetadata(const std::string& account);
    std::string deleteByAccount(const std::string& account);
    std::string deletedatabase(const std::string& account, const std::string& dbName);
    crow::json::wvalue getuserinfo(const std::string& account);
    std::string changepassword(const std::string& account,const std::string& newpassword);
    std::string updateRole(const std::string& account,const std::string& role);
};