#include "../webserv.hpp"

SessionManager::SessionManager() {
    std::srand(time(NULL));
    std::cout << "SessionManager CREATED" << std::endl;
}

t_session* SessionManager::getSession(const std::string &sessionId) {
    std::map<std::string, t_session>::iterator lookup = _sessions.find(sessionId);
    if (lookup != _sessions.end())
        return &lookup->second;
    return NULL;
}

std::string SessionManager::addSession(t_session session) {
    std::string newSessionId = generateSessionId();
    _sessions[newSessionId] = session;
    return newSessionId;
}



void SessionManager::removeSession(const std::string &sessionId) {
    _sessions.erase(sessionId);
}

std::string SessionManager::generateSessionId() {
    std::string tmp = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    const int SESSION_LENGTH = 32;
    std::string sessionId;

    for (int i = 0; i < SESSION_LENGTH; i++)
        sessionId += tmp[std::rand() % tmp.size()];
    return sessionId;
}

void SessionManager::printSessions() {
    std::cout << RESET << GREEN << "Session list: -------" << std::endl;
    for (std::map<std::string, t_session>::iterator it = _sessions.begin(); it != _sessions.end(); it++) {
        std::cout << "  session id: " << it->first << std::endl;
        for (t_session::iterator itS = it->second.begin(); itS != it->second.end(); itS++) {
            std::cout << "      " << itS->first << ": " << itS->second << std::endl; 
        }
        std::cout << std::endl;
    }
    std::cout << "End ------------------" << RESET << std::endl;
}

t_session SessionManager::parseCookies(const std::string& header) {
    t_session cookies;
    std::string s = header;
    size_t pos = 0;
    while (pos < s.size()) {
        size_t semi = s.find(';', pos);
        std::string pair = (semi == std::string::npos) ? s.substr(pos) : s.substr(pos, semi - pos);
        size_t eq = pair.find('=');
        if (eq != std::string::npos) {
            std::string key = pair.substr(0, eq);
            std::string val = pair.substr(eq + 1);
            size_t start = key.find_first_not_of(' ');
            if (start != std::string::npos) key = key.substr(start);
            cookies[key] = val;
        }
        if (semi == std::string::npos) break;
        pos = semi + 1;
    }
    return cookies;
}

SessionManager::~SessionManager() {
    _sessions.clear();
}