#include "controllers/DatabaseController.h"

// 从 S3 桶中获取文件夹名称
std::vector<std::string> DatabaseController::getFoldersFromBucket(const std::string& bucketName, std::shared_ptr<Aws::S3::S3Client> awsClient) {
    std::set<std::string> folderNames;
    Aws::S3::Model::ListObjectsV2Request request;
    request.WithBucket(bucketName);
    request.SetDelimiter("/");

    auto outcome = awsClient->ListObjectsV2(request);
    if (outcome.IsSuccess()) {
        auto result = outcome.GetResult();
        for (const auto& commonPrefix : result.GetCommonPrefixes()) {
            std::string folderName = commonPrefix.GetPrefix();
            // 去掉末尾的斜杠
            if (!folderName.empty() && folderName.back() == '/') {
                folderName.pop_back();
            }
            folderNames.insert(folderName);
        }
    }
    return std::vector<std::string>(folderNames.begin(), folderNames.end());
}

std::string DatabaseController::deleteFolderContents(
    const std::string& bucketName,
    const std::string& folderPath,
    std::shared_ptr<Aws::S3::S3Client> awsClient)
{
    std::ostringstream resultMsg;
    const std::string folderPrefix = folderPath ;

    try {
        Aws::S3::Model::ListObjectsV2Request listReq;
        listReq.WithBucket(bucketName)
               .WithPrefix(folderPrefix);

        auto listOutcome = awsClient->ListObjectsV2(listReq);
        if (!listOutcome.IsSuccess()) {
            resultMsg << "List objects failed: " 
                      << listOutcome.GetError().GetMessage();
            return resultMsg.str();
        }

        const auto& objects = listOutcome.GetResult().GetContents();

        for(const auto& object : objects){
          if (object.GetKey() == folderPrefix) {
              continue;
          }
          // 对于每个对象，发起删除请求
          Aws::S3::Model::DeleteObjectRequest deleteRequest;
          deleteRequest.SetBucket(bucketName);
          deleteRequest.SetKey(object.GetKey());
          std::cout << "Going to delete file: " << object.GetKey() << std::endl;
          auto deleteOutcome = awsClient->DeleteObject(deleteRequest);
          if (!deleteOutcome.IsSuccess()) {
              resultMsg << "Delete failed: " 
                        << deleteOutcome.GetError().GetMessage();
            return resultMsg.str();
          }
           std::cout << "Successfully deleted: " << object.GetKey() << std::endl;
        }
        std::string dirPath = "../../S3Upload/data/" + bucketName + "/" + folderPath;
        if (std::filesystem::exists(dirPath)) {
            std::filesystem::remove_all(dirPath);  // 递归删除整个目录
            std::cout << "成功删除目录: " << dirPath << std::endl;
        } else {
            std::cout << "目录不存在: " << dirPath << std::endl;
        }
        resultMsg <<  dbManager.deletedatabase(bucketName,folderPath);
    }
    catch (const Aws::Client::AWSError<Aws::S3::S3Errors>& e) {
        resultMsg << "S3 Error [" << e.GetExceptionName() 
                  << "]: " << e.GetMessage();
    }
    catch (const std::exception& e) {
        resultMsg << "Standard Exception: " << e.what();
    }

    return resultMsg.str();
}

// 处理 /getdatabase 接口
void DatabaseController::setupgetRoutes(crow::App<crow::CORSHandler>& app,std::shared_ptr<Aws::S3::S3Client> awsClient) {
  CROW_ROUTE(app, "/getdatabases").methods("POST"_method)([this,awsClient](const crow::request& req) {
    auto token = req.get_header_value("Authorization");
    if (token.empty()) {
        return crow::response(401, "Unauthorized: Missing token");
    }
    // 去掉 "Bearer " 前缀
    if(token.length() < 7){
        crow::json::wvalue error;
        error["code"] = 401;
        error["msg"] = "格式错误";
        return crow::response(401, error.dump());
    }
    token = token.substr(7);
    
    // 验证 Token
    std::string account = token_manager.validateUserToken(token);
    if (account.empty()) {
        return crow::response(401, "Unauthorized: Invalid token");
    }

    auto json = crow::json::load(req.body);
      if (!json || !json.has("page")) {
          return crow::response(400, "Missing 'page' in request body");
      }

      std::vector<std::string> folders;
      int page = json["page"].i();
      int startIndex;
      int endIndex;

      folders = getFoldersFromBucket(account, awsClient);

      if(page == 0) {
        startIndex = 0;
        endIndex = static_cast<int>(folders.size());
      } else {
        startIndex = (page - 1) * pageSize;
        endIndex = std::min(startIndex + pageSize, static_cast<int>(folders.size()));
      }

      crow::json::wvalue responseJson;
      responseJson["total"] = folders.size();
      responseJson["page"] = page;
      responseJson["pageSize"] = pageSize;
      responseJson["folders"] = crow::json::wvalue::list();

      for (int i = startIndex; i < endIndex; ++i) {
        // 使用下标操作符添加元素
        responseJson["folders"][i - startIndex] = folders[i];
      }

    return crow::response(200, responseJson.dump());
  });
}

// 处理 /deletedatabase 接口
void DatabaseController::setupdeleteRoutes(crow::App<crow::CORSHandler>& app,std::shared_ptr<Aws::S3::S3Client> awsClient) {
  CROW_ROUTE(app, "/deletedatabase").methods("POST"_method)([this,awsClient](const crow::request& req) {
    auto token = req.get_header_value("Authorization");
    if (token.empty()) {
        return crow::response(401, "Unauthorized: Missing token");
    }
    // 去掉 "Bearer " 前缀
    if(token.length() < 7){
        crow::json::wvalue error;
        error["code"] = 401;
        error["msg"] = "格式错误";
        return crow::response(401, error.dump());
    }
    token = token.substr(7);
    
    // 验证 Token
    std::string account = token_manager.validateUserToken(token);
    if (account.empty()) {
        return crow::response(401, "Unauthorized: Invalid token");
    }

    auto json = crow::json::load(req.body);
    if (!json || !json.has("databaseName")) {
        return crow::response(400, "Missing 'databaseName' in request body");
    }
    std::string folder = json["databaseName"].s(); 
    std::string msg = deleteFolderContents(account,folder,awsClient);
    
    crow::json::wvalue response;
    if(msg == "success") {
      response["code"] = 200;
      response["msg"] = msg;
    } else {
      response["code"] = 500;
      response["msg"] = msg;
    }
    return crow::response(200, response.dump());
  });
}