#pragma once
#include <crow.h>
#include <aws/core/Aws.h>
#include <aws/s3/S3Client.h>
#include <aws/s3/model/ListObjectsV2Request.h>
#include <aws/s3/model/ListObjectsV2Result.h>
#include <aws/s3/model/DeleteObjectRequest.h>
#include <aws/s3/model/DeleteObjectsRequest.h>
#include <aws/s3/S3Errors.h>
#include "crow/middlewares/cors.h"  // 确保包含 CORS 中间件头文件
#include <filesystem>
#include <vector>
#include <string>
#include <set>
#include <unordered_map>
#include "utils/HiredisUtils.h"
#include "db/DatabaseManager.h"

class DatabaseController {
private:
    int pageSize = 20;
    RedisSessionManager token_manager;
    DatabaseManager& dbManager;
    std::vector<std::string> getFoldersFromBucket(const std::string& bucketName, std::shared_ptr<Aws::S3::S3Client> awsClient);
    std::string deleteFolderContents(const std::string& account, const std::string& bucket, std::shared_ptr<Aws::S3::S3Client> awsClient);
public:
    DatabaseController(crow::App<crow::CORSHandler>& app, std::shared_ptr<Aws::S3::S3Client> awsClient,  DatabaseManager& db) 
    : dbManager(db) {
      setupgetRoutes(app,awsClient);
      setupdeleteRoutes(app,awsClient);
    }

    ~DatabaseController() {}

    void setupgetRoutes(crow::App<crow::CORSHandler>& app, std::shared_ptr<Aws::S3::S3Client> awsClient);
    void setupdeleteRoutes(crow::App<crow::CORSHandler>& app, std::shared_ptr<Aws::S3::S3Client> awsClient);
};
