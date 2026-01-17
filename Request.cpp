#include "Request.hpp"

Request::Request(std::string rawdata)  {
    std::stringstream data_stream(rawdata);
    std::string line;
    while (std::getline(data_stream, line)) {
        if (data_stream.eof())
        std::cout << line << std::endl;
    }
    
}

Request::~Request(){}