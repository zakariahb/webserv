#include "../webserv.hpp"

SessionManager::SessionManager() {
    std::srand(time(NULL));
}



SessionManager::~SessionManager() {
    _sessions.clear();
}