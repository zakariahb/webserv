#ifndef CLIENT_CONTEXT_HPP
#define CLIENT_CONTEXT_HPP

#include "../webserv.hpp"

class ClientContext {
    private:
        const ServerConfig *config;
        const Location *location;
        std::string resolvedPath;
        bool isMethodAllowed;
        bool completed;
    public:
        ClientContext();
        ClientContext(const ClientContext &o);
        ClientContext& operator=(const ClientContext &o);
        ~ClientContext();
        void resolve(const Request &req, const std::vector<ServerConfig>& configs);
        const ServerConfig* getConfig() const;
        const Location* getLocation() const;
        const std::string& getResolvedPath() const;
        bool getIsMethodAllowed() const;

};

#endif