// translate.h
#ifndef TRANSLATE_H
#define TRANSLATE_H

#include <iostream>
#include <vector>
#include <regex>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <mutex>
#include <queue>
#include <memory>
#include <atomic>
#include <thread>
#include <crow.h>
#include <spdlog/spdlog.h>
#include <leveldb/db.h>
#include <arrow/array.h>
#include "servies/query.h"
using namespace std;

struct QueryInfo {
    double time;
    double cost;
    int index;
    int method; 
    size_t start;
    size_t end;
    size_t size;
    string keyName;
    string object;
    string subject;
};

bool compareByTime(const QueryInfo& a, const QueryInfo& b);
vector<vector<string>> split_sparql_query(string& bucket, string& query, vector<string>& column_name);
vector<vector<string>> get_query(string& bucket, string& str, vector<string>& column_name);
vector<QueryInfo> getTimeAndCost(const string &bucket, 
                                            const string &database,
                                            const vector<string> &row, 
                                            int index, 
                                            std::shared_ptr<Aws::S3::S3Client> awsClient);

void printResult(shared_ptr<arrow::Table> result,string& bucket);
crow::json::wvalue translateResult(shared_ptr<arrow::Table> table,string& bucket);

#endif 
