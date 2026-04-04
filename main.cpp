#include "webserv.hpp"

int main(int argc, char **argv)
{
    signal(SIGPIPE, SIG_IGN);
    std::srand(time(0));
    try
    {
        ConfigParser parser;
        if (argc == 1)
            parser.parseFile("default.conf");
        else
            parser.parseFile(argv[1]);
        std::vector<ServerConfig> configs = parser.getServers();
        ServerManager manager(configs);
        manager.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << "Fatal Error: " << e.what() << std::endl;
        return 1;
    }
    return 0;
}

