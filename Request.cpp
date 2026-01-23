#include "Request.hpp"

Request::Request(std::string rawdata)
    : method(Method::NONE_), uri(""), httpVersion(""), body(""), contentLength(0), completed(true) {
    std::stringstream data_stream(rawdata);
    std::string line;
    std::cout << "done very very "<< std::endl;
    if (std::getline(data_stream, line))
        parseRequest(line);
    // parseHeader
    
    
    std::cout << "method is " << method;
    std::cout << " uri is " << uri;
    std::cout << " httpVersion is " << httpVersion;
    std::cout << std::endl << std::endl;
    std::cout << "Header Fields: " << std::endl;
    for (std::map<std::string, std::string>::iterator it = headers.begin(); it != headers.end(); ++it) {
        std::cout << "[" << it->first << "]: " << it->second << std::endl;  
    }

}

void Request::parseRequest(std::string &line) {

    std::istringstream iss(line);
    std::string w;

    if (method == Method::NONE_ && (iss >> w))
    {
        if (w == "GET")
            method = Method::GET_;
        else if (w == "POST")
            method = Method::POST_;
        else if (w == "DELETE")
            method = Method::DELETE_;
    }
    if (!(iss >> uri))
        return ;
    if (!(iss >> httpVersion))
        return ;
}


Request::Request(const Request &other) {
    (void)other;
}

Request::~Request(){}