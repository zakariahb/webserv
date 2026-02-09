#include "Request.hpp"
#include "Response.hpp"
#include <iostream>
#include <vector>
#include <iterator>
#include <algorithm> 
#include <ctime>

int main()
{
    

    std::srand(std::time(NULL));

    std::ifstream file("query.txt",std::ios::in | std::ios::binary);
    if (!file)
        return 1;
    Request req;
    std::cout << << std::endl;
    while (!req.isComplete() && !req.hasFailed()) {
        int buff_size = (std::rand() % 42) + 1; 
        std::vector<char> chunk (buff_size);
        file.read(chunk.data(), buff_size);
        std::streamsize bytes = file.gcount();
        if (bytes == 0)
            break ;
        req.feedData(chunk);
    }
    
    Response res(req);
    res.serve();
   
    return 0;
}
