#include "Response.hpp"

Response::Response(Request req): status_code(400),content("") {
    content += "HTTP/1.1 " + status_code; content += " Bad Request\n";
    content += "Server: nginx/1.29.4\n";
    content += "Date: Thu, 15 Jan 2026 09:16:20 GMT\n";
    content += "Content-Type: text/html\n";
    content += "Content-Length: 157\n";
    content += "Connection: close\n\n";

    content += "<html>\n";
    content += "<head><title>400 Bad Request</title></head>\n";
    content += "<body>\n";
    content += "<center><h1>400 Bad Request</h1></center>\n";
    content += "<hr><center>nginx/1.29.4</center>\n";
    content += "</body>\n";
    content += "</html>";
}
void Response::serve() {
    std::cout << content << std::endl;
}
Response::~Response() {}