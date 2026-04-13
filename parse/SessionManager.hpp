#ifndef SESSIONMANAGER_HPP
#define SESSIONMANAGER_HPP

#include "../webserv.hpp"

typedef std::map<std::string, std::string> t_session;

class SessionManager {
private:
    std::map<std::string, t_session > _sessions;
public:
    SessionManager();
    ~SessionManager();
    t_session* getSession(const std::string &sessionId);
    void removeSession(const std::string &sessionId);
    std::string addSession(t_session session);
    void printSessions();
    static t_session parseCookies(const std::string& header);
    static std::string generateSessionId();

};

#endif