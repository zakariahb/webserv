#include "Request.hpp"
#include "Response.hpp"

int main()
{
    std::cout << "Hello " << std::endl;
    std::string rawData = "";
    Request request(rawData);
    // Response response(request);
    return 0;
}
