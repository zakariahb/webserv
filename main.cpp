#include "Request.hpp"
#include "Response.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <iterator>
#include <algorithm> 

std::vector<char> readFile(const std::string& filename)
{
    std::ifstream file(filename.c_str(), std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return std::vector<char>();
    }
    
    // Get file size for reserve (optimization)
    file.seekg(0, std::ios::end);
    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    std::vector<char> content;
    content.reserve(size); // Pre-allocate to avoid reallocations
    
    content.assign(std::istreambuf_iterator<char>(file), 
                   std::istreambuf_iterator<char>());
    
    return content;
}

int main()
{
    std::vector<char> rawData = readFile("query.txt");
    Request request(rawData);
    // Response response(request);
    // response.serve();
    return 0;
}
