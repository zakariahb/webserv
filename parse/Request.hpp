#ifndef REQUEST_HPP
#define REQUEST_HPP

#include "../webserv.hpp"

class Request {
  private:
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
    std::string tmpBodyFile;
    size_t findCRLF(size_t start, std::vector<char> &data);
    void  parseRequestLine(std::string &line);
    void  parseHeaders(const std::string &line);
    void  parseFileBody();

  public:
    Request();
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
    void continueFeedingBody();
    std::string getBodyPath() const;
    bool isMethodAllowed(const Location* loc) const;
    const std::map<std::string, std::string> getHeaders() const;
    const std::string getHeader(std::string key) const;
    State::step getParsingState() const;
    static std::pair<std::string, std::string> splitLine(const std::string &line);
    static std::string trim(const std::string &line);
    static std::string toLower(const std::string &s);
    std::vector<char *> getEnv();

};

#endif