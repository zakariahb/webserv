#include "Request.hpp"

std::string Request::trim(const std::string &line)
{
    size_t start = 0;
    while (start < line.size() && std::isspace(static_cast<unsigned char>(line[start])))
        start++;
    size_t end = line.size();
    while (end > start && std::isspace(static_cast<unsigned char>(line[end - 1])))
        end--;
    return line.substr(start, end - start);
}

std::pair<std::string, std::string> Request::splitLine(const std::string &line) {
    size_t pos = line.find(":");
    if (pos != std::string::npos)
        return std::make_pair(
                Request::trim(line.substr(0, pos)),
                Request::trim(line.substr(pos + 1))
        );
    return std::make_pair("","");
}

Request::Request(const std::string &rawData)
    : method(Method::NONE_), uri(""), httpVersion(""), path(""), 
    query(""), body(""), contentLength(0), errorCode(0) {
    
    
    parseData(rawData);


    std::cout << "METHOD [" << (method == Method::GET_ ? "GET" : (method == Method::POST_ ? "POST" : (method == Method::DELETE_ ? "DELETE" : "NONE")));
    std::cout << "] URI [" << uri;
    std::cout << "] Query [" << query;
    std::cout << "] HTTP_VERSION [" << httpVersion << "]";
    std::cout << "] ERROR [" << errorCode << "]";
    std::cout << std::endl << std::endl;
    std::cout << "Header Fields: " << std::endl;
    for (std::map<std::string, std::string>::iterator it = headers.begin(); it != headers.end(); ++it) {
        std::cout << "[" << it->first << "]: [" << it->second << "]" << std::endl;  
    }

    std::cout << "Body ---Start--- \n" << body << "Body ---End--- \n" << std::endl; 

}

void Request::parseData(const std::string &rawData) {
    std::stringstream data_stream(rawData);
    std::string line;

    if (std::getline(data_stream, line))
        parseRequest(line);

    while (std::getline(data_stream, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        if (line.find(":") != std::string::npos)
            headers.insert(Request::splitLine(line));
        if (line.empty())
            break ;
    }

    std::cout << "Start Body " << line << std::endl;

    while (std::getline(data_stream, line)) {
        body += line;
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

    if (method == Method::NONE_ || !(iss >> uri) || uri[0] != '/') {
        errorCode = 400;
        return ;
    }
    size_t qpos = uri.find("?");
    if (qpos != std::string::npos) {
        query = uri.substr(qpos + 1);
        uri = uri.substr(0, qpos);
    }
    if (!(iss >> httpVersion))
        return ;
    if (httpVersion == "HTTP/1.0")
        return ;
    else if (httpVersion.size() >= 5)
        errorCode = 505;
    else
        errorCode = 400;
}


Request::Request(const Request &other) {
    (void)other;
}

Request::~Request(){ }