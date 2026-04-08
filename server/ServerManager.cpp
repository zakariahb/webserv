#include "../webserv.hpp"

static std::string joinPath(const std::string &base,
                            const std::string &path) {
    if (path.empty())
        return "";
    if (path[0] == '/')
        return path;
    if (base.empty())
        return path;
    if (base[base.size() - 1] == '/')
        return base + path;
    return base + "/" + path;
}

ServerManager::ServerManager(const std::vector<ServerConfig> &configs)
    : _serverConfigs(configs) {
    for (size_t i = 0; i < _serverConfigs.size(); ++i) {
        if (validatePaths(_serverConfigs[i]))
            setupServer(_serverConfigs[i]);
        else
            std::cerr << YELLOW << "[WARN] Skipping Block #"
                      << i << " due to permission/path error."
                      << RESET << std::endl;
    }
}

ServerManager::~ServerManager() {
    for (std::map<int, Client*>::iterator it = _activeClients.begin();
         it != _activeClients.end(); ++it) {
        close(it->first);
        delete it->second;
    }
    for (size_t i = 0; i < _pollSet.size(); ++i)
        if (_pollSet[i].fd >= 0)
            close(_pollSet[i].fd);
}

void ServerManager::run() {
    if (_pollSet.empty()) {
        std::cerr << RED << "[FATAL] No listeners." << RESET << std::endl;
        return;
    }

    while (true) {
        if (poll(&_pollSet[0], _pollSet.size(), -1) < 0)
            break;

        for (size_t i = 0; i < _pollSet.size(); ++i) {
            if (_pollSet[i].revents & POLLIN) {
                // std::cout << MAGENTA << "POLLIN" << RESET << std::endl;
                if (_listeners.count(_pollSet[i].fd))
                    acceptConnection(_pollSet[i].fd);
                else
                    handleRead(_pollSet[i].fd);
            }
            if (_pollSet[i].revents & POLLOUT) {
                // std::cout << MAGENTA << "POLLOUT" << RESET << std::endl;
                handleWrite(_pollSet[i].fd);
            }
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

bool ServerManager::checkDirectory(const std::string &path,
                                   const std::string &desc) {
    if (!isDir(path)) {
        std::cerr << RED << "[CONFIG] " << desc
                  << " is not a directory: " << path << RESET << std::endl;
        return false;
    }
    if (!isReadable(path)) {
        std::cerr << RED << "[CONFIG] " << desc
                  << " not readable: " << path << RESET << std::endl;
        return false;
    }
    return true;
}

bool ServerManager::checkFile(const std::string &path,
                              const std::string &desc,
                              int mode) {
    if (access(path.c_str(), F_OK) != 0) {
        std::cerr << RED << "[CONFIG] " << desc
                  << " does not exist: " << path << RESET << std::endl;
        return false;
    }
    if (access(path.c_str(), mode) != 0) {
        std::cerr << RED << "[CONFIG] " << desc
                  << " invalid permissions: " << path << RESET << std::endl;
        return false;
    }
    return true;
}

bool ServerManager::validatePaths(const ServerConfig &config) {

    std::string serverRoot = config.getRoot();
    if (serverRoot[0] != '/')
        serverRoot = joinPath(".", serverRoot);

    if (!checkDirectory(serverRoot, "Root directory"))
        return false;

    std::vector<Location> locs = config.getLocations();
    for (size_t i = 0; i < locs.size(); ++i) {

        std::string locationRoot = locs[i].getRoot();
        if (locationRoot[0] != '/')
            locationRoot = joinPath(".", locationRoot);

        if (!checkDirectory(locationRoot, "Location root"))
            return false;

        if (locs[i].isUploadEnabled()) {
            std::string uploadPath = locs[i].getUploadPath();
            if (uploadPath[0] != '/')
                uploadPath = joinPath(".", uploadPath);

            if (!checkDirectory(uploadPath, "Upload path"))
                return false;
        }

        std::map<std::string, std::string> cgi =
            locs[i].getCgiExtensions();
        for (std::map<std::string, std::string>::iterator it = cgi.begin();
             it != cgi.end(); ++it) {

            std::string cgiPath = it->second;
            if (cgiPath[0] != '/')
                cgiPath = joinPath(locationRoot, cgiPath);

            if (!checkFile(cgiPath, "CGI binary", R_OK | X_OK))
                return false;
        }
    }

    std::map<int, std::pair<bool, std::string> > errorPages = config.getErrorPages();
    for (std::map<int, std::pair<bool, std::string> >::iterator it = errorPages.begin();
         it != errorPages.end(); ++it) {

        if (it->second.second.empty() || it->second.second[0] == '<')
            continue;
        // continue from here
        std::string errPath = it->second.second;
        if (errPath[0] != '/')
            errPath = joinPath(serverRoot, errPath);

        if (!checkFile(errPath, "Error page", R_OK))
            return false;
    }

    return true;
}

void ServerManager::setupServer(ServerConfig &config) {
    std::vector<std::pair<std::string, int> > listens =
        config.getListens();

    for (size_t i = 0; i < listens.size(); ++i) {
        std::ostringstream oss;
        oss << listens[i].first << ":" << listens[i].second;
        std::string key = oss.str();

        if (_boundPorts.count(key)) {
            _listeners[_boundPorts[key]].push_back(config);
            continue;
        }

        int fd = createSocket();
        if (fd < 0)
            continue;

        setNonBlocking(fd);

        if (!bindSocket(fd, listens[i].first, listens[i].second) ||
            !listenSocket(fd)) {
            close(fd);
            continue;
        }

        addToPoll(fd, POLLIN);
        _listeners[fd].push_back(config);
        _boundPorts[key] = fd;

        std::cout << GREEN << "[SUCCESS] Listening on "
                  << key << RESET << std::endl;
    }
}

int ServerManager::createSocket() {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    return fd;
}

void ServerManager::setNonBlocking(int fd) {
    fcntl(fd, F_SETFL, O_NONBLOCK);
}

bool ServerManager::bindSocket(int fd,
                               const std::string &ip,
                               int port) {
    struct addrinfo hints;
    struct addrinfo *result;

    hints.ai_flags = AI_PASSIVE;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = 0;
    hints.ai_addrlen = 0;
    hints.ai_addr = 0;
    hints.ai_canonname = 0;
    hints.ai_next = 0;

    std::ostringstream portStr;
    portStr << port;

    int ret = getaddrinfo(ip.c_str(), portStr.str().c_str(),
                          &hints, &result);
    if (ret != 0) {
        std::cerr << RED << "[ERROR] getaddrinfo: "
                  << gai_strerror(ret) << RESET << std::endl;
        return false;
    }

    ret = bind(fd, result->ai_addr, result->ai_addrlen);
    freeaddrinfo(result);
    return ret == 0;
}

bool ServerManager::listenSocket(int fd) {
    return listen(fd, SOMAXCONN) == 0;
}

void ServerManager::acceptConnection(int l_fd) {
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);

    int c_fd = accept(l_fd, (struct sockaddr *)&addr, &len);
    if (c_fd < 0)
        return;

    setNonBlocking(c_fd);
    _activeClients[c_fd] = new Client(c_fd, _listeners[l_fd]);
    addToPoll(c_fd, POLLIN);

    std::cout << BLUE << "[INFO] New Client: "
              << c_fd << RESET << std::endl;
}

void ServerManager::handleRead(int fd) {
    Client *c = _activeClients[fd];
    // std::cout << BLUE << "FD RD: " << fd << RESET << std::endl;
    int result = c->recvData();
    
    if (result == 0) {  // Request complete, switch to writing
        for (size_t i = 0; i < _pollSet.size(); ++i) {
            if (_pollSet[i].fd == fd) {
                _pollSet[i].events = POLLOUT;
                break;
            }
        }
    }
    else if (result < 0 && errno != EAGAIN && errno != EWOULDBLOCK) {
        closeConnection(fd);
    }
}

void ServerManager::handleWrite(int fd) {
    Client *c = _activeClients[fd];
    // std::cout << GREEN << "FD WR: " << fd << RESET << std::endl;
    
    if (c->sendData() < 0) {
        closeConnection(fd);
        return;
    }
    
    if (c->getWriteBuffer().empty() && !c->getRes().hasFilePending()) {
        closeConnection(fd);  // HTTP/1.0: close after sending
    }
}

void ServerManager::closeConnection(int fd) {
    if (_activeClients.count(fd)) {
        delete _activeClients[fd];
        _activeClients.erase(fd);
    }
    close(fd);
    removeFromPoll(fd);
}

void ServerManager::addToPoll(int fd, short ev) {
    struct pollfd p;
    p.fd = fd;
    p.events = ev;
    p.revents = 0;
    _pollSet.push_back(p);
}

void ServerManager::removeFromPoll(int fd) {
    for (std::vector<struct pollfd>::iterator it = _pollSet.begin();
         it != _pollSet.end(); ++it) {
        if (it->fd == fd) {
            _pollSet.erase(it);
            break;
        }
    }
}