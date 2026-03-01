#ifndef CONFIGPARSER_HPP
#define CONFIGPARSER_HPP

#include "../webserv.hpp"

class ConfigParser
{
private:
    std::vector<ServerConfig> servers;

public:
    ConfigParser();
    ~ConfigParser();

    void parseFile(const std::string &filename);
    const std::vector<ServerConfig> &getServers() const;
};

#endif