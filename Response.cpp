#include "Response.hpp"
#include <sys/stat.h>

Response::Response(Request &req): status_code(200), contentType("text/html"), contentLength(0), content(""), req(req) {
    if (this->req.isComplete())
        std::cout << std::endl;

    

}

void Response::serve() {
    struct stat sb;

    std::string path = "www/static";
    std::string filePath = path + req.getPath();

    // CHECK_CONFIG check if path is without file / then add index if exist, if not show folder
    bool hasIndexConfig = true;
    bool isDir = false;
    if (stat(filePath.c_str(), &sb) == -1) {
        status_code = 404;
    }
    if (S_ISDIR(sb.st_mode)) {
        if (!hasIndexConfig) {
            isDir = true;
        }
        else
            filePath += "/index.html";
    }
    // if (access(filePath.c_str(), F_OK) == -1) {
    //     // std::cout << "FILE PATH is F_OK : " << filePath << std::endl;
    //     status_code = 404;
    // }
    // else if (access(filePath.c_str(), R_OK) == -1) {
    //     // std::cout << "FILE PATH is R_OK : " << filePath << std::endl;
    //     status_code = 403;
    // }
    // calculate Length here whether the length of the file/response
    setContentLength(filePath);
    if (req.getMethod() == Method::POST_)
        servePost(filePath);
    else if (req.getMethod() == Method::DELETE_)
        serveDelete(filePath);
    else if (req.getMethod() == Method::GET_)
        serveGet(filePath, isDir);
    std::cout << content.str();
}

void Response::setContentLength(std::string &path) {
    if (status_code != 200)
        return ;
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    if (!file.is_open())
        contentLength = 0;
    else {
        contentLength = file.tellg();
        file.close();
    }
}

void Response::serveGet(std::string &filePath) {
    serveHeader();
    serveFile(filePath);
}

void Response::serveFile(std::string &filePath) {
    std::ifstream file(filePath.c_str());
    if (file) {
        content << file.rdbuf();
        file.close();
    }
}

void Response::servePost(std::string &filePath) {
    (void)filePath;
}

void Response::serveDelete(std::string &filePath) {
    (void)filePath;
}

void Response::serveHeader() {
    std::map<int, std::string> status;

    status.insert(std::pair<int, std::string>(200, "OK"));
    status.insert(std::pair<int, std::string>(201, "Created"));
    status.insert(std::pair<int, std::string>(202, "Accepted"));
    status.insert(std::pair<int, std::string>(204, "No Content"));

    status.insert(std::pair<int, std::string>(301, "Moved Permanently"));
    status.insert(std::pair<int, std::string>(302, "Moved Temporarily"));
    status.insert(std::pair<int, std::string>(304, "Not Modified"));

    status.insert(std::pair<int, std::string>(401, "Unauthorized"));
    status.insert(std::pair<int, std::string>(403, "Forbidden"));
    status.insert(std::pair<int, std::string>(404, "Not Found"));

    status.insert(std::pair<int, std::string>(500, "Internal Server Error"));
    status.insert(std::pair<int, std::string>(501, "Not Implemented"));
    status.insert(std::pair<int, std::string>(502, "Bad Gateway"));
    status.insert(std::pair<int, std::string>(503, "Service Unavailable"));

    std::time_t t = std::time(NULL);
    std::tm* tm_struct = std::gmtime(&t);

    char buffer[128];
    std::strftime(buffer, sizeof(buffer), "%a, %d %b %Y %H:%M:%S GMT", tm_struct);
    std::string dt(buffer);

    content << "HTTP/1.0 " << status_code << " " << status[status_code] << "\r\n";
    content << "Server: WebServ/42\r\n";
    content << "Date: " << dt << "\r\n";
    content << "Content-Type: " << contentType << "\r\n";
    content << "Content-Length: " << contentLength << "\r\n";
    content << "Connection: close\r\n\r\n";

}

void Response::serveError() {
        
}

Response::~Response() {}