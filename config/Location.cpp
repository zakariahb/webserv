#include "Location.hpp"

Location::Location()
    : autoindex(false),
      upload_enabled(false),
      redirect(std::make_pair(0, "")),
      root_set(false),
      autoindex_set(false),
      upload_set(false),
      upload_path_set(false),
      redirect_set(false)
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
std::pair<int, std::string> Location::getRedirect() const { return redirect; }
std::map<std::string, std::string> Location::getCgiExtensions() const { return cgi_extensions; }

void Location::setPath(const std::string &p) { path = p; }

void Location::addAllowedMethod(const std::string &method) { allowed_methods.push_back(method); }

void Location::setRoot(const std::string &r)
{
    if (root_set)
        throw std::runtime_error("Duplicate root directive in location");
    root_set = true;
    root = r;
}

void Location::setAutoindex(bool a)
{
    if (autoindex_set)
        throw std::runtime_error("Duplicate autoindex directive in location");
    autoindex_set = true;
    autoindex = a;
}

void Location::setIndex(const std::string &idx)
{
    for (size_t i = 0; i < index.size(); i++)
    {
        if (index[i] == idx)
            throw std::runtime_error("Duplicate index");
    }
    index.push_back(idx);
}

void Location::setUploadEnabled(bool u)
{
    if (upload_set)
        throw std::runtime_error("Duplicate upload directive in location");
    upload_set = true;
    upload_enabled = u;
}

void Location::setUploadPath(const std::string &p)
{
    if (upload_path_set)
        throw std::runtime_error("Duplicate upload_path directive in location");
    upload_path_set = true;
    upload_path = p;
}

void Location::setRedirect(int code, const std::string &url)
{
    if (redirect_set)
        throw std::runtime_error("Duplicate return directive in location");
    redirect_set = true;
    redirect.first = code;
    redirect.second = url;
}

void Location::addCgiExtension(const std::string &ext, const std::string &bin) { cgi_extensions[ext] = bin; }

void Location::print() const
{
    std::cout << "  --- Location ---" << std::endl;
    std::cout << "  Path: " << path << std::endl;
    std::cout << "  Root: " << root << std::endl;
    
    for(size_t i = 0; i < index.size(); i++)
        std::cout << "  Index: " << index[i] << std::endl;
    std::cout << "  Autoindex: " << (autoindex ? "on" : "off") << std::endl;

    if (!allowed_methods.empty())
    {
        std::cout << "  Allowed methods: ";
        for (size_t i = 0; i < allowed_methods.size(); i++)
            std::cout << allowed_methods[i] << " ";
        std::cout << std::endl;
    }

    if (redirect.first != 0)
        std::cout << "  Redirect: " << redirect.first
                  << " -> " << redirect.second << std::endl;

    std::cout << "  ---------------" << std::endl;
}
