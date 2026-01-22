#include "ConfigParser.hpp"

// ================= UTILS =================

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
    std::string noComment = (pos == std::string::npos) ? line : line.substr(0, pos);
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

    std::string line;
    std::ostringstream content;

    while (std::getline(file, line))
    {
        std::string cleaned = cleanLine(line);
        if (!cleaned.empty())
            content << cleaned << '\n';
    }
    return content.str();
}

// ================= TOKENIZER =================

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

// ================= ARG COLLECTOR =================

static std::vector<std::string> collectArgs(const std::vector<Token> &tokens, size_t &i)
{
    std::vector<std::string> args;

    while (i < tokens.size() && tokens[i].getType_val() != TOKEN_SEMICOLON)
    {
        if (tokens[i].getType_val() != TOKEN_WORD)
            throw std::runtime_error("Invalid argument");
        args.push_back(tokens[i].getToken_val());
        i++;
    }

    if (i >= tokens.size() || tokens[i].getType_val() != TOKEN_SEMICOLON)
        throw std::runtime_error("Missing ';'");

    i++;
    return args;
}

// ================= VALIDATION HELPERS =================

static bool isMethodValid(const std::string &m)
{
    return (m == "GET" || m == "POST" || m == "DELETE");
}

static void checkOnOff(const std::string &v, const std::string &name)
{
    if (v != "on" && v != "off")
        throw std::runtime_error(name + " must be 'on' or 'off'");
}

// ================= PARSER =================

void parseConfigTokens(const std::vector<Token> &tokens,
                       std::vector<ServerConfig> &servers)
{
    ParseState state = NONE;
    ServerConfig currentServer;
    Location currentLocation;

    // duplicate checks
    bool hasServerName = false;
    bool hasRoot = false;

    size_t i = 0;
    while (i < tokens.size())
    {
        // ================= NONE =================
        if (state == NONE)
        {
            if (tokens[i].getType_val() == TOKEN_WORD &&
                tokens[i].getToken_val() == "server")
            {
                if (i + 1 >= tokens.size() ||
                    tokens[i + 1].getType_val() != TOKEN_LBRACE)
                    throw std::runtime_error("Expected '{' after server");

                currentServer = ServerConfig();
                hasServerName = false;
                hasRoot = false;

                state = SERVER;
                i += 2;
            }
            else
                throw std::runtime_error("Only 'server' allowed at top level");
        }

        // ================= SERVER =================
        else if (state == SERVER)
        {
            if (tokens[i].getType_val() == TOKEN_WORD &&
                tokens[i].getToken_val() == "location")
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
            else if (tokens[i].getType_val() == TOKEN_WORD)
            {
                std::string directive = tokens[i].getToken_val();
                i++;

                std::vector<std::string> args = collectArgs(tokens, i);

                // ---- server_name ----
                if (directive == "server_name")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("server_name must have exactly 1 argument");
                    if (hasServerName)
                        throw std::runtime_error("Duplicate server_name");
                    hasServerName = true;
                    currentServer.setServerName(args[0]);
                }

                // ---- root ----
                else if (directive == "root")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("root must have exactly 1 argument");
                    if (hasRoot)
                        throw std::runtime_error("Duplicate root");
                    hasRoot = true;
                    currentServer.setRoot(args[0]);
                }

                // ---- index ----
                else if (directive == "index")
                {
                    if (args.empty())
                        throw std::runtime_error("index must have at least 1 argument");
                    for (size_t j = 0; j < args.size(); j++)
                        currentServer.setIndex(args[j]);
                }

                // ---- client_max_body_size ----
                else if (directive == "client_max_body_size")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("client_max_body_size must have 1 argument");
                    int size = toInt(args[0], "Invalid body size");
                    if (size <= 0)
                        throw std::runtime_error("client_max_body_size must be > 0");
                    currentServer.setClientMaxBodySize(size);
                }

                // ---- listen ----
                else if (directive == "listen")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("listen must be ip:port");

                    size_t pos = args[0].find(':');
                    if (pos == std::string::npos)
                        throw std::runtime_error("listen must be ip:port");

                    int port = toInt(args[0].substr(pos + 1), "Invalid port");
                    if (port < 1 || port > 65535)
                        throw std::runtime_error("Port out of range (1-65535)");

                    currentServer.addListen(args[0].substr(0, pos), port);
                }

                // ---- error_page ----
                else if (directive == "error_page")
                {
                    if (args.size() != 2)
                        throw std::runtime_error("error_page must have 2 arguments");
                    int code = toInt(args[0], "Invalid error code");
                    if (code < 400 || code > 599)
                        throw std::runtime_error("Invalid HTTP error code");
                    currentServer.addErrorPage(code, args[1]);
                }

                // ---- autoindex ----
                else if (directive == "autoindex")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("autoindex must have 1 argument");
                    checkOnOff(args[0], "autoindex");
                    currentServer.setAutoindex(args[0] == "on");
                }

                // ---- timeout ----
                else if (directive == "timeout")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("timeout must have 1 argument");
                    int t = toInt(args[0], "Invalid timeout");
                    if (t < 5 || t > 60)
                        throw std::runtime_error("Timeout must be 5–60 seconds");
                    currentServer.setTimeout(t);
                }

                else
                    throw std::runtime_error("Unknown server directive: " + directive);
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

        // ================= LOCATION =================
        else if (state == LOCATION)
        {
            if (tokens[i].getType_val() == TOKEN_WORD)
            {
                std::string directive = tokens[i].getToken_val();
                i++;

                std::vector<std::string> args = collectArgs(tokens, i);

                if (directive == "root")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("root must have 1 argument");
                    currentLocation.setRoot(args[0]);
                }
                else if (directive == "index")
                {
                    if (args.empty())
                        throw std::runtime_error("index must have at least 1 argument");
                    for (size_t j = 0; j < args.size(); j++)
                        currentLocation.setIndex(args[j]);
                }
                else if (directive == "autoindex")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("autoindex must have 1 argument");
                    checkOnOff(args[0], "autoindex");
                    currentLocation.setAutoindex(args[0] == "on");
                }
                else if (directive == "allowed_methods")
                {
                    if (args.empty())
                        throw std::runtime_error("allowed_methods must have at least 1 method");
                    for (size_t j = 0; j < args.size(); j++)
                    {
                        if (!isMethodValid(args[j]))
                            throw std::runtime_error("Invalid HTTP method: " + args[j]);
                        currentLocation.addAllowedMethod(args[j]);
                    }
                }
                else if (directive == "upload")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("upload must have 1 argument");
                    checkOnOff(args[0], "upload");
                    currentLocation.setUploadEnabled(args[0] == "on");
                }
                else if (directive == "upload_path")
                {
                    if (args.size() != 1)
                        throw std::runtime_error("upload_path must have 1 argument");
                    currentLocation.setUploadPath(args[0]);
                }
                else if (directive == "cgi")
                {
                    if (args.size() != 2)
                        throw std::runtime_error("cgi must have 2 arguments");
                    currentLocation.addCgiExtension(args[0], args[1]);
                }
                else if (directive == "return")
                {
                    if (args.size() != 2)
                        throw std::runtime_error("return must have 2 arguments");
                    int code = toInt(args[0], "Invalid return code");
                    if (code < 300 || code > 599)
                        throw std::runtime_error("Invalid redirect code");
                    currentLocation.setRedirect(code, args[1]);
                }
                else
                    throw std::runtime_error("Unknown location directive: " + directive);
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

// ================= CLASS =================

ConfigParser::ConfigParser() {}
ConfigParser::~ConfigParser() {}

void ConfigParser::parseFile(const std::string &filename)
{
    std::string content = readConfigFile(filename);
    std::vector<Token> tokens = tokenize(content);
    parseConfigTokens(tokens, servers);
}

const std::vector<ServerConfig> &ConfigParser::getServers() const
{
    return servers;
}
