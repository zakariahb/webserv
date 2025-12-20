#include <iostream>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <vector>

#define BUFFER_SIZE 1024

int main()
{
    int listening = socket(AF_INET, SOCK_STREAM, 0);
    if (listening == -1)
    {
        std::cerr << "Can't create socket: " << strerror(errno) << std::endl;
        return -1;
    }

    int opt = 1;
    setsockopt(listening, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in hint;
    hint.sin_family = AF_INET;
    hint.sin_port = htons(54000);
    inet_pton(AF_INET, "0.0.0.0", &hint.sin_addr);

    if (bind(listening, (struct sockaddr*)&hint, sizeof(hint)) == -1)
    {
        std::cerr << "Can't bind: " << strerror(errno) << std::endl;
        close(listening);
        return -1;
    }

    if (listen(listening, SOMAXCONN) == -1)
    {
        std::cerr << "Can't listen: " << strerror(errno) << std::endl;
        close(listening);
        return -1;
    }

    std::cout << "Server listening on port 54000..." << std::endl;

    std::vector<int> clients;

    fd_set master;
    FD_ZERO(&master);
    FD_SET(listening, &master);
    int fdmax = listening;

    while (1)
    {
        fd_set copy = master;
        int activity = select(fdmax + 1, &copy, NULL, NULL, NULL);
        if (activity == -1)
        {
            std::cerr << "select() failed: " << strerror(errno) << std::endl;
            break;
        }

        for (int i = 0; i <= fdmax; ++i)
        {
            if (FD_ISSET(i, &copy))
            {
                if (i == listening)
                {
                    struct sockaddr_in client;
                    socklen_t clientSize = sizeof(client);
                    int clientSocket = accept(listening, (struct sockaddr*)&client, &clientSize);
                    if (clientSocket == -1)
                    {
                        std::cerr << "accept() failed: " << strerror(errno) << std::endl;
                    }
                    else
                    {
                        FD_SET(clientSocket, &master);
                        if (clientSocket > fdmax) fdmax = clientSocket;
                        clients.push_back(clientSocket);

                        char host[NI_MAXHOST];
                        char service[NI_MAXSERV];
                        memset(host, 0, NI_MAXHOST);
                        memset(service, 0, NI_MAXSERV);

                        if (getnameinfo((struct sockaddr*)&client, clientSize,
                                        host, NI_MAXHOST,
                                        service, NI_MAXSERV, 0) == 0)
                        {
                            std::cout << host << " connected on " << service << std::endl;
                        }
                        else
                        {
                            inet_ntop(AF_INET, &client.sin_addr, host, NI_MAXHOST);
                            std::cout << host << " connected on port " << ntohs(client.sin_port) << std::endl;
                        }
                    }
                }
                else
                {
                    char buf[BUFFER_SIZE];
                    memset(buf, 0, BUFFER_SIZE);
                    int bytesReceived = recv(i, buf, BUFFER_SIZE, 0);

                    if (bytesReceived <= 0)
                    {
                        if (bytesReceived == 0)
                            std::cout << "Client disconnected" << std::endl;
                        else
                            std::cerr << "recv() failed: " << strerror(errno) << std::endl;

                        close(i);
                        FD_CLR(i, &master);

                        for (size_t j = 0; j < clients.size(); ++j)
                        {
                            if (clients[j] == i)
                            {
                                clients.erase(clients.begin() + j);
                                break;
                            }
                        }
                    }
                    else
                    {
                        std::cout << "Received: ";
                        for (int k = 0; k < bytesReceived; ++k)
                            std::cout << buf[k];
                        std::cout << std::endl;

                        int bytesSent = send(i, buf, bytesReceived, 0);
                        if (bytesSent == -1)
                            std::cerr << "send() failed: " << strerror(errno) << std::endl;
                    }
                }
            }
        }
    }

    for (size_t i = 0; i < clients.size(); ++i)
        close(clients[i]);

    close(listening);
    return 0;
}
