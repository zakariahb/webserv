#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include <string>
#include <vector>
#include <map>
#include <utility>
#include <stdexcept>
#include <iostream>
#include "Location.hpp"

class ServerConfig
{
    private:
        std::vector<std::pair<std::string, int> > listens;
        std::string server_name;
        std::string root;
        std::vector<std::string> index;
        bool auto_index;
        int timeout;
        std::map<int, std::string> error_pages;
        size_t client_max_body_size;
        std::vector<Location> locations;

        bool hasserver_name;
        bool has_root;
        bool hasauto_index;
        bool hastime_out;
        bool has_client_maxbs;
    public:
        ServerConfig();
        ~ServerConfig();

        std::vector<std::pair<std::string, int> > getListens() const;
        std::string getServerName() const;
        std::string getRoot() const;
        std::vector<std::string> getIndex() const;
        std::map<int, std::string> getErrorPages() const;
        size_t getClientMaxBodySize() const;
        std::vector<Location> getLocations() const;
        int getTimeout() const;
        bool getAutoindex() const;

        void addListen(const std::string &ip, int port);
        void setServerName(const std::string &name);
        void setRoot(const std::string &r);
        void setIndex(const std::string &i);
        void addErrorPage(int code, const std::string &path);
        void setClientMaxBodySize(size_t size);
        void addLocation(const Location &loc);
        void setTimeout(const int &t);
        void setAutoindex(const bool &a);

        void print() const;
};

#endif
