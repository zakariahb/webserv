#include "../webserv.hpp"

static std::string cleanLine(const std::string &line)
{
    size_t pos = line.find('#');
    if (pos == std::string::npos)
        return trim(line);
    return trim(line.substr(0, pos));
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

static size_t toSizeT(const std::string &s, const std::string &err)
{
    std::stringstream ss(s);
    long long value;
    char extra;
    if (!(ss >> value) || (ss >> extra) || value < 0)
        throw std::runtime_error(err);
    return static_cast<size_t>(value);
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

static bool isValidMethod(const std::string &m)
{
    if (m == "GET") return true;
    if (m == "POST") return true;
    if (m == "DELETE") return true;
    return false;
}

static bool isValidCgiExt(const std::string &ext)
{
    if (ext == ".php") return true;
    if (ext == ".py") return true;
    if (ext == ".bla") return true;
    return false;
}

static bool isOnOff(const std::string &v)
{
    if (v == "on") return true;
    if (v == "off") return true;
    return false;
}

static bool isValidHttpErrorCode(int code)
{
    if (code >= 400 && code <= 599) return true;
    return false;
}

static bool isValidTimeOut(int t)
{
    if (t >= 5 && t <= 60) return true;
    return false;
}

static std::map<int, std::pair<bool, std::string> > getDefaultErrorPages() {
    std::map<int, std::pair<bool, std::string> > m;
    m[400] = std::pair<bool, std::string>(false, "<html><head><title>400 Bad Request</title></head><body><center><h1>400 Bad Request</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[401] = std::pair<bool, std::string>(false, "<html><head><title>401 Unauthorized</title></head><body><center><h1>401 Unauthorized</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[403] = std::pair<bool, std::string>(false, "<html><head><title>403 Forbidden</title></head><body><center><h1>403 Forbidden</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[404] = std::pair<bool, std::string>(false, "<html><head><title>404 Not Found</title></head><body><center><h1>404 Not Found</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[405] = std::pair<bool, std::string>(false, "<html><head><title>405 Method Not Allowed</title></head><body><center><h1>405 Method Not Allowed</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[411] = std::pair<bool, std::string>(false, "<html><head><title>411 Length Required</title></head><body><center><h1>411 Length Required</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[413] = std::pair<bool, std::string>(false, "<html><head><title>413 Content Too Large</title></head><body><center><h1>413 Content Too Large</h1></center><hr><center>webserv/1.0</center></body></html>");
    
    m[500] = std::pair<bool, std::string>(false, "<html><head><title>500 Internal Server Error</title></head><body><center><h1>500 Internal Server Error</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[501] = std::pair<bool, std::string>(false, "<html><head><title>501 Not Implemented</title></head><body><center><h1>501 Not Implemented</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[502] = std::pair<bool, std::string>(false, "<html><head><title>502 Bad Gateway</title></head><body><center><h1>502 Bad Gateway</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[503] = std::pair<bool, std::string>(false, "<html><head><title>503 Service Unavailable</title></head><body><center><h1>503 Service Unavailable</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[504] = std::pair<bool, std::string>(false, "<html><head><title>504 Gateway Timeout</title></head><body><center><h1>504 Gateway Timeout</h1></center><hr><center>webserv/1.0</center></body></html>");
    m[505] = std::pair<bool, std::string>(false, "<html><head><title>505 HTTP Version Not Supported</title></head><body><center><h1>505 HTTP Version Not Supported</h1></center><hr><center>webserv/1.0</center></body></html>");
    return m;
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
            current += c;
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

void parseConfigTokens(const std::vector<Token> &tokens,
                       std::vector<ServerConfig> &servers)
{
    ParseState state = NONE;
    ServerConfig currentServer;
    Location currentLocation;
    size_t i = 0;
    while (i < tokens.size())
    {
        try {
            Token token = tokens[i];
            if (state == NONE)
            {
                if (token.getType_val() == TOKEN_WORD &&
                    token.getToken_val() == "server")
                {
                    if (i + 1 >= tokens.size() ||
                        tokens[i + 1].getType_val() != TOKEN_LBRACE)
                        throw std::runtime_error("Expected '{' after server");
                    currentServer = ServerConfig();
                    state = SERVER;
                    i += 2;
                    continue;
                }
                else
                    throw std::runtime_error("Only 'server' allowed at top level");
            }
            else if (state == SERVER)
            {
                if (token.getType_val() == TOKEN_WORD &&
                    token.getToken_val() == "location")
                {
                    if (i + 2 >= tokens.size() ||
                        tokens[i + 1].getType_val() != TOKEN_WORD ||
                        tokens[i + 2].getType_val() != TOKEN_LBRACE)
                        throw std::runtime_error("Invalid location syntax");
                    std::string path = tokens[i + 1].getToken_val();
                    if (path.empty() || path[0] != '/')
                        throw std::runtime_error("Location path must start with '/'");
                    std::vector<Location> existing = currentServer.getLocations();
                    for (size_t k = 0; k < existing.size(); k++)
                    {
                        if (existing[k].getPath() == path)
                            throw std::runtime_error("Duplicate location path: " + path);
                    }
                    currentLocation = Location();
                    currentLocation.setPath(path);
                    state = LOCATION;
                    i += 3;
                    continue;
                }
                else if (token.getType_val() == TOKEN_WORD)
                {
                    std::string directive = token.getToken_val();
                    i++;
                    std::vector<std::string> args = collectArgs(tokens, i);
                    if (directive == "root")
                    {
                        if (args.size() != 1)
                            throw std::runtime_error("root takes exactly one argument");
                        currentServer.setRoot(args[0]);
                    }
                    else if (directive == "index")
                    {
                        for (size_t j = 0; j < args.size(); j++)
                            currentServer.setIndex(args[j]);
                    }
                    else if (directive == "client_max_body_size")
                    {
                        if (args.size() != 1)
                            throw std::runtime_error("client_max_body_size takes one argument");
                        currentServer.setClientMaxBodySize(toSizeT(args[0], "Invalid body size"));
                    }
                    else if (directive == "listen")
                    {
                        if (args.size() != 1)
                            throw std::runtime_error("listen takes one argument");
                        std::string ip = "0.0.0.0";
                        int port;
                        size_t pos = args[0].find(':');
                        if (pos != std::string::npos)
                        {
                            ip = args[0].substr(0, pos);
                            port = toInt(args[0].substr(pos + 1), "Invalid port");
                        }
                        else
                            port = toInt(args[0], "Invalid port");
                        currentServer.addListen(ip, port);
                    }
                    else if (directive == "error_page")
                    {
                        if (args.size() != 2)
                            throw std::runtime_error("error_page takes two arguments");
                        int code = toInt(args[0], "Invalid error code");
                        if (!isValidHttpErrorCode(code))
                            throw std::runtime_error("Invalid HTTP error code");
                        currentServer.addErrorPage(code, std::pair<bool, std::string>(true, args[1]));
                    }
                    else if (directive == "autoindex")
                    {
                        if (args.size() != 1 || !isOnOff(args[0]))
                            throw std::runtime_error("autoindex expects on/off");
                        if (args[0] == "on")
                            currentServer.setAutoindex(true);
                        else
                            currentServer.setAutoindex(false);
                    }
                    else if (directive == "timeout")
                    {
                        if (args.size() != 1)
                            throw std::runtime_error("timeout takes one argument");
                        int t = toInt(args[0], "Invalid timeout");
                        if (!isValidTimeOut(t))
                            throw std::runtime_error("Timeout must be 5-60");
                        currentServer.setTimeout(t);
                    }
                    else
                        throw std::runtime_error("Unknown server directive: " + directive);
                    continue;
                }
                else if (token.getType_val() == TOKEN_RBRACE)
                {
                    if (currentServer.getListens().empty())
                        throw std::runtime_error("Server must have at least one listen directive");
                    if (currentServer.getRoot().empty())
                        throw std::runtime_error("Server must have a root directive");
                    
                    std::map<int, std::pair<bool, std::string> > defaults = getDefaultErrorPages();
                    std::map<int, std::pair<bool, std::string> > current = currentServer.getErrorPages();
                    for (std::map<int, std::pair<bool, std::string> >::iterator it = defaults.begin(); it != defaults.end(); ++it) {
                        if (current.find(it->first) == current.end())
                            currentServer.addErrorPage(it->first, it->second);
                    }
                    
                    if (currentServer.getIndex().empty()) currentServer.setIndex("index.html");
                    servers.push_back(currentServer);
                    state = NONE;
                    i++;
                    continue;
                }
                else
                    throw std::runtime_error("Invalid token in server block");
            }
            else if (state == LOCATION)
            {
                if (token.getType_val() == TOKEN_WORD)
                {
                    std::string directive = token.getToken_val();
                    i++;
                    std::vector<std::string> args = collectArgs(tokens, i);
                    if (directive == "root")
                    {
                        if (args.size() != 1)
                            throw std::runtime_error("root takes one argument");
                        currentLocation.setRoot(args[0]);
                    }
                    else if (directive == "client_max_body_size")
                    {
                        if (args.size() != 1)
                            throw std::runtime_error("client_max_body_size takes one argument");
                        currentLocation.setClientMaxBodySize(toSizeT(args[0], "Invalid body size"));
                    }
                    else if (directive == "index")
                    {
                        for (size_t j = 0; j < args.size(); j++)
                            currentLocation.setIndex(args[j]);
                    }
                    else if (directive == "autoindex")
                    {
                        if (args.size() != 1 || !isOnOff(args[0]))
                            throw std::runtime_error("autoindex expects on/off");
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
                                throw std::runtime_error("Invalid HTTP method");
                            currentLocation.addAllowedMethod(args[j]);
                        }
                    }
                    else if (directive == "upload")
                    {
                        if (args.size() != 1 || !isOnOff(args[0]))
                            throw std::runtime_error("upload expects on/off");
                        if (args[0] == "on")
                            currentLocation.setUploadEnabled(true);
                        else
                            currentLocation.setUploadEnabled(false);
                    }
                    else if (directive == "upload_path")
                    {
                        if (args.size() != 1)
                            throw std::runtime_error("upload_path takes one argument");
                        currentLocation.setUploadPath(args[0]);
                    }
                    else if (directive == "cgi")
                    {
                        if (args.size() != 2 || !isValidCgiExt(args[0]))
                            throw std::runtime_error("Invalid cgi directive");
                        currentLocation.addCgiExtension(args[0], args[1]);
                    }
                    else if (directive == "return")
                    {
                        if (args.size() != 2)
                            throw std::runtime_error("return takes two arguments");
                        int code = toInt(args[0], "Invalid return code");
                        if (code < 301 || code > 308)
                            throw std::runtime_error("Return code must be between 301 and 308");
                        currentLocation.setRedirect(code, args[1]);
                    }
                    else
                        throw std::runtime_error("Unknown location directive: " + directive);
                    continue;
                }
                else if (token.getType_val() == TOKEN_RBRACE)
                {
                    currentServer.addLocation(currentLocation);
                    state = SERVER;
                    i++;
                    continue;
                }
                else
                    throw std::runtime_error("Invalid token in location block");
            }
        } catch (const std::exception &e) {
            std::cerr << YELLOW << "[WARN] Skipping malformed server/location block: " << e.what() << RESET << std::endl;
            state = NONE;
            while (i < tokens.size() && !(tokens[i].getType_val() == TOKEN_WORD && tokens[i].getToken_val() == "server"))
                i++;
        }
    }
}

ConfigParser::ConfigParser() {}
ConfigParser::~ConfigParser() {}

void ConfigParser::parseFile(const std::string &filename)
{
    std::string content = readConfigFile(filename);
    std::vector<Token> tokens = tokenize(content);
    parseConfigTokens(tokens, servers);
    for (size_t i = 0; i < servers.size(); i++) {
        servers[i].applyInheritance();
    }
}

const std::vector<ServerConfig> &ConfigParser::getServers() const
{
    return servers;
}
