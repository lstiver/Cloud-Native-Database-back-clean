#include "utils/QueryResult.h"

void QueryResult::setresult(shared_ptr<arrow::Table> data){
  result = data;
}

void QueryResult::setinfo(string str){
  info = str;
}

shared_ptr<arrow::Table> QueryResult::getresult(){
  return result;
}

string QueryResult::getinfo(){
  return info;
}
