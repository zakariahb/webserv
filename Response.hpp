
#pragma once

#include <iostream>

class Response {
  private:
    std::string method;
  public:
    Response(std::string rawData);
    ~Response();
};