#include "../webserv.hpp"

ServerManager::ServerManager(const std::vector<ServerConfig> &configs) : _serverConfigs(configs) {
    for (size_t i = 0; i < _serverConfigs.size(); ++i) {
        if (validatePaths(_serverConfigs[i])) {
            setupServer(_serverConfigs[i]);
        } else {
            std::cerr << YELLOW << "[WARN] Skipping Block #" << i << " due to invalid config." << RESET << std::endl;
        }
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

bool ServerManager::validatePaths(const ServerConfig &config) {
    std::vector<std::string> p;
    p.push_back(config.getRoot());
    std::vector<Location> locs = config.getLocations();
    for (size_t i = 0; i < locs.size(); ++i) {
        if (!locs[i].getRoot().empty()) p.push_back(locs[i].getRoot());
        if (locs[i].isUploadEnabled()) p.push_back(locs[i].getUploadPath());
        std::map<std::string, std::string> cgi = locs[i].getCgiExtensions();
        for (std::map<std::string, std::string>::iterator it = cgi.begin(); it != cgi.end(); ++it) p.push_back(it->second);
    }
    std::map<int, std::string> errs = config.getErrorPages();
    for (std::map<int, std::string>::iterator it = errs.begin(); it != errs.end(); ++it) p.push_back(it->second);

    for (size_t i = 0; i < p.size(); ++i) {
        if (p[i].empty()) continue;
        bool found = (access(p[i].c_str(), F_OK) == 0);
        if (!found && p[i][0] == '/') {
            std::string rel = p[i];
            while (!rel.empty() && rel[0] == '/') rel = rel.substr(1);
            if (!rel.empty() && access(rel.c_str(), F_OK) == 0) found = true;
        }
        if (!found) {
            std::cerr << RED << "[CONFIG] Missing: " << p[i] << RESET << std::endl;
            return false;
        }
    }
    return true;
}

std::string ServerManager::resolveUri(Client *client, const std::string &uri) {
    const ServerConfig &cfg = client->getConfig();
    const std::vector<Location> &locs = cfg.getLocations();
    const Location *best = NULL;
    struct stat st;

    for (size_t i = 0; i < locs.size(); ++i) {
        if (uri.find(locs[i].getPath()) == 0) {
            if (!best || locs[i].getPath().length() > best->getPath().length())
                best = &locs[i];
        }
    }

    std::string root;
    if (best) root = best->getRoot();
    else root = cfg.getRoot();

    bool found = (access(root.c_str(), F_OK) == 0);
    if (!found && !root.empty() && root[0] == '/') {
        std::string rel = root;
        while (!rel.empty() && rel[0] == '/') rel = rel.substr(1);
        if (!rel.empty() && access(rel.c_str(), F_OK) == 0) root = rel;
    }
    
    size_t pref = 0;
    if (best && best->getPath() != "/") pref = best->getPath().length();
    std::string path = root + uri.substr(pref);

    if (stat(path.c_str(), &st) == 0) {
        if (S_ISDIR(st.st_mode)) {
            std::vector<std::string> idx;
            if (best) idx = best->getIndex();
            else idx = cfg.getIndex();
            if (path[path.length() - 1] != '/') path += "/";
            for (size_t i = 0; i < idx.size(); ++i) {
                std::string tryPath = path + idx[i];
                if (access(tryPath.c_str(), F_OK) == 0) return tryPath;
            }
        }
    }
    return path;
}

void ServerManager::setupServer(ServerConfig &config) {
    std::vector<std::pair<std::string, int> > listens = config.getListens();
    for (size_t i = 0; i < listens.size(); ++i) {
        char key[64]; snprintf(key, 64, "%s:%d", listens[i].first.c_str(), listens[i].second);
        if (_boundPorts.count(key)) { _listeners[_boundPorts[key]].push_back(config); continue; }
        int fd = createSocket(); if (fd < 0) continue;
        setNonBlocking(fd);
        if (!bindSocket(fd, listens[i].first, listens[i].second) || !listenSocket(fd)) { close(fd); continue; }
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
    struct sockaddr_in addr; std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET; addr.sin_port = htons(port); addr.sin_addr.s_addr = inet_addr(ip.c_str());
    return bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == 0;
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
    
    // Minimalist Debug
    std::vector<char> &buf = c->getReadBuffer();
    std::string req(buf.begin(), buf.end());
    size_t pos = req.find(" ");
    if (pos != std::string::npos) {
        size_t end = req.find(" ", pos + 1);
        if (end != std::string::npos) {
            std::string uri = req.substr(pos + 1, end - pos - 1);
            std::cout << CYAN << "[DEBUG] " << uri << " -> " << resolveUri(c, uri) << RESET << std::endl;
        }
    }

    if (c->isResponseReady()) {
        for (size_t i = 0; i < _pollSet.size(); ++i)
            if (_pollSet[i].fd == fd) _pollSet[i].events |= POLLOUT;
    }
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