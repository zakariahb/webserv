
#pragma once

#include <iostream>
#include <sstream>

class Request {
  private:
    std::string method;

  public:
    Request(std::string rawData);
    ~Request();
};