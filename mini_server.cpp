#include <iostream>
#include <cstring>
#include <cstdlib>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 5600
#define BUFFER_SIZE 1024

int main() {
    int server_fd, new_socket, client_socket;
    fd_set master, read_fds;
    int fdmax;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    char buffer[BUFFER_SIZE];

    // Create listening socket
    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        std::cerr << "Socket creation failed\n";
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    // Bind
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);
    memset(address.sin_zero, '\0', sizeof(address.sin_zero));

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        std::cerr << "Bind failed\n";
        exit(EXIT_FAILURE);
    }

    // Listen
    if (listen(server_fd, 10) < 0) {
        std::cerr << "Listen failed\n";
        exit(EXIT_FAILURE);
    }

    // Initialize fd sets
    FD_ZERO(&master);
    FD_SET(server_fd, &master);
    fdmax = server_fd;

    std::cout << "Server listening on port " << PORT << "...\n";

    while (true) {
        read_fds = master; // Copy master set
        if (select(fdmax + 1, &read_fds, NULL, NULL, NULL) == -1) {
            std::cerr << "select() failed\n";
            exit(EXIT_FAILURE);
        }

        // Loop through all possible sockets
        for (int i = 0; i <= fdmax; ++i) {
            if (FD_ISSET(i, &read_fds)) {
                if (i == server_fd) {
                    // New connection
                    new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t *)&addrlen);
                    if (new_socket < 0) {
                        std::cerr << "Accept failed\n";
                        continue;
                    }
                    FD_SET(new_socket, &master);
                    if (new_socket > fdmax) fdmax = new_socket;
                    std::cout << "New connection on socket " << new_socket << "\n";
                } else {
                    // Existing client sent data
                    memset(buffer, 0, BUFFER_SIZE);
                    int bytes_received = recv(i, buffer, BUFFER_SIZE, 0);
                    if (bytes_received <= 0) {
                        if (bytes_received == 0) {
                            std::cout << "Client on socket " << i << " disconnected\n";
                        } else {
                            std::cerr << "recv() failed on socket " << i << "\n";
                        }
                        close(i);
                        FD_CLR(i, &master);
                    } else {
                        // Echo message back
                        send(i, buffer, bytes_received, 0);
                        std::cout << "Echoed message: " << buffer << "\n";
                    }
                }
            }
        }
    }

    return 0;
}
