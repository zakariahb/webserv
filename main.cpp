#include "config/ConfigParser.hpp"
#include <iostream>

int main(int ac, char **av)
{
    // Server server(5600);
    //     server.run();
    
    
    if (ac != 2)
    {
        std::cerr << "Usage: ./webserv config.conf" << std::endl;
        return 1;
    }
    try
    {
        
        ConfigParser parser;
        parser.parseFile(av[1]);

        const std::vector<ServerConfig> &servers = parser.getServers();

        for (size_t i = 0; i < servers.size(); i++)
            servers[i].print();
    }
    catch (std::exception &e)
    {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
