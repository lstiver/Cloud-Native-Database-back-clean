#include "utils/AwsClientUtils.h"

void AwsClientUtils:: InitAwsS3Client(){
  Aws::String accessKey = std::getenv("AWS_ACCESS_KEY_ID");
  Aws::String secretKey = std::getenv("AWS_SECRET_ACCESS_KEY");
  Aws::Auth::AWSCredentials credentials(accessKey, secretKey);
  Aws::InitAPI(options);
  Aws::S3::S3ClientConfiguration clientConfig;
  clientConfig.maxConnections = 2000;
  clientConfig.useUSEast1RegionalEndPointOption = Aws::S3::US_EAST_1_REGIONAL_ENDPOINT_OPTION::REGIONAL;
  clientConfig.useVirtualAddressing = true;
  awsClient = std::make_shared<Aws::S3::S3Client>(
        credentials, 
        clientConfig, 
        Aws::Client::AWSAuthV4Signer::PayloadSigningPolicy::Never, 
        false, 
        Aws::S3::US_EAST_1_REGIONAL_ENDPOINT_OPTION::REGIONAL
    );
}

std::shared_ptr<Aws::S3::S3Client> AwsClientUtils::get_awsClient(){
  return awsClient;
}