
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
    std::string httpVersion;
    std::map<std::string, std::string> headers;
    std::string body;
    size_t contentLength;
    void  parseLine(std::string &line);
    bool completed;

  public:
    Request(std::string rawData);
    Request(Request const &other);
    Request &operator=(Request const &other);
    ~Request();
};