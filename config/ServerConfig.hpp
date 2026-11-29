#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include "../webserv.hpp"

class ServerConfig
{
private:
    std::vector<std::pair<std::string,int> > listens;
    std::string root;
    std::vector<std::string> index;
    bool autoindex;
    int timeout;
    size_t client_max_body_size;
    std::map<int, std::pair<bool, std::string> > error_pages;
    std::vector<Location> locations;
    bool root_set;
    bool autoindex_set;
    bool timeout_set;
    bool client_max_body_size_set;
    SessionManager _session_manager;
public:
    ServerConfig();
    ~ServerConfig();
    std::vector<std::pair<std::string,int> > getListens() const;
    std::string getRoot() const;
    std::vector<std::string> getIndex() const;
    bool getAutoindex() const;
    int getTimeout() const;
    size_t getClientMaxBodySize() const;
    std::map<int, std::pair<bool, std::string> > getErrorPages() const;
    const std::map<int, std::pair<bool, std::string> >& getErrorPages_() const;
    std::vector<Location> getLocations() const;
    const std::vector<Location>& getLocs() const;
    void addListen(const std::string &ip, int port);
    void setRoot(const std::string &r);
    void setIndex(const std::string &i);
    void setAutoindex(bool a);
    void setTimeout(int t);
    void setClientMaxBodySize(size_t s);
    void addErrorPage(int code, std::pair<bool, std::string> path);
    void addLocation(const Location &loc);
    void applyInheritance();
    void print() const;

    SessionManager& getSessionManager();
    // const SessionManager& getSessionManager() const;

};

#endif
