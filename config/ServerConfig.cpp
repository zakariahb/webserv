#include "../webserv.hpp"

ServerConfig::ServerConfig()
    : autoindex(false), timeout(20), client_max_body_size(1024),
      root_set(false), autoindex_set(false), timeout_set(false), client_max_body_size_set(false), _session_manager()
{}

ServerConfig::~ServerConfig() {}

std::vector< std::pair<std::string,int> > ServerConfig::getListens() const { return listens; }
std::string ServerConfig::getRoot() const { return root; }
std::vector<std::string> ServerConfig::getIndex() const { return index; }
bool ServerConfig::getAutoindex() const { return autoindex; }
int ServerConfig::getTimeout() const { return timeout; }
size_t ServerConfig::getClientMaxBodySize() const { return client_max_body_size; }
std::map<int, std::pair<bool, std::string> > ServerConfig::getErrorPages() const { return error_pages; }
const std::map<int, std::pair<bool, std::string> >& ServerConfig::getErrorPages_() const { return error_pages; }
std::vector<Location> ServerConfig::getLocations() const { return locations; }
const std::vector<Location>& ServerConfig::getLocs() const { return locations; }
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
void ServerConfig::addErrorPage(int code, std::pair<bool, std::string> path) { error_pages[code]=path; }
void ServerConfig::addLocation(const Location &loc) { locations.push_back(loc); }

void ServerConfig::applyInheritance()
{
    for (size_t i = 0; i < locations.size(); ++i)
        locations[i].inheritFromServer(*this);
}

void ServerConfig::print() const
{
    std::cout << MAGENTA << " SERVER CONFIGURATION  " << RESET << "\n";
    
    std::cout << GREEN << "Listens:" << RESET << "\n";
    for (size_t i = 0; i < listens.size(); ++i) 
        std::cout << "  • " << CYAN << listens[i].first << ":" << listens[i].second << RESET << "\n";
    
    std::cout << GREEN << "Root Directory:" << RESET << " " << YELLOW << root << RESET << "\n";
    std::cout << GREEN << "Index Files:" << RESET;
    if (index.empty()) std::cout << " (none)";
    else for (size_t i = 0; i < index.size(); ++i) std::cout << " " << CYAN << index[i] << RESET;
    std::cout << "\n";
    
    std::cout << GREEN << "Autoindex:" << RESET << " " << (autoindex ? CYAN "on" : "off") << RESET << "\n";
    
    std::cout << GREEN << "Timeout:" << RESET << " " << CYAN << timeout << "s" << RESET << "\n";
    
    std::cout << GREEN << "Max Body Size:" << RESET << " " << CYAN << client_max_body_size << " bytes" << RESET << "\n";
    
    std::cout << GREEN << "Error Pages:" << RESET << "\n";
    for (std::map<int,std::pair<bool, std::string> >::const_iterator it = error_pages.begin(); it != error_pages.end(); ++it) {
        std::cout << "  • " << YELLOW << it->first << RESET << " → " << (it->second.first == true ? "PATH " : "html ") ;
        if (it->second.second.size() > 50) std::cout << BLUE << "[HARDCODED HTML]" << RESET << "\n";
        else std::cout << CYAN << it->second.second << RESET << "\n";
    }
    
    std::cout << GREEN << "Locations (" << locations.size() << "):" << RESET << "\n";
    for (size_t i = 0; i < locations.size(); ++i) locations[i].print();
    
    std::cout << MAGENTA << "════════════════════════════════════════════\n" << RESET;
}

SessionManager& ServerConfig::getSessionManager() {
    return _session_manager;
}
