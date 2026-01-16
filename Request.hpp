
#pragma once

#include <iostream>
#include <sstream>
#include <map>

class Request {
  private:
    std::string method;
    std::string uri;
    std::map<std::string, std::string> headers;
    std::string body;

  public:
    Request(std::string rawData);
    ~Request();
};