#include "Request.hpp"
#include "Response.hpp"

int main()
{
    // std::cout << "Hello " << std::endl;
    std::string rawData = "GET /index.html HTTP/1.0      ";
    Request request(rawData);
    // Response response(request);
    // response.serve();
    return 0;
}
