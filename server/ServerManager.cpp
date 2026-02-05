#include "../webserv.hpp"

ServerManager::ServerManager(const std::vector<ServerConfig> &configs) : _serverConfigs(configs) {
    for (size_t i = 0; i < _serverConfigs.size(); ++i) {
        if (validatePaths(_serverConfigs[i])) setupServer(_serverConfigs[i]);
        else std::cerr << YELLOW << "[WARN] Skipping Block #" << i << " due to permission/path error." << RESET << std::endl;
    }
}

ServerManager::~ServerManager() {
    for (std::map<int, Client*>::iterator it = _activeClients.begin(); it != _activeClients.end(); ++it) {
        close(it->first); delete it->second;
    }
    for (size_t i = 0; i < _pollSet.size(); ++i) if (_pollSet[i].fd >= 0) close(_pollSet[i].fd);
}

void ServerManager::run() {
    if (_pollSet.empty()) { std::cerr << RED << "[FATAL] No listeners." << RESET << std::endl; return; }
    while (true) {
        if (poll(&_pollSet[0], _pollSet.size(), -1) < 0) break;
        for (size_t i = 0; i < _pollSet.size(); ++i) {
            if (_pollSet[i].revents & POLLIN) {
                if (_listeners.count(_pollSet[i].fd)) acceptConnection(_pollSet[i].fd);
                else handleRead(_pollSet[i].fd);
            }
            if (_pollSet[i].revents & POLLOUT) handleWrite(_pollSet[i].fd);
        }
    }
}

bool ServerManager::isDir(const std::string &path) {
    struct stat st;
    return (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode));
}

bool ServerManager::isReadable(const std::string &path) {
    return (access(path.c_str(), R_OK) == 0);
}

bool ServerManager::checkDirectory(const std::string &path, const std::string &description) {
    std::string testPath = path;
    
    if (!isDir(testPath)) {
        if (!testPath.empty() && testPath[0] == '/') {
            std::string relativePath = testPath;
            while (!relativePath.empty() && relativePath[0] == '/') {
                relativePath = relativePath.substr(1);
            }
            
            if (!relativePath.empty() && isDir(relativePath)) {
                testPath = relativePath;
            } else {
                std::cerr << RED << "[CONFIG] " << description << " is not a valid directory: " << path << RESET << std::endl;
                return false;
            }
        } else {
            std::cerr << RED << "[CONFIG] " << description << " is not a valid directory: " << path << RESET << std::endl;
            return false;
        }
    }
    
    if (!isReadable(testPath)) {
        std::cerr << RED << "[CONFIG] " << description << " not readable: " << path << RESET << std::endl;
        return false;
    }
    
    return true;
}

bool ServerManager::checkFile(const std::string &path, const std::string &description, int mode) {
    std::string testPath = path;
    
    if (access(testPath.c_str(), F_OK) != 0) {
        if (!testPath.empty() && testPath[0] == '/') {
            std::string relativePath = testPath;
            while (!relativePath.empty() && relativePath[0] == '/') {
                relativePath = relativePath.substr(1);
            }
            
            if (!relativePath.empty() && access(relativePath.c_str(), F_OK) == 0) {
                testPath = relativePath;
            } else {
                std::cerr << RED << "[CONFIG] " << description << " does not exist: " << path << RESET << std::endl;
                return false;
            }
        } else {
            std::cerr << RED << "[CONFIG] " << description << " does not exist: " << path << RESET << std::endl;
            return false;
        }
    }

    if (access(testPath.c_str(), mode) != 0) {
        std::string errStr = "not accessible";
        if (mode & X_OK) errStr = "not executable";
        else if (mode & R_OK) errStr = "not readable";
        
        std::cerr << RED << "[CONFIG] " << description << " " << errStr << ": " << path << RESET << std::endl;
        return false;
    }
    
    return true;
}

bool ServerManager::validatePaths(const ServerConfig &config) {
    if (!checkDirectory(config.getRoot(), "Root directory")) {
        return false;
    }

    std::vector<Location> locs = config.getLocations();
    for (size_t i = 0; i < locs.size(); ++i) {
        if (!locs[i].getRoot().empty()) {
            if (!checkDirectory(locs[i].getRoot(), "Location root")) {
                return false;
            }
        }
        if (locs[i].isUploadEnabled()) {
            if (!checkDirectory(locs[i].getUploadPath(), "Upload path")) {
                return false;
            }
        }
        std::map<std::string, std::string> cgi = locs[i].getCgiExtensions();
        std::map<std::string, std::string>::iterator it;
        for (it = cgi.begin(); it != cgi.end(); ++it) {
            if (!checkFile(it->second, "CGI binary", R_OK | X_OK)) {
                return false;
            }
        }
    }

    std::map<int, std::string> errorPages = config.getErrorPages();
    std::map<int, std::string>::iterator pageIt;
    for (pageIt = errorPages.begin(); pageIt != errorPages.end(); ++pageIt) {
        if (pageIt->second.empty()) {
            continue;
        }
        
        if (pageIt->second[0] == '<') {
            continue;
        }
        
        if (!checkFile(pageIt->second, "Error page file", R_OK)) {
            return false;
        }
    }
    return true;
}

void ServerManager::setupServer(ServerConfig &config) {
    std::vector<std::pair<std::string, int> > listens = config.getListens();
    for (size_t i = 0; i < listens.size(); ++i) {
        std::ostringstream oss;
        oss << listens[i].first << ":" << listens[i].second;
        std::string key = oss.str();
        
        if (_boundPorts.count(key)) { 
            _listeners[_boundPorts[key]].push_back(config); 
            continue; 
        }
        
        int fd = createSocket(); 
        if (fd < 0) {
            std::cerr << RED << "[ERROR] Could not create socket for " << key << ": " << strerror(errno) << RESET << std::endl;
            continue;
        }
        
        setNonBlocking(fd);
        
        if (!bindSocket(fd, listens[i].first, listens[i].second)) {
            std::cerr << RED << "[ERROR] Could not bind to " << key << ": " << strerror(errno) << RESET << std::endl;
            close(fd);
            continue;
        }
        
        if (!listenSocket(fd)) {
            std::cerr << RED << "[ERROR] Could not listen on " << key << ": " << strerror(errno) << RESET << std::endl;
            close(fd);
            continue;
        }
        
        addToPoll(fd, POLLIN);
        std::vector<ServerConfig> v; v.push_back(config);
        _listeners[fd] = v; _boundPorts[key] = fd;
        std::cout << GREEN << "[SUCCESS] Listening on " << key << RESET << std::endl;
    }
}

int ServerManager::createSocket() {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1; setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    return fd;
}

void ServerManager::setNonBlocking(int fd) { fcntl(fd, F_SETFL, O_NONBLOCK); }

bool ServerManager::bindSocket(int fd, const std::string &ip, int port) {
    struct addrinfo hints;
    struct addrinfo *result;
    
    hints.ai_flags = AI_PASSIVE;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = 0;
    hints.ai_addrlen = 0;
    hints.ai_addr = NULL;
    hints.ai_canonname = NULL;
    hints.ai_next = NULL;

    std::ostringstream portStr;
    portStr << port;
    
    int gai_ret = getaddrinfo(ip.c_str(), portStr.str().c_str(), &hints, &result);
    if (gai_ret != 0) {
        std::cerr << RED << "[ERROR] getaddrinfo error: " << gai_strerror(gai_ret) << RESET << std::endl;
        return false;
    }

    int ret = bind(fd, result->ai_addr, result->ai_addrlen);
    freeaddrinfo(result);
    return ret == 0;
}

bool ServerManager::listenSocket(int fd) { return listen(fd, SOMAXCONN) == 0; }

void ServerManager::acceptConnection(int l_fd) {
    struct sockaddr_in a; socklen_t len = sizeof(a);
    int c_fd = accept(l_fd, (struct sockaddr *)&a, &len);
    if (c_fd < 0) return;
    setNonBlocking(c_fd);
    _activeClients[c_fd] = new Client(c_fd, _listeners[l_fd]);
    addToPoll(c_fd, POLLIN);
    std::cout << BLUE << "[INFO] New Client: " << c_fd << RESET << std::endl;
}

void ServerManager::handleRead(int fd) {
    Client *c = _activeClients[fd];
    if (c->recvData() <= 0) { closeConnection(fd); return; }
}

void ServerManager::handleWrite(int fd) {
    Client *c = _activeClients[fd];
    if (c->sendData() < 0) { closeConnection(fd); return; }
    if (c->getWriteBuffer().empty()) {
        for (size_t i = 0; i < _pollSet.size(); ++i)
            if (_pollSet[i].fd == fd) _pollSet[i].events &= ~POLLOUT;
    }
}

void ServerManager::closeConnection(int fd) {
    if (_activeClients.count(fd)) {
        std::cout << BLUE << "[INFO] Client " << fd << " disconnected." << RESET << std::endl;
        delete _activeClients[fd];
        _activeClients.erase(fd);
    }
    close(fd); removeFromPoll(fd);
}

void ServerManager::addToPoll(int fd, short ev) {
    struct pollfd p; p.fd = fd; p.events = ev; p.revents = 0; _pollSet.push_back(p);
}

void ServerManager::removeFromPoll(int fd) {
    for (std::vector<struct pollfd>::iterator it = _pollSet.begin(); it != _pollSet.end(); ++it)
        if (it->fd == fd) { _pollSet.erase(it); break; }
}
