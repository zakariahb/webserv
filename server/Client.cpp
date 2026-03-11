#include "../webserv.hpp"

Client::Client(int fd, const std::vector<ServerConfig> &configs) 
    : _clientFd(fd), _configs(configs), _status(REQUEST_INCOMPLETE), _isResponseReady(false), req(), res(req, _writeBuffer)
{
}

Client::~Client()
{
}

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
    char buffer[4096];
    int bytesRead = recv(_clientFd, buffer, sizeof(buffer), 0);
    
    if (bytesRead > 0)
    {
        // _readBuffer.insert(_readBuffer.end(), buffer, buffer + bytesRead);
        req.feedData(buffer, bytesRead);
        if (req.isComplete() || req.hasFailed()) {
            _status = REQUEST_READY; 
            res.serve();
            std::cout << "completed/failed should start response" << std::endl;
            // std::cout << res.getContent() << std::endl;
            // addToWriteBuffer(res.getContent());
            // buffer
            _isResponseReady = true;
            std::cout << _writeBuffer.data() << std::endl;
            return -1;
        }
        std::cout << "still reading ... " << std::endl;
        return bytesRead;
    }
    else if (bytesRead == 0)
        return 0;
    else
    {
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return -2;
        return -1;
    }
}

int Client::sendData()
{
    if (_writeBuffer.empty()) return 0;
    int bytesSent = send(_clientFd, &_writeBuffer[0], _writeBuffer.size(), 0);
    if (bytesSent > 0)
    {
        _writeBuffer.erase(_writeBuffer.begin(), _writeBuffer.begin() + bytesSent);
        if (_writeBuffer.empty() && _status == REQUEST_DONE)
        {
             _isResponseReady = false;
             _status = REQUEST_INCOMPLETE;
        }
        return bytesSent;
    }
    else if (bytesSent < 0)
    {
        if (errno == EAGAIN || errno == EWOULDBLOCK)
            return 0;
        return -1;
    }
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
    if (_status != REQUEST_READY) return;

    _status = REQUEST_PROCESSING;

    std::string response = "HTTP/1.1 200 OK\r\nContent-Length: 13\r\n\r\nHello World!\n";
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
