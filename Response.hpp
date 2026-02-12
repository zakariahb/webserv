
#pragma once
#include "Request.hpp"
class Request;
class Response {
  private:
    int status_code;
    std::stringstream content;
    std::map<int, std::string> status;
    Request &req;
  public:
    Response(Request &req);
    void serve();
    void serveGet();
    void servePost();
    void serveDelete();
    void serveError(int sc);
    ~Response();
};