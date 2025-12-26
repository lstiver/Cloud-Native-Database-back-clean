#include <crow.h>
#include "crow/middlewares/cors.h"
#include "utils/AwsClientUtils.h"
#include "controllers/AuthController.h"
#include "controllers/QueryController.h"
#include "controllers/BillController.h"
#include "controllers/DatabaseController.h"
#include "controllers/RegisterController.h"
#include "controllers/ManagementController.h"
#include "db/DatabaseManager.h"


int main() {
    crow::App<crow::CORSHandler> app;
    auto& cors = app.get_middleware<crow::CORSHandler>();
    cors.global()
        .origin("*")
        .headers("origin, x-requested-with, accept, access-control-allow-origin,  Authorization, content-type")
        .methods("POST"_method, "GET"_method, "PUT"_method, "DELETE"_method, "PATCH"_method, "OPTIONS"_method);

    const std::string& server = "localhost";
    const std::string& user = "newuser";
    const std::string& password = "12345678"; 
    const std::string& database = "s3serviesdb";
    // 初始化数据库连接
    DatabaseManager dbManager(server, user, password, database);
    AwsClientUtils awsClient;
    AuthController authController(app,dbManager);
    RegisterController registerController(app,dbManager);
    QueryController queryController(app,awsClient.get_awsClient(),dbManager);
    DatabaseController databaseController(app,awsClient.get_awsClient(), dbManager);
    BillController billController(app,dbManager);
    ManagementController managementController(app,dbManager);

    //测试
    CROW_ROUTE(app, "/hello")([](){
        return "Hello world";
    });
    app.port(18888).multithreaded().run();
}