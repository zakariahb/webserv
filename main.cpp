#include "Request.hpp"
#include "Response.hpp"

int main()
{
    std::cout << "Hello " << std::endl;
    std::string rawData = "GET /";
    Request request(rawData);
    Response response(request);
    
    // Response response(request);
    return 0;
}
