#include "ConfigParser.hpp"

std::string cleanLine(const std::string &line)
{
    std::string l = line;
    size_t pos = l.find('#');
    if (pos != std::string::npos)
        l = l.substr(0, pos);

    size_t start = 0;
    while (start < l.size() && std::isspace(l[start]))
        start++;

    size_t end = l.size();
    while (end > start && std::isspace(l[end - 1]))
        end--;

    if (start >= end)
        return "";
    return l.substr(start, end - start);
}

std::string cleaner_liner(const std::string &filename)
{
    std::ifstream file(filename.c_str());
    if (!file.is_open())
        throw std::runtime_error("Cannot open config file");

    std::string line;
    std::string result;

    while (std::getline(file, line))
        result += cleanLine(line) + " ";

    return result;
}

std::vector<Token> tokenize(const std::string &input)
{
    std::vector<Token> tokens;
    std::string current;
    Token t = Token(TOKEN_NONE, "");

    for (size_t i = 0; i < input.size(); i++)
    {
        char c = input[i];
        
        if (std::isspace(c))
        {
            if (!current.empty())
            {
                t.setToken(TOKEN_WORD, current);
                tokens.push_back(t);
                current.clear();
            }
        }
        else if (c == '{' || c == '}' || c == ';')
        {
            if (!current.empty())
            {
                t.setToken(TOKEN_WORD, current);
                tokens.push_back(t);
                current.clear();
            }

            if (c == '{')
                t.setToken(TOKEN_LBRACE, "");
            else if (c == '}')
            t.setToken(TOKEN_RBRACE, "");
            else
                t.setToken(TOKEN_SEMICOLON, "");
            tokens.push_back(t);
        }
        else
            current += c;
    }

    if (!current.empty())
    {
        t.setToken(TOKEN_WORD, current);
        tokens.push_back(t);
    }

    return tokens;
}

void parseConfigTokens( const std::vector<Token> &tokens,
    std::vector<ServerConfig> &servers)
{
    ParseState state = NONE;
    ServerConfig currentServer;
    Location currentLocation;

    size_t i = 0;
    while (i < tokens.size())
    {
        if (state == NONE)
        {
            if (tokens[i].getType_val() == TOKEN_WORD && tokens[i].getToken_val() == "server")
            {
                if (i + 1 >= tokens.size() || tokens[i + 1].getType_val() != TOKEN_LBRACE)
                    throw std::runtime_error("Expected '{' after server");

                currentServer = ServerConfig();
                state = SERVER;
                i += 2;
            }
            else
                throw std::runtime_error("Unexpected token outside server");
        }

        else if (state == SERVER)
        {
            if (tokens[i].getType_val() == TOKEN_WORD && tokens[i].getToken_val() == "location")
            {
                if (i + 2 >= tokens.size() || tokens[i + 1].getType_val()  != TOKEN_WORD || tokens[i + 2].getType_val() != TOKEN_LBRACE)
                    throw std::runtime_error("Invalid location directive");

                currentLocation = Location();
                currentLocation.setPath(tokens[i + 1].getToken_val());
                state = LOCATION;
                i += 3;
            }
            else if (tokens[i].getType_val() == TOKEN_WORD)
            {
                std::string directive = tokens[i].getToken_val();
                i++;

                std::vector<std::string> args;
                while (i < tokens.size() && tokens[i].getType_val() != TOKEN_SEMICOLON)
                {
                    if (tokens[i].getType_val() != TOKEN_WORD)
                        throw std::runtime_error("Invalid token in server directive");
                    args.push_back(tokens[i].getToken_val());
                    i++;
                }

                if (i >= tokens.size() || tokens[i].getType_val() != TOKEN_SEMICOLON)
                    throw std::runtime_error("Missing ';' in server directive");

                i++;

                if (directive == "server_name" && args.size() == 1)
                    currentServer.setServerName(args[0]);

                else if (directive == "root" && args.size() == 1)
                    currentServer.setRoot(args[0]);

                else if (directive == "index" && args.size() == 1)
                    currentServer.setIndex(args[0]);

                else if (directive == "client_max_body_size" && args.size() == 1)
                    currentServer.setClientMaxBodySize(std::atoi(args[0].c_str()));

                else if (directive == "listen" && args.size() == 1)
                {
                    size_t pos = args[0].find(':');
                    if (pos == std::string::npos)
                        throw std::runtime_error("Invalid listen format");

                    std::string ip = args[0].substr(0, pos);
                    int port = std::atoi(args[0].substr(pos + 1).c_str());
                    currentServer.addListen(ip, port);
                }

                else if (directive == "error_page" && args.size() == 2)
                {
                    int code = std::atoi(args[0].c_str());
                    currentServer.addErrorPage(code, args[1]);
                }
                else if(directive == "auto_index" && args.size() == 1)
                {
                    currentServer.setAutoindex(args[0] == "on");
                }
                else if(directive == "timeout" && args.size() == 1)
                {
                    int timeout = std::atoi(args[0].c_str());
                    if(timeout >= 60 || timeout <= 4)
                            throw std::runtime_error("Error Timeout");
                    currentServer.setTimeout(timeout);
                }
                else
                    throw std::runtime_error("Unknown or invalid server directive");
            }
            else if (tokens[i].getType_val() == TOKEN_RBRACE)
            {
                servers.push_back(currentServer);
                state = NONE;
                i++;
            }
            else
                throw std::runtime_error("Invalid token in server block");
        }

        else if (state == LOCATION)
        {
            if (tokens[i].getType_val() == TOKEN_WORD)
            {
                std::string directive = tokens[i].getToken_val();
                i++;

                std::vector<std::string> args;
                while (i < tokens.size() && tokens[i].getType_val() != TOKEN_SEMICOLON)
                {
                    if (tokens[i].getType_val() != TOKEN_WORD)
                        throw std::runtime_error("Invalid token in location directive");
                    args.push_back(tokens[i].getToken_val());
                    i++;
                }

                if (i >= tokens.size() || tokens[i].getType_val() != TOKEN_SEMICOLON)
                    throw std::runtime_error("Missing ';' in location directive");

                i++;

                if (directive == "root" && args.size() == 1)
                    currentLocation.setRoot(args[0]);

                else if (directive == "index" && args.size() == 1)
                    currentLocation.setIndex(args[0]);

                else if (directive == "autoindex" && args.size() == 1)
                    currentLocation.setAutoindex(args[0] == "on");

                else if (directive == "allowed_methods" && args.size() >= 1)
                {
                    for (size_t j = 0; j < args.size(); j++)
                        currentLocation.addAllowedMethod(args[j]);
                }

                else if (directive == "upload" && args.size() == 1)
                    currentLocation.setUploadEnabled(args[0] == "on");

                else if (directive == "upload_path" && args.size() == 1)
                    currentLocation.setUploadPath(args[0]);

                else if (directive == "cgi" && args.size() == 2)
                    currentLocation.addCgiExtension(args[0], args[1]);

                else if (directive == "return" && args.size() == 2)
                {
                    int code = std::atoi(args[0].c_str());
                    currentLocation.setRedirect(code, args[1]);
                }

                else
                    throw std::runtime_error("Unknown or invalid location directive");
            }
            else if (tokens[i].getType_val() == TOKEN_RBRACE)
            {
                currentServer.addLocation(currentLocation);
                state = SERVER;
                i++;
            }
            else
                throw std::runtime_error("Invalid token in location block");
        }
    }

    if (state != NONE)
        throw std::runtime_error("Unclosed block");
}

ConfigParser::ConfigParser() {}
ConfigParser::~ConfigParser() {}

void ConfigParser::parseFile(const std::string &filename)
{
    std::string content = cleaner_liner(filename);
    std::vector<Token> tokens = tokenize(content);
    parseConfigTokens(tokens, servers);
}

const std::vector<ServerConfig> &ConfigParser::getServers() const { return servers; }
