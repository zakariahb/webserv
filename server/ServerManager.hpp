#ifndef SERVERMANAGER_HPP
#define SERVERMANAGER_HPP

#include "../webserv.hpp"

class ServerManager {
private:
    std::vector<ServerConfig> _serverConfigs;
    std::vector<struct pollfd> _pollSet;
    std::map<int, std::vector<ServerConfig> > _listeners;
    std::map<int, Client*> _activeClients;
    std::map<std::string, int> _boundPorts;

    bool validatePaths(const ServerConfig &config);
    bool checkDirectory(const std::string &path, const std::string &description);
    bool checkFile(const std::string &path, const std::string &description, int mode);
    bool isDir(const std::string &path);
    bool isReadable(const std::string &path);
    
    void setupServer(ServerConfig &config);
    int  createSocket();
    void setNonBlocking(int fd);
    bool bindSocket(int fd, const std::string &ip, int port);
    bool listenSocket(int fd);
    void acceptConnection(int listener_fd);
    void handleRead(int fd);
    void handleWrite(int fd);
    void closeConnection(int fd);
    void addToPoll(int fd, short events);
    void removeFromPoll(int fd);

public:
    ServerManager(const std::vector<ServerConfig> &configs);
    ~ServerManager();
    void run();
};

#endif