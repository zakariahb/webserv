#include "Location.hpp"
#include "Server.hpp"

Location::Location()
    : autoindex(false), upload_enabled(false), redirect(std::make_pair(0,"")),
      root_set(false), autoindex_set(false),
      upload_set(false), upload_path_set(false), redirect_set(false)
{
}

Location::~Location() {}

std::string Location::getPath() const { return path; }
std::vector<std::string> Location::getAllowedMethods() const { return allowed_methods; }
std::string Location::getRoot() const { return root; }
bool Location::isAutoindex() const { return autoindex; }
std::vector<std::string> Location::getIndex() const { return index; }
bool Location::isUploadEnabled() const { return upload_enabled; }
std::string Location::getUploadPath() const { return upload_path; }
std::pair<int,std::string> Location::getRedirect() const { return redirect; }
std::map<std::string,std::string> Location::getCgiExtensions() const { return cgi_extensions; }

void Location::setPath(const std::string &p) { path = p; }
void Location::addAllowedMethod(const std::string &method) { allowed_methods.push_back(method); }

void Location::setRoot(const std::string &r) { if(root_set) throw std::runtime_error("Duplicate root"); root_set=true; root=r; }
void Location::setAutoindex(bool a) { if(autoindex_set) throw std::runtime_error("Duplicate autoindex"); autoindex_set=true; autoindex=a; }

void Location::setIndex(const std::string &idx)
{
    for(size_t i=0;i<index.size();i++)
        if(index[i]==idx) throw std::runtime_error("Duplicate index");
    index.push_back(idx);
}

void Location::setUploadEnabled(bool u) { if(upload_set) throw std::runtime_error("Duplicate upload"); upload_set=true; upload_enabled=u; }
void Location::setUploadPath(const std::string &p) { if(upload_path_set) throw std::runtime_error("Duplicate upload_path"); upload_path_set=true; upload_path=p; }
void Location::setRedirect(int code, const std::string &url) { redirect_set=true; redirect.first=code; redirect.second=url; }
void Location::addCgiExtension(const std::string &ext, const std::string &bin) { cgi_extensions[ext]=bin; }
bool Location::hasCgiExtension(const std::string &ext) const { return cgi_extensions.find(ext)!=cgi_extensions.end(); }

void Location::inheritFromServer(const ServerConfig &server)
{
    if(!root_set) root = server.getRoot();
    if(index.empty()) index = server.getIndex();
    if(!autoindex_set) autoindex = server.getAutoindex();
    if(allowed_methods.empty())
    {
        allowed_methods.clear();
        allowed_methods.push_back("GET");
        allowed_methods.push_back("POST");
        allowed_methods.push_back("DELETE");
    }
}

void Location::print() const
{
    std::cout << "  --- Location ---\n";
    std::cout << "  Path: " << path << "\n";
    std::cout << "  Root: " << root << "\n";

    for(size_t i=0;i<index.size();i++)
        std::cout << "  Index: " << index[i] << "\n";

    std::cout << "  Autoindex: " << (autoindex ? "on" : "off") << "\n";

    if(!allowed_methods.empty())
    {
        std::cout << "  Allowed methods: ";
        for(size_t i=0;i<allowed_methods.size();i++)
            std::cout << allowed_methods[i] << " ";
        std::cout << "\n";
    }

    if(redirect.first!=0)
        std::cout << "  Redirect: " << redirect.first << " -> " << redirect.second << "\n";

    if(!cgi_extensions.empty())
    {
        std::cout << "  CGI:\n";
        for(std::map<std::string,std::string>::const_iterator it=cgi_extensions.begin(); it!=cgi_extensions.end(); ++it)
            std::cout << "    " << it->first << " -> " << it->second << "\n";
    }

    if(upload_enabled)
        std::cout << "  Upload: enabled, path = " << upload_path << "\n";

    std::cout << "  ---------------\n";
}
