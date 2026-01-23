
#pragma once

#include <iostream>
#include <sstream>
#include <map>
#include <ctime>
#include "Enums.hpp"


class Request {
  private:
    std::string rawData;
    Method::type method;
    std::string uri;
    std::string httpVersion;
    std::map<std::string, std::string> headers;
    std::string body;
    size_t contentLength;
    bool completed;
    void  parseRequest(std::string &line);

  public:
    Request(std::string rawData);
    Request(Request const &other);
    Request &operator=(Request const &other);
    ~Request();
    static std::pair<std::string, std::string> splitLine(const std::string &line);
    static std::string strTrim(const std::string &line, const std::string &ws);
};