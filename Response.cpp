#include "Response.hpp"

Response::Response(Request &req): status_code(200),content(""), req(req) {
    if (this->req.isComplete())
        std::cout << std::endl;
    std::time_t now = std::time(0);
    std::string dt = std::ctime(&now);

    content << "HTTP/1.0 " << status_code << " Bad Request\n";
    content << "Server: WebServ/1.0\n";
    content << "Date: " << dt << "";
    content << "Content-Type: text/html\n";
    content << "Content-Length: 157\n";
    content << "Connection: close" << std::endl;

}
void Response::serve() {
    if (req.getMethod() == Method::POST_)
        servePost();
    else if (req.getMethod() == Method::DELETE_)
        serveDelete();
    else if (req.getMethod() == Method::GET_)
        serveGet();
}

void Response::serveGet() {}
void Response::servePost() {}
void Response::serveDelete() {}


Response::~Response() {}