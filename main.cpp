#include "Request.hpp"
#include "Response.hpp"
#include <iostream>
#include <fstream>
#include <vector>
#include <iterator>
#include <algorithm> 
#include <ctime>

int main()
{
    Request request;

    std::srand(std::time(NULL));

    std::ifstream file("query.txt",std::ios::in | std::ios::binary);
    if (!file)
        return 1;
    
    while (true) {
        int buff_size = (std::rand() % 42) + 1; 
        std::vector<char> buffer (buff_size);
        file.read(buffer.data(), buff_size);
        request.parseBuffer(buffer);
        
        std::streamsize bytes = file.gcount();
        if (bytes == 0)
        {
            std::cout << "-" << std::endl;
            break ;
        }
        std::cout << "/READING WITH BUFFER: "<< buff_size << " BYTES: " << bytes << "/"<< std::endl;

        std::cout << buffer.data(); 
    }
    return 0;
}
