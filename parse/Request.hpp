#ifndef REQUEST_HPP
#define REQUEST_HPP

#include <fstream>
#include <iostream>
#include <sstream>
#include <map>
#include <vector>
#include <ctime>
#include <cstdlib>
#include <string>
#include <unistd.h>
#include "Enums.hpp"
#include "../webserv.hpp"

class Request {
  private:
    std::vector<ServerConfig> config;
    State::step parsingState;
    Method::type method;
    std::string uri;
    std::string httpVersion;
    std::string path;
    std::string query;
    std::map<std::string, std::string> headers;
    std::string body;
    std::vector<char> buffer;
    size_t contentLength;
    int errorCode;
    size_t findCRLF(size_t start, std::vector<char> &data);
    void  parseRequestLine(std::string &line);
    void  parseHeaders(const std::string &line);
    void  parseStrBody();
    void  parseFileBody();

  public:
    Request(const std::vector<ServerConfig> &config);
    Request(const Request &other);
    Request &operator=(Request const &other);
    ~Request();
    bool isComplete() const;
    bool hasFailed() const;
    Method::type getMethod() const;
    std::string getPath() const;
    void feedData(const char* data, size_t len);
    void showData() {
        std::vector<std::string> v;
        v.push_back("REQLINE");
        v.push_back("HEADERS");
        v.push_back("BODY");
        v.push_back("DONE");
        v.push_back("FAILED");

        std::cout << "METHOD [" << (method == Method::GET_ ? "GET" : (method == Method::POST_ ? "POST" : (method == Method::DELETE_ ? "DELETE" : "NONE")));
        std::cout << "] URI [" << uri;
        std::cout << "] PATH [" << path;
        std::cout << "] Query [" << query;
        std::cout << "] HTTP_VERSION [" << httpVersion;
        std::cout << "] ERROR [" << errorCode;
        std::cout << "] PARSING STATE [" << (v[parsingState]) << "]";
        std::cout << std::endl << std::endl;

        std::cout << "Header Fields: " << std::endl;
        for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it) {
            std::cout << "[" << it->first << "]: [" << it->second << "]" << std::endl;
        }
    }
    const ServerConfig &getConfig() const;
    static std::pair<std::string, std::string> splitLine(const std::string &line);
    static std::string trim(const std::string &line);
};

#endif