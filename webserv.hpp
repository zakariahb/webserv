#ifndef WEBSERV_HPP
#define WEBSERV_HPP

enum ParseState
{
    NONE,
    SERVER,
    LOCATION
};

enum RequestStatus
{
    REQUEST_INCOMPLETE,
    REQUEST_READY,
    REQUEST_PROCESSING,
    REQUEST_DONE
};

/* Standard Libraries */
#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <utility>
#include <ctime>
#include <cstdio>
#include <cstring>
#include <cstdlib>

/* Networking and System */
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <errno.h>
#include <sys/stat.h>
#include <signal.h>

/* ANSI Colors for Logging */
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define CYAN    "\033[36m"
#define BOLD    "\033[1m"

/* Forward Declarations to avoid circular dependencies */
class ServerConfig;
class Location;
class ConfigParser;
class Client;
class ServerManager;

/* Project Components - Order matters for dependencies */
#include "config/Token.hpp"
#include "config/ServerConfig.hpp"
#include "config/Location.hpp"
#include "config/ConfigParser.hpp"
#include "server/Client.hpp"
#include "server/ServerManager.hpp"

#endif
