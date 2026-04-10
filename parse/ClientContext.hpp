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
        bool hasContentLength;
        std::map<std::string , std::string> info;
        size_t contentLength;
    public:
        ClientContext(const std::vector<ServerConfig>& configs);
        ClientContext(const ClientContext &o);
        ClientContext& operator=(const ClientContext &o);
        ~ClientContext();
        void resolve(Request &req);
        const ServerConfig* getConfig() const;
        const Location* getLocation() const;
        const std::string& getResolvedPath() const;
        bool getIsMethodAllowed() const;
        size_t getContentLength() const;
        bool getHasContentLength() const;
        void setInfo(std::pair<std::string, std::string> pair);
        std::map<std::string , std::string>  getInfo();


};

#endif