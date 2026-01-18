
#pragma once
#include "Request.hpp"
class Request;
class Response {
  private:
    int status_code;
    std::stringstream content;
    std::map<int, std::string> status;
  public:
    Response(Request req);
    void serve();
    ~Response();
};