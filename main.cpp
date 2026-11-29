#include "webserv.hpp"

int shouldStop = 0;

void sigHangler(int sig) {
    (void)sig;
    shouldStop = 1;
}

int main(int argc, char **argv)
{
    std::signal(SIGPIPE, SIG_IGN);
    std::signal(SIGINT, sigHangler);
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

