#ifndef LOCATION_HPP
#define LOCATION_HPP

#include <string>
#include <vector>
#include <map>
#include <utility>
#include <iostream>

class Location
{
    private:
        std::string path;
        std::vector<std::string> allowed_methods;
        std::string root;
        bool autoindex;
        std::string index;
        bool upload_enabled;
        std::string upload_path;
        std::pair<int, std::string> redirect;
        std::map<std::string, std::string> cgi_extensions;
    
    public:
        Location();
        ~Location();
    
        std::string getPath() const;
        std::vector<std::string> getAllowedMethods() const;
        std::string getRoot() const;
        bool isAutoindex() const;
        std::string getIndex() const;
        bool isUploadEnabled() const;
        std::string getUploadPath() const;
        std::pair<int, std::string> getRedirect() const;
        std::map<std::string, std::string> getCgiExtensions() const;
    
        void setPath(const std::string &p);
        void addAllowedMethod(const std::string &method);
        void setRoot(const std::string &r);
        void setAutoindex(bool a);
        void setIndex(const std::string &i);
        void setUploadEnabled(bool u);
        void setUploadPath(const std::string &p);
        void setRedirect(int code, const std::string &url);
        void addCgiExtension(const std::string &ext, const std::string &bin);
        void print() const;
};

#endif
