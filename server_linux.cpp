#include "server_linux.hpp"

Client::Client()
{
    std::cout << "\n\nhh\n\n";
    flag = 0;
}
Server::Server(int port) {
    this->port = port;
    listening_socket = 0;
    FD_ZERO(&master);
    fdmax = 0;
}

Server::~Server() {
    for (size_t i = 0; i < clients.size(); ++i)
        close(clients[i].socket_fd);
    if (listening_socket > 0)
        close(listening_socket);
}

void Server::setupSocket() {
    listening_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (listening_socket < 0) {
        std::cerr << "Socket creation failed: " << strerror(errno) << "\n";
        exit(-1);
    }

    int opt = 1;
    if (setsockopt(listening_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        std::cerr << "setsockopt failed: " << strerror(errno) << "\n";
        exit(-1);
    }

    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(port);
    memset(addr.sin_zero, 0, sizeof(addr.sin_zero));

    if (bind(listening_socket, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        std::cerr << "Bind failed: " << strerror(errno) << "\n";
        close(listening_socket);
        exit(-1);
    }

    if (listen(listening_socket, 10) < 0) {
        std::cerr << "Listen failed: " << strerror(errno) << "\n";
        close(listening_socket);
        exit(-1);
    }

    FD_SET(listening_socket, &master);
    fdmax = listening_socket;

    std::cout << "Server listening on port " << port << "\n";
}

void Server::run() {
    setupSocket();

    while (true) {
        fd_set read_fds = master;
        int activity = select(fdmax + 1, &read_fds, NULL, NULL, NULL);
        if (activity < 0) {
            std::cerr << "select() error: " << strerror(errno) << "\n";
            continue;
        }

        for (int i = 0; i <= fdmax; ++i) {
            if (FD_ISSET(i, &read_fds)) {
                if (i == listening_socket)
                    acceptNewClient();
                else
                    handleClient(i);
            }
        }
    }
}
#include "sstream"

int is_method(std::string method)
{
    return (method == "GET" || method == "POST" || method == "DELETE" || method == "PUT");
}

int RequestLine(std::string line)
{
    
}
void Server::parceRequest(int client_fd, std::string request)
{
    std::cout << "request : [" << request << ']' << std::endl;
    std::stringstream ss(request);
    std::string str;

    std::getline(ss , str, '\n');
    std::string save;
    std::stringstream s(str);
    std::getline(s, save, ' ');
    if (!is_method(save))
        clients[client_fd].flag = 1;
    while (std::getline(s, save, ' '))
    {
        std::cout << "save : " << save << std::endl;
    }
    
    
    std::cout << "str : " << str << std::endl;
    std::getline(ss , str, ':');
    std::cout << "str :" << str << std::endl;
    
    std::cout << 
    
    std::cout << "-----------------------request--------------------------------\n";
}
void Server::acceptNewClient() {
    struct sockaddr_in client_addr;
    socklen_t addrlen = sizeof(client_addr);
    int client_fd = accept(listening_socket, (struct sockaddr *)&client_addr, &addrlen);
    if (client_fd < 0) {
        std::cerr << "Accept failed: " << strerror(errno) << "\n";
        return;
    }

    FD_SET(client_fd, &master);
    if (client_fd > fdmax) fdmax = client_fd;

    Client c;
    c.socket_fd = client_fd;
    c.ip = inet_ntoa(client_addr.sin_addr);
    c.port = ntohs(client_addr.sin_port);
    clients.push_back(c);

    std::cout << "New client: " << c.ip << ":" << c.port
              << " on socket " << client_fd << "\n";
}

void Server::handleClient(int client_fd) {
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, sizeof(buffer));

    int bytes_received = recv(client_fd, buffer, sizeof(buffer), 0);
    if (bytes_received <= 0) {
        if (bytes_received == 0)
            std::cout << "Client disconnected: socket " << client_fd << "\n";
        else
            std::cerr << "recv() error on socket " << client_fd << ": " << strerror(errno) << "\n";

        removeClient(client_fd);
    } else {
        // std::cout << "Received from socket " << client_fd << ": " << buffer << "\n";
       clients[client_fd].request = buffer;
       parce_request(clients[client_fd].request);
        
        // Echo back
        send(client_fd, buffer, bytes_received, 0);
    }
}

void Server::removeClient(int client_fd) {
    close(client_fd);
    FD_CLR(client_fd, &master);

    for (size_t i = 0; i < clients.size(); ++i) {
        if (clients[i].socket_fd == client_fd) {
            clients.erase(clients.begin() + i);
            break;
        }
    }
}
