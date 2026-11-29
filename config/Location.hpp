#ifndef LOCATION_HPP
#define LOCATION_HPP

#include "../webserv.hpp"

class Location
{
private:
    std::string path;
    std::string root;
    std::vector<std::string> index;
    bool autoindex;
    std::vector<std::string> allowed_methods;
    bool upload_enabled;
    std::string upload_path;
    std::pair<int, std::string> redirect;
    std::map<std::string, std::string> cgi_extensions;
    bool root_set;
    bool autoindex_set;
    bool upload_set;
    bool upload_path_set;
    bool redirect_set;
    size_t client_max_body_size;
    bool client_max_body_size_set;

public:
    Location();
    ~Location();
    std::string getPath() const;
    std::string getRoot() const;
    std::vector<std::string> getIndex() const;
    bool isAutoindex() const;
    bool isUploadEnabled() const;
    std::string getUploadPath() const;
    std::pair<int, std::string> getRedirect() const;
    std::map<std::string, std::string> getCgiExtensions() const;
    std::vector<std::string> getAllowedMethods() const;
    void setPath(const std::string &p);
    void setRoot(const std::string &r);
    void setIndex(const std::string &idx);
    void setAutoindex(bool a);
    void addAllowedMethod(const std::string &method);
    void setUploadEnabled(bool u);
    void setUploadPath(const std::string &p);
    void setRedirect(int code, const std::string &url);
    bool isRedirect() const;
    void addCgiExtension(const std::string &ext, const std::string &bin);
    bool hasCgiExtension(const std::string &ext) const;
    void inheritFromServer(const ServerConfig &server);
    size_t getClientMaxBodySize() const;
    void setClientMaxBodySize(size_t s);
    void print() const;
};

#endif
