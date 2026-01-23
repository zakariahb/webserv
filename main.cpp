#include "Request.hpp"
#include "Response.hpp"
#include <fstream>

std::string readFile(const std::string& filename)
{
    std::ifstream file(filename.c_str(), std::ios::binary);
    if (!file)
        return "";
    
    file.seekg(0, std::ios::end);
    std::string content;
    content.resize(file.tellg());
    file.seekg(0, std::ios::beg);
    file.read(&content[0], content.size());
    return content;
}

int main()
{
    std::string rawData = readFile("query.conf");
    Request request(rawData);
    // Response response(request);
    // response.serve();
    return 0;
}
