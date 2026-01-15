
#pragma once
#include "Request.hpp"
#include <iostream>
class Request;
class Response {
  private:
    int status_code;
    std::string content;
  public:
    Response(Request req);
    void serve();
    ~Response();
};