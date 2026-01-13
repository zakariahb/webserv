
#pragma once

#include <iostream>

class Request {
  private:
    std::string method;
  public:
    Request(std::string rawData);
    ~Request();
};