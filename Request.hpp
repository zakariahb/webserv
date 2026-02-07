
#pragma once

#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <vector>
#include <ctime>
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
    std::vector<char> body;
    std::vector<char> buffer;
    size_t contentLength;
    int errorCode;
    size_t headerEndPos;
    void  parseRequest(std::string &line);
    size_t findCRLF(size_t start);

  public:
    Request();
    Request(const Request &other);
    Request &operator=(Request const &other);
    ~Request();
    bool isComplete() const;
    bool hasFailed() const { return parsingState == State::FAILED; }
    void feedData(const std::vector<char> &chunk);
    void parseData(const std::vector<char> &rawData);
    static std::pair<std::string, std::string> splitLine(const std::string &line);
    static std::string trim(const std::string &line);
};