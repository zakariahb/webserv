
#pragma once

#include <iostream>
#include <sstream>
#include <map>
#include <vector>
#include <ctime>
#include "Enums.hpp"


class Request {
  private:
    Method::type method;
    std::string uri;
    std::string httpVersion;
    std::string path;
    std::string query;
    std::map<std::string, std::string> headers;
    std::vector<char> body;
    size_t contentLength;
    int errorCode;
    int iscompleted;
    void  parseRequest(std::string &line);


  public:
    Request(std::vector<char> &rawData);
    Request(const Request &other);
    Request &operator=(Request const &other);
    ~Request();
    void parseBuffer(const std::vector<char> &rawData);
    void parseData(const std::vector<char> &rawData);
    static std::pair<std::string, std::string> splitLine(const std::string &line);
    static std::string trim(const std::string &line);
};