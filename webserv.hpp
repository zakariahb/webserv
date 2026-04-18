#ifndef WEBSERV_HPP
#define WEBSERV_HPP

extern int shouldStop;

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

// HTTP Methods in Request class
struct Method {
    enum type {
        NONE_,
        GET_,
        POST_,
        DELETE_
    };
};

// Parsing State in Request class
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
#include <sys/wait.h>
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
// #include <signal.h>
#include <netdb.h>
#include <dirent.h>
#include <csignal>

static const struct { const char* ext; const char* mime; } MIME_TABLE[] = {
    { "mp4",  "video/mp4"},
    { "webm", "video/webm"},
    { "ogg",  "video/ogg"},
    { "avi",  "video/x-msvideo"},
    { "mov",  "video/quicktime"},
    { "mkv",  "video/x-matroska"},
    { "flv",  "video/x-flv"},
    { "wmv",  "video/x-ms-wmv"},
    // Audio
    { "mp3",  "audio/mpeg"},
    { "wav",  "audio/wav"},
    { "ogg",  "audio/ogg"},
    { "flac", "audio/flac"},
    // Images
    { "jpg",  "image/jpeg"},
    { "jpeg", "image/jpeg"},
    { "png",  "image/png"},
    { "gif",  "image/gif"},
    { "webp", "image/webp"},
    { "svg",  "image/svg+xml"},
    { "ico",  "image/x-icon"},
    // Text
    { "html", "text/html"},
    { "css",  "text/css"},
    { "js",   "application/javascript"},
    { "json", "application/json"},
    { "xml",  "application/xml"},
    { "txt",  "text/plain"},
    // Fonts
    { "ttf",  "font/ttf"},
    { "woff", "font/woff"},
    { "woff2","font/woff2"},
    // Archives / binary
    { "pdf",  "application/pdf"},
    { "zip",  "application/zip"},
    { "gz",   "application/gzip"},
    { NULL,   NULL }
};

#define CGI_TIMEOUT   20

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
class SessionManager;

class Location;
class ConfigParser;

class Client;
class ServerConfig;

class ClientContext;
class Request;
class Response;



#include "parse/SessionManager.hpp"
#include "parse/ClientContext.hpp"
#include "parse/Request.hpp"
#include "parse/Response.hpp"

#include "config/Token.hpp"
#include "config/ServerConfig.hpp"
#include "config/Location.hpp"
#include "config/ConfigParser.hpp"
#include "server/Client.hpp"
#include "server/ServerManager.hpp"

std::string joinPath(const std::string &base, const std::string &path);
std::string urlDecode(const std::string& src);

std::string trim(const std::string &line);
std::string toLower(const std::string &s);
std::pair<std::string, std::string> splitLine(const std::string &line);
std::string getHeaderDate();

#endif
