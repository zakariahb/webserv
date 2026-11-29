#include "../webserv.hpp"

ClientContext::ClientContext(ServerConfig &configs): config(&configs), location(NULL), resolvedPath(""), isMethodAllowed(false), completed(false), hasContentLength(false), contentLength(0) {
    session_manager = &getConfig()->getSessionManager();
}

ClientContext::ClientContext(const ClientContext &o) {
    (void)o;
}

ClientContext& ClientContext::operator=(const ClientContext &o) {
    (void)o;
    return *this;
}

ClientContext::~ClientContext() {}

std::map<std::string , std::string>  ClientContext::getInfo()
{
    return this->info;
}

void ClientContext::setInfo(std::pair<std::string, std::string> pair)
{
    info.insert(pair);
}

std::string normalizePath(const std::string& path, bool& escaped) {
    std::vector<std::string> segments;
    escaped = false;
    std::istringstream ss(path);
    std::string segment;

    while (std::getline(ss, segment, '/')) {
        if (segment == "..") {
            if (!segments.empty())
                segments.pop_back();
            else
                escaped = true; // tried to go above root
        } else if (!segment.empty() && segment != ".") {
            segments.push_back(segment);
        }
    }

    std::string result = "/";
    for (size_t i = 0; i < segments.size(); ++i) {
        if (i > 0) result += "/";
        result += segments[i];
    }
    return result;
}

void ClientContext::resolve(Request &req) {
    // Step 2: Find matching location
    // std::cout << "resolving location ..." << std::endl;
    const std::vector<Location>& locations = config->getLocs();
    std::string path = req.getPath();
    const Location* best = NULL;
    size_t longest = 0;
    for (size_t i = 0; i < locations.size(); ++i) {
        std::string locPath = locations[i].getPath();
        
        if (path.find(locPath) == 0) {
            if (locPath.size() < path.size() && path[locPath.size()] != '/' && locPath != "/")
                continue ;
            if (locPath.size() > longest) {
                best = &locations[i];
                longest = locPath.size();
            }
        }
    }
    location = best;
    if (!location)
        return ;
    // Step 3: Resolve file path
    if (location) {
        
        bool escaped = false;
        std::string normalized = normalizePath(req.getPath(), escaped);
        // std::cout << YELLOW "normalized path: " << normalized << std::endl;
        if (escaped) {
            resolvedPath = "";
            return ;
        }

        std::string relative = path.substr(location->getPath().size());
        if (relative.empty() || relative[0] != '/')
            relative = "/" + relative;
        resolvedPath = location->getRoot() + relative;
        // std::cout << "resolved path: " << resolvedPath << std::endl;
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

        // std::cout << "method is " << methods[req.getMethod()] << "location " << getLocation()->getPath() << std::endl;
        if (!isMethodAllowed)
            return ;
    }

    if (req.getMethod() == Method::POST_) {
        std::string contentLengthHeader = req.getHeader("content-length");
        if (!contentLengthHeader.empty()) {
            hasContentLength = true;
            contentLength = static_cast<size_t>(std::strtoull(contentLengthHeader.c_str(), NULL, 10));
            // std::cout << GREEN << "content-length : h " << contentLengthHeader << " intvlaue " << contentLength <<  std::endl;
            req.setContentLength(contentLength);
        }
    }


    completed = true;
}

ServerConfig* ClientContext::getConfig() const { return config; }
const Location* ClientContext::getLocation() const { return location; }
const std::string& ClientContext::getResolvedPath() const { return resolvedPath; }

bool ClientContext::getIsMethodAllowed() const { return isMethodAllowed; }
bool ClientContext::getHasContentLength() const { return hasContentLength; }
size_t ClientContext::getContentLength() const { return contentLength; }

SessionManager* ClientContext::getSessionManager() { return session_manager; }