#ifndef REQUEST_HPP
#define REQUEST_HPP

#include "../webserv.hpp"

class Request {
  private:
    ServerConfig* config;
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
    // Location* location; // this is my first attempt of location but I think I should switch to ClientContext ?
    size_t findCRLF(size_t start, std::vector<char> &data);
    void  parseRequestLine(std::string &line);
    void  parseHeaders(const std::string &line);
    void  parseStrBody();
    void  parseFileBody();

  public:
    Request(ServerConfig &config);
    ~Request();
    bool isComplete() const;
    bool hasFailed() const;
    bool headersCompleted() const;
    int getErrorCode() const { return errorCode; }
    void setError(int code);
    void setContentLength(size_t length);
    size_t getContentLength() const;
    Method::type getMethod() const;
    std::string getPath() const;
    void feedData(const char* data, size_t len);
    void showData();
    void continueToBody();
    const Location* findMatchingLocation() const;
    bool isMethodAllowed(const Location* loc) const;
    const ServerConfig &getConfig() const;
    const std::map<std::string, std::string> getHeaders() const;
    static std::pair<std::string, std::string> splitLine(const std::string &line);
    static std::string trim(const std::string &line);
};

#endif