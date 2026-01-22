#include "Request.hpp"

Request::Request(std::string rawdata)
    : method(NULL), uri("/"), body(""), contentLength(0), completed(true) {
    std::stringstream data_stream(rawdata);
    std::string line;
    std::cout << "done very very "<< std::endl;
    while (std::getline(data_stream, line)) {
        parseLine(line);
        if (!completed) {
            // serveErrorPage
            break ;
        }
    }
    std::cout << "method is " << method << std::endl;
}

void Request::parseLine(std::string &line) {

    if (method.empty())
    {
        if (line.compare(0, 4, "GET "))
            method = "GET";
        else if (line.compare(0, 5, "POST "))
            method = "POST";
        else if (line.compare(0, 7, "DELETE "))
            method = "DELETE";
        else {
            completed = false;
            method = "";
            // create a 400 response, from response class 
        }
    }
}


Request::Request(const Request &other) {
    (void)other;
}

Request::~Request(){}