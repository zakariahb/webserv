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
    content << "Connection: close\n\n";

    content << "<html>\n";
    content << "<head><title>400 Bad Request</title></head>\n";
    content << "<body>\n";
    content << "<center><h1>400 Bad Request</h1></center>\n";
    content << "<hr><center>nginx/1.29.4</center>\n";
    content << "</body>\n";
    content << "</html>";
}
void Response::serve() {
    std::cout << content.str() << std::endl;
}
Response::~Response() {}