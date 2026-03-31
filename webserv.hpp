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

// Methods in Request class
struct Method {
    enum type {
        NONE_,
        GET_,
        POST_,
        DELETE_
    };
};

// State in Request class
struct State {
    enum step {
        REQLINE,
        HEADERS,
        HEADERS_COMPLETE,
        BODY,
        DONE,
        FAILED
    };
};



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

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <errno.h>
#include <sys/stat.h>
#include <signal.h>
#include <netdb.h>
#include <dirent.h>

static const struct { const char* ext; const char* mime; } MIME_TABLE[] = {
    { "html", "text/html" },
    { "htm",  "text/html" },
    { "css",  "text/css" },
    { "js",   "application/javascript" },
    { "json", "application/json" },
    { "png",  "image/png" },
    { "jpg",  "image/jpeg" },
    { "jpeg", "image/jpeg" },
    { "gif",  "image/gif" },
    { "svg",  "image/svg+xml" },
    { "ico",  "image/x-icon" },
    { "txt",  "text/plain" },
    { "pdf",  "application/pdf" },
    { "zip",  "application/zip" },
    { NULL,   NULL }
};

#define EOT   4

#define TMP_PATH "tmps/tmpBody_"

#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define CYAN    "\033[36m"
#define MAGENTA "\033[35m"
#define BOLD    "\033[1m"

class ServerManager;

class Location;
class ConfigParser;

class Client;
class ServerConfig;

class ClientContext;
class Request;
class Response;


#include "parse/ClientContext.hpp"
#include "parse/Request.hpp"
#include "parse/Response.hpp"

#include "config/Token.hpp"
#include "config/ServerConfig.hpp"
#include "config/Location.hpp"
#include "config/ConfigParser.hpp"
#include "server/Client.hpp"
#include "server/ServerManager.hpp"


#endif
