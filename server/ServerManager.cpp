#include "../webserv.hpp"

static std::string normalizePath(const std::string &path)
{
    size_t i = 0;
    while (i < path.size() && path[i] == '/')
        i++;
    return path.substr(i);
}

static bool exists(const std::string &path)
{
    struct stat st;
    return (stat(path.c_str(), &st) == 0);
}

static bool isDirectory(const std::string &path)
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0)
        return false;
    return S_ISDIR(st.st_mode);
}

static bool isFile(const std::string &path)
{
    struct stat st;
    if (stat(path.c_str(), &st) != 0)
        return false;
    return S_ISREG(st.st_mode);
}

static bool isExecutable(const std::string &path)
{
    return (access(path.c_str(), X_OK) == 0);
}

bool ServerManager::validatePaths(const ServerConfig &config)
{
    std::string root = normalizePath(config.getRoot());
    if (!exists(root) || !isDirectory(root))
    {
        std::cerr << RED << "[CONFIG] Invalid root: "
                  << config.getRoot() << RESET << std::endl;
        return false;
    }

    std::map<int, std::string> errors = config.getErrorPages();
    for (std::map<int, std::string>::iterator it = errors.begin();
         it != errors.end(); ++it)
    {
        std::string err = normalizePath(it->second);
        if (!exists(err) || !isFile(err))
        {
            std::cerr << RED << "[CONFIG] Invalid error page: "
                      << it->second << RESET << std::endl;
            return false;
        }
    }

    const std::vector<Location> &locs = config.getLocations();
    for (size_t i = 0; i < locs.size(); ++i)
    {
        std::string locRoot = normalizePath(locs[i].getRoot());
        if (!exists(locRoot) || !isDirectory(locRoot))
        {
            std::cerr << RED << "[CONFIG] Invalid location root: "
                      << locs[i].getRoot() << RESET << std::endl;
            return false;
        }

        if (locs[i].isUploadEnabled())
        {
            std::string upload = normalizePath(locs[i].getUploadPath());
            if (!exists(upload) || !isDirectory(upload))
            {
                std::cerr << RED << "[CONFIG] Invalid upload path: "
                          << locs[i].getUploadPath() << RESET << std::endl;
                return false;
            }
        }

        std::map<std::string, std::string> cgi =
            locs[i].getCgiExtensions();
        for (std::map<std::string, std::string>::iterator it = cgi.begin();
             it != cgi.end(); ++it)
        {
            std::string bin = normalizePath(it->second);
            if (!exists(bin) || !isFile(bin) || !isExecutable(bin))
            {
                std::cerr << RED << "[CONFIG] Invalid CGI binary: "
                          << it->second << RESET << std::endl;
                return false;
            }
        }
    }

    return true;
}

ServerManager::ServerManager(const std::vector<ServerConfig> &configs)
    : _serverConfigs(configs)
{
    for (size_t i = 0; i < _serverConfigs.size(); ++i)
    {
        if (validatePaths(_serverConfigs[i]))
            setupServer(_serverConfigs[i]);
        else
            std::cerr << YELLOW << "[WARN] Skipping server block "
                      << i << RESET << std::endl;
    }
}

ServerManager::~ServerManager()
{
    for (std::map<int, Client*>::iterator it = _activeClients.begin();
         it != _activeClients.end(); ++it)
    {
        close(it->first);
        delete it->second;
    }

    for (size_t i = 0; i < _pollSet.size(); ++i)
        if (_pollSet[i].fd >= 0)
            close(_pollSet[i].fd);
}

void ServerManager::run()
{
    if (_pollSet.empty())
    {
        std::cerr << RED << "[FATAL] No listeners." << RESET << std::endl;
        return;
    }

    while (true)
    {
        if (poll(&_pollSet[0], _pollSet.size(), -1) < 0)
            break;

        for (size_t i = 0; i < _pollSet.size(); ++i)
        {
            if (_pollSet[i].revents & POLLIN)
            {
                if (_listeners.count(_pollSet[i].fd))
                    acceptConnection(_pollSet[i].fd);
                else
                    handleRead(_pollSet[i].fd);
            }

            if (_pollSet[i].revents & POLLOUT)
                handleWrite(_pollSet[i].fd);
        }
    }
}

void ServerManager::setupServer(ServerConfig &config)
{
    std::vector<std::pair<std::string, int> > listens =
        config.getListens();

    for (size_t i = 0; i < listens.size(); ++i)
    {
        char key[64];
        snprintf(key, sizeof(key), "%s:%d",
                 listens[i].first.c_str(), listens[i].second);

        if (_boundPorts.count(key))
        {
            _listeners[_boundPorts[key]].push_back(config);
            continue;
        }

        int fd = createSocket();
        if (fd < 0)
            continue;

        setNonBlocking(fd);

        if (!bindSocket(fd, listens[i].first, listens[i].second) ||
            !listenSocket(fd))
        {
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

int ServerManager::createSocket()
{
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    return fd;
}

void ServerManager::setNonBlocking(int fd)
{
    fcntl(fd, F_SETFL, O_NONBLOCK);
}

bool ServerManager::bindSocket(int fd,
                               const std::string &ip,
                               int port)
{
    struct sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));

    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = inet_addr(ip.c_str());

    return bind(fd, (struct sockaddr *)&addr,
                sizeof(addr)) == 0;
}

bool ServerManager::listenSocket(int fd)
{
    return listen(fd, SOMAXCONN) == 0;
}

void ServerManager::acceptConnection(int listen_fd)
{
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);

    int client_fd = accept(listen_fd,
                           (struct sockaddr *)&addr, &len);
    if (client_fd < 0)
        return;

    setNonBlocking(client_fd);

    _activeClients[client_fd] =
        new Client(client_fd, _listeners[listen_fd]);

    addToPoll(client_fd, POLLIN);

    std::cout << BLUE << "[INFO] New Client: "
              << client_fd << RESET << std::endl;
}

void ServerManager::handleRead(int fd)
{
    Client *client = _activeClients[fd];

    if (client->recvData() <= 0)
    {
        closeConnection(fd);
        return;
    }

    if (client->isResponseReady())
    {
        for (size_t i = 0; i < _pollSet.size(); ++i)
            if (_pollSet[i].fd == fd)
                _pollSet[i].events |= POLLOUT;
    }
}

void ServerManager::handleWrite(int fd)
{
    Client *client = _activeClients[fd];

    if (client->sendData() < 0)
    {
        closeConnection(fd);
        return;
    }

    if (client->getWriteBuffer().empty())
    {
        for (size_t i = 0; i < _pollSet.size(); ++i)
            if (_pollSet[i].fd == fd)
                _pollSet[i].events &= ~POLLOUT;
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

    std::cout << BLUE << "[INFO] Client "
              << fd << " disconnected." << RESET << std::endl;
}

void ServerManager::addToPoll(int fd, short events)
{
    struct pollfd p;
    p.fd = fd;
    p.events = events;
    p.revents = 0;
    _pollSet.push_back(p);
}

void ServerManager::removeFromPoll(int fd)
{
    for (std::vector<struct pollfd>::iterator it = _pollSet.begin();
         it != _pollSet.end(); ++it)
    {
        if (it->fd == fd)
        {
            _pollSet.erase(it);
            break;
        }
    }
}
