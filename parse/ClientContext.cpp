#include "../webserv.hpp"

ClientContext::ClientContext(): config(NULL), location(NULL), resolvedPath(""), completed(false) {}

ClientContext::ClientContext(const ClientContext &o) {
    (void)o;
}

ClientContext& ClientContext::operator=(const ClientContext &o) {
    (void)o;
    return *this;
}

ClientContext::~ClientContext() {}

void ClientContext::resolve(const Request &req, const std::vector<ServerConfig>& configs) {
     // Step 1: Match config (first one for HTTP/1.0)
    config = &configs[0];
    
    // Step 2: Find matching location
    const std::vector<Location>& locations = config->getLocations();
    const Location* best = NULL;
    size_t longestMatch = 0;
    
    std::string path = req.getPath();
    for (size_t i = 0; i < locations.size(); ++i) {
        std::string locPath = locations[i].getPath();
        if (path.find(locPath) == 0 && locPath.size() > longestMatch) {
            best = &locations[i];
            longestMatch = locPath.size();
        }
    }
    
    location = best;
    
    // Step 3: Resolve file path
    if (location) {
        resolvedPath = location->getRoot() + path;
    }
    
    completed = true;
}

const ServerConfig* ClientContext::getConfig() const { return config; }
const Location* ClientContext::getLocation() const { return location; }
const std::string& ClientContext::getResolvedPath() const { return resolvedPath; }