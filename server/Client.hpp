#ifndef CLIENT_HPP
#define CLIENT_HPP

#include "../webserv.hpp"

class Client
{
private:
    int _clientFd;
    std::vector<ServerConfig> _configs;
    std::vector<char> _readBuffer;
    std::vector<char> _writeBuffer;
    RequestStatus _status;
    bool _isResponseReady;
    std::time_t _lastInteraction;
    Request req;
    ClientContext ctx;
    Response res;

public:
    Client(int fd, std::vector<ServerConfig> &configs);
    ~Client();

    int getFd() const;
    void appendReadBuffer(const char *data, size_t size);
    std::vector<char> &getReadBuffer();
    std::vector<char> &getWriteBuffer();
    
    int recvData();
    int sendData();

    void clearReadBuffer();
    void clearWriteBuffer();
    
    void addToWriteBuffer(const std::string &data);
    void addToWriteBuffer(const char *data, size_t size);

    void processRequest();
    bool isResponseReady() const;

    bool shouldTimeout() const;
    RequestStatus getStatus() const;
    void setStatus(RequestStatus s);

    const ServerConfig &getConfig() const;
    ServerConfig &getConfig();

    const Response& getRes() const;
};

#endif
