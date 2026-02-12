
#pragma once

#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include "Enums.hpp"


class Request {
  private:
    State::step parsingState;
    Method::type method;
    std::string uri;
    std::string httpVersion;
    std::string path;
    std::string query;
    std::map<std::string, std::string> headers;
    std::string body;
    std::vector<char> buffer;
    size_t contentLength;
    int errorCode;
    size_t findCRLF(size_t start, std::vector<char> &data);
    void  parseRequestLine(std::string &line);
    void  parseHeaders(const std::string &line);
    void  parseStrBody();
    void  parseFileBody();

  public:
    Request();
    Request(const Request &other);
    Request &operator=(Request const &other);
    ~Request();
    bool isComplete() const;
    bool hasFailed() const;
    Method::type getMethod() const;
    std::string getPath() const;
    void feedData(const std::vector<char> &chunk);
    static std::pair<std::string, std::string> splitLine(const std::string &line);
    static std::string trim(const std::string &line);
};