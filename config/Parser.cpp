#include "Parser.hpp"

static std::string trim(const std::string &s)
{
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
        start++;

    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
        end--;

    return s.substr(start, end - start);
}

static std::string cleanLine(const std::string &line)
{
    size_t pos = line.find('#');
    std::string noComment;
    if (pos == std::string::npos)
        noComment = line;
    else
        noComment = line.substr(0, pos);

    return trim(noComment);
}

static int toInt(const std::string &s, const std::string &err)
{
    std::stringstream ss(s);
    int value;
    char extra;
    if (!(ss >> value) || (ss >> extra))
        throw std::runtime_error(err);

    return value;
}

static std::string readConfigFile(const std::string &filename)
{
    std::ifstream file(filename.c_str());
    if (!file)
        throw std::runtime_error("Cannot open config file");

    std::ostringstream content;
    std::string line;

    while (std::getline(file, line))
    {
        std::string cleaned = cleanLine(line);
        if (!cleaned.empty())
            content << cleaned << '\n';
    }

    return content.str();
}

static bool isValidMethod(const std::string &method)
{
    if (method == "GET")
        return true;
    else if (method == "POST")
        return true;
    else if (method == "DELETE")
        return true;
    else
        return false;
}

static bool isValidCgiExt(const std::string &ext)
{
    if (ext == ".php")
        return true;
    else if (ext == ".py")
        return true;
    else
        return false;
}

static bool isOnOff(const std::string &value)
{
    if (value == "on")
        return true;
    else if (value == "off")
        return true;
    else
        return false;
}

static bool isValidHttpErrorCode(int code)
{
    if (code >= 400 && code <= 599)
        return true;
    else
        return false;
}

static bool isValidTimeOut(int time)
{
    if (time >= 5 && time <= 60)
        return true;
    else
        return false;
}

std::vector<Token> tokenize(const std::string &input)
{
    std::vector<Token> tokens;
    std::string current;

    for (size_t i = 0; i < input.size(); i++)
    {
        char c = input[i];

        if (std::isspace(static_cast<unsigned char>(c)))
        {
            if (!current.empty())
            {
                tokens.push_back(Token(TOKEN_WORD, current));
                current.clear();
            }
        }
        else if (c == '{' || c == '}' || c == ';')
        {
            if (!current.empty())
            {
                tokens.push_back(Token(TOKEN_WORD, current));
                current.clear();
            }

            if (c == '{')
                tokens.push_back(Token(TOKEN_LBRACE, ""));
            else if (c == '}')
                tokens.push_back(Token(TOKEN_RBRACE, ""));
            else
                tokens.push_back(Token(TOKEN_SEMICOLON, ""));
        }
        else
        {
            current += c;
        }
    }

    if (!current.empty())
        tokens.push_back(Token(TOKEN_WORD, current));

    return tokens;
}

static std::vector<std::string> collectArgs(const std::vector<Token> &tokens, size_t &i)
{
    std::vector<std::string> args;

    while (i < tokens.size() && tokens[i].getType_val() != TOKEN_SEMICOLON)
    {
        if (tokens[i].getType_val() != TOKEN_WORD)
            throw std::runtime_error("Invalid argument");

        std::string arg = tokens[i].getToken_val();
        if (trim(arg).empty())
            throw std::runtime_error("Empty argument");

        args.push_back(arg);
        i++;
    }

    if (i >= tokens.size() || tokens[i].getType_val() != TOKEN_SEMICOLON)
        throw std::runtime_error("Missing ';'");

    i++;
    return args;
}

void parseConfigTokens(const std::vector<Token> &tokens, std::vector<ServerConfig> &servers)
{
    ParseState state = NONE;
    ServerConfig currentServer;
    Location currentLocation;
    size_t i = 0;

    while (i < tokens.size())
    {
        Token token = tokens[i];

        if (state == NONE)
        {
            if (token.getType_val() == TOKEN_WORD && token.getToken_val() == "server")
            {
                if (i + 1 >= tokens.size() || tokens[i + 1].getType_val() != TOKEN_LBRACE)
                    throw std::runtime_error("Expected '{' after server");

                currentServer = ServerConfig();
                state = SERVER;
                i += 2;
            }
            else
            {
                throw std::runtime_error("Only 'server' allowed at top level");
            }
        }
        else if (state == SERVER)
        {
            if (token.getType_val() == TOKEN_WORD && token.getToken_val() == "location")
            {
                if (i + 2 >= tokens.size() ||
                    tokens[i + 1].getType_val() != TOKEN_WORD ||
                    tokens[i + 2].getType_val() != TOKEN_LBRACE)
                    throw std::runtime_error("Invalid location syntax");

                std::string path = tokens[i + 1].getToken_val();
                if (path.empty() || path[0] != '/')
                    throw std::runtime_error("Location path must start with '/'");

                currentLocation = Location();
                currentLocation.setPath(path);
                state = LOCATION;
                i += 3;
            }
            else if (token.getType_val() == TOKEN_WORD)
            {
                std::string directive = token.getToken_val();
                i++;
                std::vector<std::string> args = collectArgs(tokens, i);

                if (directive == "root")
                {
                    currentServer.setRoot(args[0]);
                }
                else if (directive == "index")
                {
                    for (size_t j = 0; j < args.size(); j++)
                        currentServer.setIndex(args[j]);
                }
                else if (directive == "client_max_body_size")
                {
                    currentServer.setClientMaxBodySize(toInt(args[0], "Invalid body size"));
                }
                else if (directive == "listen")
                {
                    if (args.empty())
                        throw std::runtime_error("Listen directive requires argument");

                    std::string ip = "0.0.0.0";
                    int port;
                    size_t pos = args[0].find(':');

                    if (pos != std::string::npos)
                    {
                        ip = args[0].substr(0, pos);
                        port = toInt(args[0].substr(pos + 1), "Invalid port");
                    }
                    else
                    {
                        port = toInt(args[0], "Invalid port");
                    }

                    currentServer.addListen(ip, port);
                }
                else if (directive == "error_page")
                {
                    int code = toInt(args[0], "Invalid error code");
                    if (!isValidHttpErrorCode(code))
                        throw std::runtime_error("Invalid HTTP error code: " + args[0]);
                    currentServer.addErrorPage(code, args[1]);
                }
                else if (directive == "autoindex")
                {
                    if (!isOnOff(args[0]))
                        throw std::runtime_error("Invalid autoindex value: " + args[0]);
                    if (args[0] == "on")
                        currentServer.setAutoindex(true);
                    else
                        currentServer.setAutoindex(false);
                }
                else if (directive == "timeout")
                {
                    int timeout = toInt(args[0], "Invalid timeout");
                    if (!isValidTimeOut(timeout))
                        throw std::runtime_error("Timeout must be 5-60 seconds");
                    currentServer.setTimeout(timeout);
                }
                else
                {
                    throw std::runtime_error("Unknown server directive: " + directive);
                }
            }
            else if (token.getType_val() == TOKEN_RBRACE)
            {
                if (currentServer.getListens().empty())
                    throw std::runtime_error("Server must have at least one listen directive");

                if (currentServer.getRoot().empty())
                    throw std::runtime_error("Server must have root directive");

                if (currentServer.getIndex().empty())
                    currentServer.setIndex("index.html");

                servers.push_back(currentServer);
                state = NONE;
                i++;
            }
            else
            {
                throw std::runtime_error("Invalid token in server block");
            }
        }
        else if (state == LOCATION)
        {
            if (token.getType_val() == TOKEN_WORD)
            {
                std::string directive = token.getToken_val();
                i++;
                std::vector<std::string> args = collectArgs(tokens, i);

                if (directive == "root")
                    currentLocation.setRoot(args[0]);
                else if (directive == "index")
                {
                    for (size_t j = 0; j < args.size(); j++)
                        currentLocation.setIndex(args[j]);
                }
                else if (directive == "autoindex")
                {
                    if (!isOnOff(args[0]))
                        throw std::runtime_error("Invalid autoindex value: " + args[0]);

                    if (args[0] == "on")
                        currentLocation.setAutoindex(true);
                    else
                        currentLocation.setAutoindex(false);
                }
                else if (directive == "allowed_methods")
                {
                    for (size_t j = 0; j < args.size(); j++)
                    {
                        if (!isValidMethod(args[j]))
                            throw std::runtime_error("Invalid HTTP method: " + args[j]);
                        currentLocation.addAllowedMethod(args[j]);
                    }
                }
                else if (directive == "upload")
                {
                    if (!isOnOff(args[0]))
                        throw std::runtime_error("Invalid upload value: " + args[0]);

                    if (args[0] == "on")
                        currentLocation.setUploadEnabled(true);
                    else
                        currentLocation.setUploadEnabled(false);
                }
                else if (directive == "upload_path")
                    currentLocation.setUploadPath(args[0]);
                else if (directive == "cgi")
                {
                    if (args.size() != 2)
                        throw std::runtime_error("CGI directive requires exactly 2 arguments");
                    if (!isValidCgiExt(args[0]))
                        throw std::runtime_error("Invalid CGI extension: " + args[0]);

                    currentLocation.addCgiExtension(args[0], args[1]);
                }
                else if (directive == "return")
                    currentLocation.setRedirect(toInt(args[0], "Invalid return code"), args[1]);
                else
                    throw std::runtime_error("Unknown location directive: " + directive);
            }
            else if (token.getType_val() == TOKEN_RBRACE)
            {
                currentServer.addLocation(currentLocation);
                state = SERVER;
                i++;
            }
            else
            {
                throw std::runtime_error("Invalid token in location block");
            }
        }
    }

    if (state != NONE)
        throw std::runtime_error("Unclosed block");
}

ConfigParser::ConfigParser() {}
ConfigParser::~ConfigParser() {}

void ConfigParser::parseFile(const std::string &filename)
{
    std::string content = readConfigFile(filename);
    std::vector<Token> tokens = tokenize(content);
    parseConfigTokens(tokens, servers);

    for (size_t i = 0; i < servers.size(); i++)
        servers[i].applyInheritance();
}

const std::vector<ServerConfig> &ConfigParser::getServers() const
{
    return servers;
}
