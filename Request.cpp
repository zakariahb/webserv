#include "Request.hpp"

std::string Request::strTrim(const std::string &line, const std::string &ws) {
    (void)line, (void)ws;
    return "";
}

std::pair<std::string, std::string> Request::splitLine(const std::string &line) {
    size_t pos = line.find(":");
    if (pos != std::string::npos)
        return std::make_pair(
                line.substr(0, pos),
                line.substr(pos + 1)
        );
    return std::make_pair("","");
}

Request::Request(std::string rawdata)
    : method(Method::NONE_), uri(""), httpVersion(""), body(""), contentLength(0), completed(true) {
    std::stringstream data_stream(rawdata);
    std::string line;
    std::cout << "done very very "<< std::endl;
    if (std::getline(data_stream, line))
        parseRequest(line);

    // parseHeader
    while (std::getline(data_stream, line)) {
        if (line.find(":") != std::string::npos)
            headers.insert(Request::splitLine(line));
        else
            break ;
    }

    std::cout << "Start Body " << line << std::endl;
    // parseBody
    while (std::getline(data_stream, line)) {
        body += line;
        // std::cout << line << std::endl;
    }
    
    std::cout << "METHOD [" << method;
    std::cout << "] URI [" << uri;
    std::cout << "] HTTP_VERSION [" << httpVersion << "]";
    std::cout << std::endl << std::endl;
    std::cout << "Header Fields: " << std::endl;
    for (std::map<std::string, std::string>::iterator it = headers.begin(); it != headers.end(); ++it) {
        std::cout << "[" << it->first << "]: [" << it->second << "]" << std::endl;  
    }

    std::cout << "Body ---Start--- \n" << body << "Body ---End--- \n" << std::endl; 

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