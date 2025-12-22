#ifndef SERVER_LINUX_HPP
#define SERVER_LINUX_HPP

#include <iostream>
#include <vector>
#include <string>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>


#define BUFFER_SIZE 1024

class Client {
    public :
    Client();
    int flag;
    std::string request;
    int socket_fd;
    std::string ip;
    int port;
};

class Server {
public:
    Server(int port);
    ~Server();
    void run();

private:
    int port;
    int listening_socket;
    fd_set master;
    int fdmax;
    std::vector<Client> clients;

    void setupSocket();
    void acceptNewClient();
    void handleClient(int client_fd);
    void removeClient(int client_fd);
    void parceRequest(int client_fd, std::string request)
};

#endif
