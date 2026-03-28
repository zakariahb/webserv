#include "../webserv.hpp"

ClientContext::ClientContext(): config(NULL), location(NULL), resolvedPath(""), isMethodAllowed(false), completed(false), hasContentLength(false), contentLength(0) {}

ClientContext::ClientContext(const ClientContext &o) {
    (void)o;
}

ClientContext& ClientContext::operator=(const ClientContext &o) {
    (void)o;
    return *this;
}

ClientContext::~ClientContext() {}

void ClientContext::resolve(Request &req, const std::vector<ServerConfig>& configs) {
     // Step 1: Match config (first one for HTTP/1.0)
    config = &configs[0];
    
    // Step 2: Find matching location
    const std::vector<Location>& locations = config->getLocs();
    std::string path = req.getPath();
    const Location* best = NULL;
    size_t longest = 0;
    for (size_t i = 0; i < locations.size(); ++i) {
        std::string locPath = locations[i].getPath();
        
        if (path.find(locPath) == 0 && locPath.size() > longest) {
            best = &locations[i];
            longest = locPath.size();
        }
    }
    location = best;
    if (!location)
        return ;
    // Step 3: Resolve file path
    if (location) {
        location->print();
        resolvedPath = location->getRoot() + path;

        std::string methods[4];
        methods[0] = "NONE";
        methods[1] = "GET";
        methods[2] = "POST";
        methods[3] = "DELETE";
        const std::vector<std::string>& allowedMethods = location->getAllowedMethods();
        for (size_t i = 0; i < allowedMethods.size(); i++) {
            if (methods[req.getMethod()] == allowedMethods[i]) {
                isMethodAllowed = true;
                break ;
            }
        }
        if (!isMethodAllowed)
            return ;
        // config->getClientMaxBodySize();

    }

    if (req.getMethod() == Method::POST_) {
        if (req.getHeaders().find("Content-Length") != req.getHeaders().end()) {
            hasContentLength = true;
            contentLength = static_cast<size_t>(std::strtoull(req.getHeaders().at("Content-Length").c_str(), NULL, 10));
        }
    }

    completed = true;
}

const ServerConfig* ClientContext::getConfig() const { return config; }
const Location* ClientContext::getLocation() const { return location; }
const std::string& ClientContext::getResolvedPath() const { return resolvedPath; }

bool ClientContext::getIsMethodAllowed() const { return isMethodAllowed; }
bool ClientContext::getHasContentLength() const { return hasContentLength; }
size_t ClientContext::getContentLength() const { return contentLength; }