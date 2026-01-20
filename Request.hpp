
#pragma once

#include <iostream>
#include <sstream>
#include <map>
#include <ctime>

class Request {
  private:
    std::string rawData;
    std::string method;
    std::string uri;
    std::map<std::string, std::string> headers;
    std::string body;
    size_t contentLength;
    bool completed;
    void  parseLine(std::string &line);

  public:
    Request(std::string rawData);
    Request(Request const &other);
    Request &operator=(Request const &other);
    ~Request();
};