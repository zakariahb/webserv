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
    Request request(file);
   
    return 0;
}
