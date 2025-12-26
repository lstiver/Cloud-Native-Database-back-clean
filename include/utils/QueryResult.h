#pragma once
#ifndef QUERYRESULT_H
#define QUERYRESULT_H
#include <string>
#include <memory>
#include <arrow/api.h>
using namespace std;

class QueryResult {
private:
    shared_ptr<arrow::Table> result;
    string info;
public:
    void setresult(shared_ptr<arrow::Table> data);
    void setinfo(string str);
    shared_ptr<arrow::Table> getresult();
    string getinfo();
};

#endif // QUERYRESULT_H