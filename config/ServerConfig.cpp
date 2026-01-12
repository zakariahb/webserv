#include "ServerConfig.hpp"

ServerConfig::ServerConfig()
    : server_name("localhost"),       // optional default
      index("index.html"),            // optional default
      auto_index(false),              // default: off
      timeout(4),                     // default max timeout in seconds
      client_max_body_size(1024)     // optional default
{}

ServerConfig::~ServerConfig() {}

std::vector<std::pair<std::string, int> > ServerConfig::getListens() const { return listens; }
std::string ServerConfig::getServerName() const { return server_name; }
std::string ServerConfig::getRoot() const { return root; }
std::string ServerConfig::getIndex() const { return index; }
std::map<int, std::string> ServerConfig::getErrorPages() const { return error_pages; }
size_t ServerConfig::getClientMaxBodySize() const { return client_max_body_size; }
std::vector<Location> ServerConfig::getLocations() const { return locations; }
int ServerConfig::getTimeout() const { return timeout;}
bool ServerConfig::getAutoindex() const { return auto_index;}

void ServerConfig::addListen(const std::string &ip, int port)
{
    listens.push_back(std::make_pair(ip, port));
}

void ServerConfig::setServerName(const std::string &name) { server_name = name; }
void ServerConfig::setRoot(const std::string &r) { root = r; }
void ServerConfig::setIndex(const std::string &i) { index = i; }
void ServerConfig::setClientMaxBodySize(size_t size) { client_max_body_size = size; }

void ServerConfig::addErrorPage(int code, const std::string &path)
{
    error_pages[code] = path;
}

void ServerConfig::addLocation(const Location &loc)
{
    locations.push_back(loc);
}

void ServerConfig::setTimeout(const int &t){ timeout = t;}
void ServerConfig::setAutoindex(const bool &a){auto_index = a;}

void ServerConfig::print() const
{
    std::cout << "SERVER" << std::endl;

    std::cout << "Server name: " << server_name << std::endl;
    std::cout << "Root: " << root << std::endl;
    std::cout << "Index: " << index << std::endl;
    std::cout << "Client max body size: " << client_max_body_size << std::endl;
    std::cout << "AutoIndex: " << auto_index << std::endl;
    std::cout << "Timeout: " << timeout << std::endl;

    std::cout << "\n-- Listens --" << std::endl;
    for (size_t i = 0; i < listens.size(); i++)
    {
        std::cout << listens[i].first << ":" << listens[i].second << std::endl;
    }

    std::cout << "\n-- Error pages --" << std::endl;
    for (std::map<int, std::string>::const_iterator it = error_pages.begin();
         it != error_pages.end(); ++it)
    {
        std::cout << it->first << " -> " << it->second << std::endl;
    }

    std::cout << "\n-- Locations --" << std::endl;
    for (size_t i = 0; i < locations.size(); i++)
        locations[i].print();

    std::cout << "============================\n" << std::endl;
}