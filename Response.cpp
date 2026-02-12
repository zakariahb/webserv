#include "Response.hpp"


Response::Response(Request &req): status_code(200),content(""), req(req) {
    if (this->req.isComplete())
        std::cout << std::endl;

    

}
void Response::serve() {
    std::string path = "/www/static";
    std::string filePath = path + req.getPath();
    if (access(filePath.c_str(), F_OK) != 0)
        status_code = 404;
    else if (access(filePath.c_str(), R_OK) != 0)
        status_code = 403;

    if (req.getMethod() == Method::POST_)
        servePost();
    else if (req.getMethod() == Method::DELETE_)
        serveDelete();
    else if (req.getMethod() == Method::GET_)
        serveGet();
}

void Response::serveGet() {
    if (status_code >= 400) {
        serveError(status_code);
        return ;
    }
}
void Response::servePost() {}
void Response::serveDelete() {}

void Response::serveError(int sc) {
    std::map<int, std::string> errorResponse;
    errorResponse.insert(std::pair<int, std::string>(401, "Unauthorized"));
    errorResponse.insert(std::pair<int, std::string>(403, "Forbidden"));
    errorResponse.insert(std::pair<int, std::string>(404, "Not Found"));

    errorResponse.insert(std::pair<int, std::string>(500, "Internal Server Error"));
    errorResponse.insert(std::pair<int, std::string>(501, "Not Implemented"));
    errorResponse.insert(std::pair<int, std::string>(502, "Bad Gateway"));
    errorResponse.insert(std::pair<int, std::string>(503, "Service Unavailable"));
    

    std::time_t now = std::time(0);
    std::string dt = std::ctime(&now);
    content << "HTTP/1.0 " << sc << " " << errorResponse[sc] << "\r\n";
    content << "Server: WebServ/1.0\r\n";
    content << "Date: " << dt << "";
    content << "Content-Type: text/html\r\n";
    content << "Content-Length: 157\r\n";
    content << "Connection: close\r\n";

    std::cout << content.str();
}

Response::~Response() {}