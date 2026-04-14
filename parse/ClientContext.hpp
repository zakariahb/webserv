#ifndef CLIENT_CONTEXT_HPP
#define CLIENT_CONTEXT_HPP

#include "../webserv.hpp"

class ClientContext {
    private:
        ServerConfig *config;
        const Location *location;
        std::string resolvedPath;
        bool isMethodAllowed;
        bool completed;
        bool hasContentLength;
        std::map<std::string , std::string> info;
        size_t contentLength;
        SessionManager *session_manager;
    public:
        ClientContext(ServerConfig& configs);
        ClientContext(const ClientContext &o);
        ClientContext& operator=(const ClientContext &o);
        ~ClientContext();
        void resolve(Request &req);
        ServerConfig* getConfig() const;
        const Location* getLocation() const;
        const std::string& getResolvedPath() const;
        bool getIsMethodAllowed() const;
        size_t getContentLength() const;
        bool getHasContentLength() const;
        void setInfo(std::pair<std::string, std::string> pair);
        std::map<std::string , std::string>  getInfo();
        
        SessionManager* getSessionManager();


};

#endif