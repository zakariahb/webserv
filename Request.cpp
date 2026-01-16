#include "Request.hpp"

Request::Request(std::string rawdata)  {
    std::stringstream data_stream(rawdata);
    std::string line;
    while (std::getline(data_stream, line))
        std::cout << line << std::endl;

}

Request::~Request(){}