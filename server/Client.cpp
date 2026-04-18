#include "../webserv.hpp"

#include "../webserv.hpp"

Client::Client(int fd, std::vector<ServerConfig> &configs)
    : _clientFd(fd),
      _configs(configs),
      _status(REQUEST_INCOMPLETE),
      _isResponseReady(false),
      _lastInteraction(std::time(NULL)),
      req(),
      ctx(configs[0]),
      res(req, ctx, _writeBuffer)
{
}

Client::~Client() {}

int Client::getFd() const
{
    return _clientFd;
}

void Client::appendReadBuffer(const char *data, size_t size)
{
    _readBuffer.insert(_readBuffer.end(), data, data + size);
}

std::vector<char> &Client::getReadBuffer()
{
    return _readBuffer;
}

std::vector<char> &Client::getWriteBuffer()
{
    return _writeBuffer;
}

int Client::recvData()
{
    char buffer[8192];

    int bytesRead = recv(_clientFd, buffer, sizeof(buffer), 0);

    if (bytesRead > 0)
    {
        _lastInteraction = std::time(NULL);
        if (!req.isComplete() && !req.hasFailed())
            req.feedData(buffer, bytesRead);

        if (req.hasFailed())
        {
            res.serve();
            return 0;
        }

        if (req.headersCompleted())
        {
            ctx.resolve(req);

            if (!ctx.getLocation())
                req.setError(404);
            else if (ctx.getResolvedPath().empty())
                req.setError(400);
            else if (!ctx.getIsMethodAllowed())
                req.setError(405);
            else if (req.getMethod() == Method::POST_ && !ctx.getHasContentLength())
                req.setError(411);
            else if (req.getMethod() == Method::POST_ &&
                     ctx.getContentLength() > ctx.getLocation()->getClientMaxBodySize())
                req.setError(413);
            else if (!res.validatePath())
            {
                req.setError(res.getStatusCode());
                res.serve();
            }
            else
            {
                req.continueFeedingBody();
            }
        }

        if (req.isComplete() || req.hasFailed())
        {
            res.serve();
            return 0;
        }

        return bytesRead;
    }
    if (bytesRead == 0)
        return -1; // client disconnected

    return -1; // error or unexpected case (NO errno allowed)
}

int Client::sendData()
{
    if (_writeBuffer.empty() && res.hasFilePending())
        res.streamNextChunk();

    if (_writeBuffer.empty())
        return 0;

    size_t chunk = std::min(_writeBuffer.size(), (size_t)8192);

    int bytesSent = send(_clientFd, &_writeBuffer[0], chunk, 0);

    if (bytesSent > 0)
    {
        _writeBuffer.erase(_writeBuffer.begin(),
                           _writeBuffer.begin() + bytesSent);

        if (_writeBuffer.empty() && !res.hasFilePending() &&
            _status == REQUEST_DONE)
        {
            _isResponseReady = false;
            _status = REQUEST_INCOMPLETE;
        }

        return bytesSent;
    }

    if (bytesSent < 0)
        return -1;

    return 0;
}

void Client::clearReadBuffer()
{
    _readBuffer.clear();
}

void Client::clearWriteBuffer()
{
    _writeBuffer.clear();
}

void Client::addToWriteBuffer(const std::string &data)
{
    _writeBuffer.insert(_writeBuffer.end(), data.begin(), data.end());
}

void Client::addToWriteBuffer(const char *data, size_t size)
{
    _writeBuffer.insert(_writeBuffer.end(), data, data + size);
}

void Client::processRequest()
{
    if (_status != REQUEST_READY)
        return;

    _status = REQUEST_PROCESSING;

    std::string response =
        "HTTP/1.1 200 OK\r\n"
        "Content-Length: 13\r\n"
        "\r\n"
        "Hello World!\n";

    addToWriteBuffer(response);

    _isResponseReady = true;
    _status = REQUEST_DONE;

    _readBuffer.clear();
}

bool Client::isResponseReady() const
{
    return _isResponseReady;
}

RequestStatus Client::getStatus() const
{
    return _status;
}

void Client::setStatus(RequestStatus s)
{
    _status = s;
}

const ServerConfig &Client::getConfig() const
{
    return _configs[0];
}

ServerConfig &Client::getConfig()
{
    std::cout  << GREEN "server manager address " << &_configs[0].getSessionManager() << std::endl;
    return _configs[0];
}

const Response& Client::getRes() const {
    return res;
}

bool Client::shouldTimeout() const {
    if (req.isComplete() || req.hasFailed())
        return false;
    std::time_t now = std::time(NULL);
    double diff = std::difftime(now, _lastInteraction);
    return diff > static_cast<double>(ctx.getConfig()->getTimeout());
}