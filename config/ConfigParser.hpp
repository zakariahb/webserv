#ifndef CONFIG_PARSER_HPP
#define CONFIG_PARSER_HPP


#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <stdexcept>

#include "ServerConfig.hpp"

enum TokenType
{
    TOKEN_WORD,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_SEMICOLON
};

struct Token
{
    TokenType type;
    std::string value;
};

enum ParseState
{
    NONE,
    SERVER,
    LOCATION
};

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
