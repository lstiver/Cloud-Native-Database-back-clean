#pragma once
#include <memory>
#include <aws/core/Aws.h>
#include <aws/s3/S3Client.h>
#include <aws/core/auth/AWSCredentials.h>

class AwsClientUtils{
  private:
    Aws::SDKOptions options;
    std::shared_ptr<Aws::S3::S3Client> awsClient;
    void InitAwsS3Client();
  public:
    AwsClientUtils(){
      InitAwsS3Client();
    }

    ~AwsClientUtils(){
      Aws::ShutdownAPI(options);
    }
    std::shared_ptr<Aws::S3::S3Client> get_awsClient();
};