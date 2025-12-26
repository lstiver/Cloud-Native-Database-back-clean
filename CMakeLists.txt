cmake_minimum_required(VERSION 3.10)
project(LoginDemo)

set(CMAKE_CXX_STANDARD 17)
message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")

# 查找依赖库
find_package(Crow REQUIRED)
find_package(jwt-cpp REQUIRED)
# 查找 Hiredis 库
find_path(HIREDIS_INCLUDE_DIR hiredis/hiredis.h)
find_library(HIREDIS_LIBRARY hiredis)
find_package(Arrow REQUIRED)
find_package(ArrowAcero REQUIRED)
find_package(ArrowDataset REQUIRED)
find_package(fmt REQUIRED)
find_package(Crow REQUIRED)

# 查找并添加 arrow-csv
find_package(PkgConfig REQUIRED)
pkg_check_modules(ARROW_CSV REQUIRED arrow-csv)
# 查找 AWS SDK
find_package(AWSSDK REQUIRED COMPONENTS s3 transfer)
add_subdirectory(leveldb)

# 添加包含目录
include_directories(/usr/local/include/aws)
# 设置 MySQL Connector/C++ 库的包含路径
include_directories(/usr/include)

if( HIREDIS_INCLUDE_DIR AND HIREDIS_LIBRARY )
    include_directories(${HIREDIS_INCLUDE_DIR})
else()
    message(FATAL_ERROR "Hiredis not found. Please install libhiredis-dev.")
endif()

# 明确包含头文件目录
include_directories(
    ${CMAKE_SOURCE_DIR}/include  
)

# 添加可执行文件
add_executable(LoginDemo
    src/main.cpp
    src/controllers/AuthController.cpp
    src/controllers/QueryController.cpp
    src/controllers/DatabaseController.cpp
    src/controllers/BillController.cpp
    src/controllers/RegisterController.cpp
    src/controllers/ManagementController.cpp
    src/utils/JwtUtils.cpp
    src/utils/PasswordUtils.cpp
    src/utils/HiredisUtils.cpp
    src/utils/QueryResult.cpp
    src/utils/AwsClientUtils.cpp
    src/utils/SMSVerification.cpp
    src/db/DatabaseManager.cpp
    src/servies/translate.cpp 
    src/servies/sort.cpp 
    src/servies/query.cpp  
    src/servies/ArrowInputStream.cpp
    src/servies/order.cpp
    src/servies/merge.cpp
)

# 链接库
target_link_libraries(LoginDemo
    Crow::Crow
    jwt-cpp::jwt-cpp
    ${HIREDIS_LIBRARY}
    libmysqlclient.so
    leveldb
    pthread -lm -ldl
    Arrow::arrow_shared
    ArrowAcero::arrow_acero_shared
    ArrowDataset::arrow_dataset_shared
    ${ARROW_CSV_LIBRARIES}  # 添加 csv 相关的库
    fmt
    aws-cpp-sdk-core
    aws-cpp-sdk-s3
    aws-cpp-sdk-transfer
    mysqlcppconn
)