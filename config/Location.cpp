#include "../webserv.hpp"

Location::Location()
    : autoindex(false), upload_enabled(false), redirect(std::make_pair(0,"")),
      root_set(false), autoindex_set(false),
      upload_set(false), upload_path_set(false), redirect_set(false),
      client_max_body_size(1024), client_max_body_size_set(false)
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
bool Location::isRedirect() const { return redirect_set; }
void Location::inheritFromServer(const ServerConfig &server)
{
    if(!root_set) root = server.getRoot();
    if(index.empty()) index = server.getIndex();
    if(!autoindex_set) autoindex = server.getAutoindex();
    if(!client_max_body_size_set) client_max_body_size = server.getClientMaxBodySize();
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
    std::cout << CYAN << "  ┌─ Location: " << path << RESET << "\n";
    std::cout << "  │ " << GREEN << "Root:" << RESET << " " << YELLOW << root << RESET << "\n";
    
    std::cout << "  │ " << GREEN << "Allowed Methods:" << RESET;
    if (allowed_methods.empty()) std::cout << " (none)";
    else for (size_t i = 0; i < allowed_methods.size(); ++i) 
        std::cout << " " << CYAN << allowed_methods[i] << RESET;
    std::cout << "\n";
    
    std::cout << "  │ " << GREEN << "Index Files:" << RESET;
    if (index.empty()) std::cout << " (none)";
    else for (size_t i = 0; i < index.size(); ++i) 
        std::cout << " " << CYAN << index[i] << RESET;
    std::cout << "\n";
    
    std::cout << "  │ " << GREEN << "Autoindex:" << RESET << " " << (autoindex ? CYAN "on" : "off") << RESET << "\n";
    
    if (redirect.first != 0) {
        std::cout << "  │ " << GREEN << "Redirect:" << RESET << " " << YELLOW << redirect.first 
                  << RESET << " → " << CYAN << redirect.second << RESET << "\n";
    } else {
        std::cout << "  │ " << GREEN << "Redirect:" << RESET << " (none)\n";
    }
    
    std::cout << "  │ " << GREEN << "Upload:" << RESET << " " << (upload_enabled ? CYAN "enabled" : "disabled") << RESET;
    if (upload_enabled) {
        std::cout << " " << GREEN << "Path:" << RESET << " " << YELLOW << upload_path << RESET;
    }
    std::cout << "\n";
    
    std::cout << "  │ " << GREEN << "CGI Extensions:" << RESET;
    if (cgi_extensions.empty()) std::cout << " (none)";
    else {
        std::cout << "\n";
        for (std::map<std::string,std::string>::const_iterator it=cgi_extensions.begin(); it!=cgi_extensions.end(); ++it) {
            std::cout << "  │   • " << CYAN << it->first << RESET << " → " << YELLOW << it->second << RESET << "\n";
        }
        std::cout << "  │";
    }
    std::cout << "\n";
    std::cout << "  └─────────────────────────────────────────\n";
}


size_t Location::getClientMaxBodySize() const { return client_max_body_size; }

void Location::setClientMaxBodySize(size_t s) { client_max_body_size_set=true; client_max_body_size=s; }