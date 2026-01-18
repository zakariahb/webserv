#include "Request.hpp"

Request::Request(std::string rawdata): completed(true) {
    std::stringstream data_stream(rawdata);
    std::string line;
    while (std::getline(data_stream, line)) {
        parseLine(line);
        if (!completed) {
            // serveErrorPage
            break ;
        }
    }
}

void Request::parseLine(std::string &line) {
    
}



Request::~Request(){}