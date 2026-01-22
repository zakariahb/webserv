#include "ServerConfig.hpp"

ServerConfig::ServerConfig()
    : server_name("localhost"),
      auto_index(false),
      timeout(4),
      client_max_body_size(1024)
{
}

ServerConfig::~ServerConfig() {}

std::vector<std::pair<std::string, int> > ServerConfig::getListens() const { return listens; }
std::string ServerConfig::getServerName() const { return server_name; }
std::string ServerConfig::getRoot() const { return root; }
std::vector<std::string> ServerConfig::getIndex() const { return index; }
std::map<int, std::string> ServerConfig::getErrorPages() const { return error_pages; }
size_t ServerConfig::getClientMaxBodySize() const { return client_max_body_size; }
std::vector<Location> ServerConfig::getLocations() const { return locations; }
int ServerConfig::getTimeout() const { return timeout; }
bool ServerConfig::getAutoindex() const { return auto_index; }

void ServerConfig::addListen(const std::string &ip, int port)
{
    bool isLocalhost = (ip == "127.0.0.1" || ip == "127.0" || ip == "localhost");

    for (size_t i = 0; i < listens.size(); i++)
    {
        bool existingIsLocalhost = (listens[i].first == "127.0.0.1" || 
                                    listens[i].first == "127.0" || 
                                    listens[i].first == "localhost");
        if (listens[i].first == ip && listens[i].second == port)
            throw std::runtime_error("Duplicate listen directive");

        if (isLocalhost && existingIsLocalhost && listens[i].second == port)
            throw std::runtime_error("Duplicate listen directive for localhost");
    }

    listens.push_back(std::make_pair(ip, port));
}


void ServerConfig::setServerName(const std::string &name)
{
    server_name = name;
}

void ServerConfig::setRoot(const std::string &r)
{
    root = r;
}

void ServerConfig::setIndex(const std::string &idx)
{
    for (size_t i = 0; i < index.size(); i++)
    {
        if (index[i] == idx)
            throw std::runtime_error("Duplicate index");
    }
    index.push_back(idx);
}

void ServerConfig::setClientMaxBodySize(size_t size)
{
    client_max_body_size = size;
}

void ServerConfig::addErrorPage(int code, const std::string &path)
{
    error_pages[code] = path;
}

void ServerConfig::addLocation(const Location &loc)
{
    for (size_t i = 0; i < locations.size(); i++)
    {
        if (locations[i].getPath() == loc.getPath())
            throw std::runtime_error("Duplicate location block");
    }
    locations.push_back(loc);
}

void ServerConfig::setTimeout(const int &t)
{
    timeout = t;
}

void ServerConfig::setAutoindex(const bool &a)
{
    auto_index = a;
}

void ServerConfig::print() const
{
    std::cout << "SERVER\n";
    std::cout << "server_name: " << server_name << "\n";
    std::cout << "root: " << root << "\n";
    for(size_t i = 0 ; i < index.size(); i++)
        std::cout << "index: " << index[i] << "\n";
    std::cout << "client_max_body_size: " << client_max_body_size << "\n";
    std::cout << "autoindex: " << auto_index << "\n";
    std::cout << "timeout: " << timeout << "\n";

    std::cout << "-- listens --\n";
    for (size_t i = 0; i < listens.size(); i++)
        std::cout << listens[i].first << ":" << listens[i].second << "\n";

    std::cout << "-- error_pages --\n";
    for (std::map<int, std::string>::const_iterator it = error_pages.begin();
         it != error_pages.end(); ++it)
        std::cout << it->first << " -> " << it->second << "\n";

    std::cout << "-- locations --\n";
    for (size_t i = 0; i < locations.size(); i++)
        locations[i].print();

    std::cout << "============================\n";
}
