#ifndef SESSIONMANAGER_HPP
#define SESSIONMANAGER_HPP

#include "../webserv.hpp"

class SessionManager {
private:
    std::map<std::string, std::map<std::string, std::string> > _sessions;
public:
    SessionManager();
    ~SessionManager();
    std::map<std::string, std::string> getSession(std::string key);
    void addSession(std::string key, std::map<std::string, std::string> value);
    void removeSession(std::string key);

};

#endif