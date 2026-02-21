
#pragma once
#include "Request.hpp"
class Request;
class Response {
  private:
    int status_code;
    std::string contentType;
    size_t contentLength;
    std::stringstream content;
    std::map<int, std::string> status;
    Request &req;
  public:
    Response(Request &req);
    void serve();
    void serveGet(std::string &filePath);
    void servePost(std::string &filePath);
    void serveDelete(std::string &filePath);
    void serveHeader();
    void serveError();
    void serveFile(std::string &filePath);
    void setContentLength(std::string &path);
    ~Response();
};