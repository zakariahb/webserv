#include "../webserv.hpp"

ServerManager::ServerManager(const std::vector<ServerConfig> &configs) : _serverConfigs(configs)
{
    for (size_t i = 0; i < _serverConfigs.size(); ++i)
    {
        std::cout << BLUE << "[INFO] Initializing Server Block #" << i << "..." << RESET << std::endl;
        if (validateConfig(_serverConfigs[i]))
            setupServer(_serverConfigs[i]);
        else
            std::cerr << YELLOW << "[WARN] Skipping invalid server configuration (Block #" << i << ")" << RESET << std::endl;
    }
}

ServerManager::~ServerManager()
{
    for (std::map<int, Client*>::iterator it = _activeClients.begin(); it != _activeClients.end(); ++it)
    {
        close(it->first);
        delete it->second;
    }
    _activeClients.clear();
    for (size_t i = 0; i < _pollSet.size(); ++i)
    {
        if (_pollSet[i].fd >= 0)
            close(_pollSet[i].fd);
    }
}

void ServerManager::run()
{
    if (_pollSet.empty())
    {
        std::cerr << RED << BOLD << "[CRITICAL] No active listeners established. Exiting..." << RESET << std::endl;
        return;
    }
    std::cout << GREEN << BOLD << "[SUCCESS] Server logic operational. Entering event loop..." << RESET << std::endl;
    while (true)
    {
        int activity = poll(_pollSet.data(), _pollSet.size(), -1);
        if (activity < 0)
        {
            std::cerr << RED << "[CRITICAL] Poll error: " << strerror(errno) << RESET << std::endl;
            break;
        }

        size_t current_size = _pollSet.size();
        for (size_t i = 0; i < current_size; ++i)
        {
            int fd = _pollSet[i].fd;
            short revents = _pollSet[i].revents;

            if (revents <= 0) continue;

            try
            {
                if (revents & POLLIN)
                {
                    if (_listeners.count(fd))
                        acceptConnection(fd);
                    else
                        handleRead(fd);
                }
                if (revents & POLLOUT)
                {
                    handleWrite(fd);
                }
            }
            catch (const std::exception &e)
            {
                std::cerr << RED << "[ERROR] Exception on fd " << fd << ": " << e.what() << RESET << std::endl;
                closeConnection(fd);
            }
        }
    }
}

void ServerManager::setupServer(ServerConfig &config)
{
    std::vector<std::pair<std::string, int> > listens = config.getListens();
    for (size_t i = 0; i < listens.size(); ++i)
    {
        std::string ip = listens[i].first;
        int port = listens[i].second;

        char key_buf[128];
        snprintf(key_buf, sizeof(key_buf), "%s:%d", ip.c_str(), port);
        std::string key(key_buf);

        if (_boundPorts.count(key))
        {
             int existing_fd = _boundPorts[key];
             _listeners[existing_fd].push_back(config);
             std::cout << BLUE << "[INFO] Adding config to existing listener on " << key << RESET << std::endl;
             continue;
        }

        int fd = createSocket();
        if (fd < 0) continue;

        setNonBlocking(fd);
        if (!bindSocket(fd, ip, port) || !listenSocket(fd))
        {
            close(fd);
            continue;
        }

        addToPoll(fd, POLLIN);
        std::vector<ServerConfig> port_configs;
        port_configs.push_back(config);
        _listeners.insert(std::make_pair(fd, port_configs));
        _boundPorts[key] = fd;
        std::cout << GREEN << "[SUCCESS] Listening on " << key << " (fd: " << fd << ")" << RESET << std::endl;
    }
}

int ServerManager::createSocket()
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
    {
        std::cerr << RED << "[ERROR] socket() failed: " << strerror(errno) << RESET << std::endl;
        return -1;
    }
    int opt = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        std::cerr << RED << "[ERROR] setsockopt() failed: " << strerror(errno) << RESET << std::endl;
        close(fd);
        return -1;
    }
    return fd;
}

bool ServerManager::bindSocket(int fd, const std::string &ip, int port)
{
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(ip.c_str());
    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0)
    {
        std::cerr << RED << "[ERROR] bind() to " << ip << ":" << port << " failed: " << strerror(errno) << RESET << std::endl;
        return false;
    }
    return true;
}

bool ServerManager::listenSocket(int fd)
{
    if (listen(fd, SOMAXCONN) < 0)
    {
        std::cerr << RED << "[ERROR] listen() failed: " << strerror(errno) << RESET << std::endl;
        return false;
    }
    return true;
}

void ServerManager::acceptConnection(int listener_fd)
{
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);
    int client_fd = accept(listener_fd, (struct sockaddr *)&client_addr, &addr_len);
    if (client_fd < 0)
    {
        std::cerr << RED << "[ERROR] accept() failed: " << strerror(errno) << RESET << std::endl;
        return;
    }
    setNonBlocking(client_fd);
    _activeClients[client_fd] = new Client(client_fd, _listeners[listener_fd]);
    addToPoll(client_fd, POLLIN);
    std::cout << BLUE << "[INFO] New connection: " << inet_ntoa(client_addr.sin_addr) << " (fd: " << client_fd << ")" << RESET << std::endl;
}

void ServerManager::handleRead(int client_fd)
{
    if (_activeClients.find(client_fd) == _activeClients.end()) return;
    Client *client = _activeClients[client_fd];
    int bytesRead = client->recvData();
    if (bytesRead > 0)
    {
        std::cout << CYAN << "[DEBUG] Received " << bytesRead << " bytes from client " << client_fd << RESET << std::endl;
        std::vector<char> &buffer = client->getReadBuffer();
        std::string raw(buffer.begin(), buffer.end());
        size_t first_line_end = raw.find("\r\n");
        if (first_line_end != std::string::npos)
        {
            std::string first_line = raw.substr(0, first_line_end);
            size_t first_space = first_line.find(" ");
            size_t second_space = first_line.find(" ", first_space + 1);
            if (first_space != std::string::npos && second_space != std::string::npos)
            {
                std::string uri = first_line.substr(first_space + 1, second_space - first_space - 1);
                std::string resolved = resolvePath(client, uri);
                std::cout << CYAN << "[DEBUG] URI: " << uri << " -> Resolved Path: " << resolved << RESET << std::endl;
            }
        }
        std::cout << "--- Raw Request ---\n" << raw << "-------------------" << std::endl;

        //client->processRequest();

        if (client->isResponseReady())
        {
            for (size_t i = 0; i < _pollSet.size(); ++i)
            {
                if (_pollSet[i].fd == client_fd)
                {
                    _pollSet[i].events |= POLLOUT;
                    break;
                }
            }
        }
    }
    else if (bytesRead == 0)
    {
        std::cout << BLUE << "[INFO] Client " << client_fd << " closed connection" << RESET << std::endl;
        closeConnection(client_fd);
    }
    else if (bytesRead == -1)
    {
        std::cerr << RED << "[ERROR] recv() on client " << client_fd << " failed: " << strerror(errno) << RESET << std::endl;
        closeConnection(client_fd);
    }
}

void ServerManager::handleWrite(int client_fd)
{
    if (_activeClients.find(client_fd) == _activeClients.end()) return;
    Client *client = _activeClients[client_fd];
    if (client->sendData() < 0)
    {
        std::cerr << RED << "[ERROR] send() to client " << client_fd << " failed" << RESET << std::endl;
        closeConnection(client_fd);
    }
    else if (client->getWriteBuffer().empty())
    {
        for (size_t i = 0; i < _pollSet.size(); ++i)
        {
            if (_pollSet[i].fd == client_fd)
            {
                _pollSet[i].events &= ~POLLOUT;
                break;
            }
        }
    }
}

bool ServerManager::validateConfig(const ServerConfig &config)
{
    struct stat sb;
    bool valid = true;
    std::string root = config.getRoot();
    if (!root.empty() && (stat(root.c_str(), &sb) != 0 || !S_ISDIR(sb.st_mode)))
    {
        std::cerr << RED << "[CONFIG] Invalid server root: " << root << RESET << std::endl;
        valid = false;
    }
    std::vector<Location> locations = config.getLocations();
    for (size_t i = 0; i < locations.size(); ++i)
    {
        std::string loc_root = locations[i].getRoot();
        if (!loc_root.empty() && (stat(loc_root.c_str(), &sb) != 0 || !S_ISDIR(sb.st_mode)))
        {
            std::cerr << RED << "[CONFIG] Invalid location '" << locations[i].getPath() << "' root: " << loc_root << RESET << std::endl;
            valid = false;
        }
        if (locations[i].isUploadEnabled())
        {
            std::string up = locations[i].getUploadPath();
            if (stat(up.c_str(), &sb) != 0 || !S_ISDIR(sb.st_mode))
            {
                std::cerr << RED << "[CONFIG] Invalid upload path: " << up << RESET << std::endl;
                valid = false;
            }
        }
    }
    std::map<int, std::string> error_pages = config.getErrorPages();
    for (std::map<int, std::string>::iterator it = error_pages.begin(); it != error_pages.end(); ++it)
    {
        std::string path = it->second;
        if (!path.empty() && path[0] == '/')
            path = path.substr(1);
        if (stat(path.c_str(), &sb) != 0 || S_ISDIR(sb.st_mode))
        {
            std::cerr << RED << "[CONFIG] Invalid error page for code " << it->first << ": " << it->second << RESET << std::endl;
            valid = false;
        }
    }
    return valid;
}

void ServerManager::setNonBlocking(int fd)
{
    if (fcntl(fd, F_SETFL, O_NONBLOCK) == -1)
        std::cerr << RED << "[ERROR] fcntl() non-block failed for fd " << fd << RESET << std::endl;
}

void ServerManager::addToPoll(int fd, short events)
{
    struct pollfd pfd;
    pfd.fd = fd;
    pfd.events = events;
    pfd.revents = 0;
    _pollSet.push_back(pfd);
}

void ServerManager::removeFromPoll(int fd)
{
    for (std::vector<struct pollfd>::iterator it = _pollSet.begin(); it != _pollSet.end(); ++it)
    {
        if (it->fd == fd)
        {
            _pollSet.erase(it);
            break;
        }
    }
}

void ServerManager::closeConnection(int fd)
{
    if (_activeClients.count(fd))
    {
        delete _activeClients[fd];
        _activeClients.erase(fd);
    }
    close(fd);
    removeFromPoll(fd);
}

std::string ServerManager::resolvePath(Client *client, const std::string &uri)
{
    const ServerConfig &config = client->getConfig();
    std::string root = config.getRoot();
    std::vector<Location> locations = config.getLocations();
    std::string resolvedPath = "";
    const Location *bestMatch = NULL;
    for (size_t i = 0; i < locations.size(); ++i)
    {
        if (uri.find(locations[i].getPath()) == 0)
        {
            if (!bestMatch || locations[i].getPath().length() > bestMatch->getPath().length())
                bestMatch = &locations[i];
        }
    }
    std::vector<std::string> indices;
    if (bestMatch)
    {
        if (!bestMatch->getRoot().empty())
            root = bestMatch->getRoot();
        indices = bestMatch->getIndex();
        resolvedPath = root + uri.substr(bestMatch->getPath().length() == 1 ? 0 : bestMatch->getPath().length());
    }
    else
    {
        indices = config.getIndex();
        resolvedPath = root + uri;
    }
    struct stat sb;
    if (stat(resolvedPath.c_str(), &sb) == 0 && S_ISDIR(sb.st_mode))
    {
        if (resolvedPath[resolvedPath.length() - 1] != '/')
            resolvedPath += "/";
        for (size_t i = 0; i < indices.size(); ++i)
        {
            std::string tryIndex = resolvedPath + indices[i];
            if (stat(tryIndex.c_str(), &sb) == 0 && !S_ISDIR(sb.st_mode))
                return tryIndex;
        }
    }
    return resolvedPath;
}
