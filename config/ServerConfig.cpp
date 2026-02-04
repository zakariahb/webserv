#include "../webserv.hpp"

ServerConfig::ServerConfig()
    : autoindex(false), timeout(5), client_max_body_size(1024),
      root_set(false), autoindex_set(false), timeout_set(false), client_max_body_size_set(false)
{}

ServerConfig::~ServerConfig() {}

std::vector< std::pair<std::string,int> > ServerConfig::getListens() const { return listens; }
std::string ServerConfig::getRoot() const { return root; }
std::vector<std::string> ServerConfig::getIndex() const { return index; }
bool ServerConfig::getAutoindex() const { return autoindex; }
int ServerConfig::getTimeout() const { return timeout; }
size_t ServerConfig::getClientMaxBodySize() const { return client_max_body_size; }
std::map<int,std::string> ServerConfig::getErrorPages() const { return error_pages; }
std::vector<Location> ServerConfig::getLocations() const { return locations; }

void ServerConfig::addListen(const std::string &ip,int port)
{
    std::pair<std::string,int> p(ip, port);
    listens.push_back(p);
}

void ServerConfig::setRoot(const std::string &r) { root_set=true; root=r; }
void ServerConfig::setIndex(const std::string &i) { index.push_back(i); }
void ServerConfig::setAutoindex(bool a) { autoindex_set=true; autoindex=a; }
void ServerConfig::setTimeout(int t) { timeout_set=true; timeout=t; }
void ServerConfig::setClientMaxBodySize(size_t s) { client_max_body_size_set=true; client_max_body_size=s; }
void ServerConfig::addErrorPage(int code,const std::string &path) { error_pages[code]=path; }
void ServerConfig::addLocation(const Location &loc) { locations.push_back(loc); }

void ServerConfig::applyInheritance()
{
    for (size_t i = 0; i < locations.size(); ++i)
        locations[i].inheritFromServer(*this);
}

void ServerConfig::print() const
{
    std::cout << "SERVER CONFIG\n";
    std::cout << "Root: " << root << "\n";
    std::cout << "Autoindex: " << (autoindex ? "on" : "off") << "\n";
    std::cout << "Timeout: " << timeout << "\n";
    std::cout << "ClientMaxBodySize: " << client_max_body_size << "\n";
    std::cout << "Indexes:";
    for (size_t i = 0; i < index.size(); ++i)
        std::cout << " " << index[i];
    std::cout << "\n";
    std::cout << "Error pages:\n";
    for (std::map<int,std::string>::const_iterator it = error_pages.begin(); it != error_pages.end(); ++it)
        std::cout << " " << it->first << " -> " << it->second << "\n";
    std::cout << "Listens:\n";
    for (size_t i = 0; i < listens.size(); ++i)
        std::cout << " " << listens[i].first << ":" << listens[i].second << "\n";
    std::cout << "Locations:\n";
    for (size_t i = 0; i < locations.size(); ++i)
        locations[i].print();
    std::cout << "======================\n";
}


