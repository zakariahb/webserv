#include "../webserv.hpp"

Client::Client(int fd, const std::vector<ServerConfig> &configs) 
    : _clientFd(fd), _configs(configs), _status(REQUEST_INCOMPLETE), _isResponseReady(false), req(), ctx(configs), res(req, ctx, _writeBuffer)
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
#include <strings.h>
int Client::recvData()
{
    char buffer[4096];
    // std::memset(buffer, 0, sizeof(buffer));
    // std::cout << GREEN << "[" << (int)(buffer[0]) << "]" << RESET << std::endl;
    int bytesRead = recv(_clientFd, buffer, sizeof(buffer), 0);
    if (bytesRead > 0 && buffer[bytesRead - 1] == EOT) // EOT
        req.setError(400);
    std::cout << "readbytes are " << bytesRead << " [" << (int)(buffer[bytesRead - 1]) << "]=" << "[" << buffer[bytesRead - 1] << "]" << std::endl;
    if (bytesRead > 0) {
        if (!req.isComplete() && !req.hasFailed()) {

            req.feedData(buffer, bytesRead);
        }
        if (req.hasFailed()) {
            std::cout << "request failed early no need to read more ...." << std::endl;
            res.serve();
            return 0;
        }
        if (req.headersCompleted()) {
            std::cout << YELLOW << "headers are completed" << std::endl;
            ctx.resolve(req);
            if (!ctx.getLocation()) {
                req.setError(404);
                std::cout << "not found error " << std::endl;
            } else if (!ctx.getIsMethodAllowed()) {
                req.setError(405);
                std::cout << "method not allowed error " << std::endl;
            } else if (req.getMethod() == Method::POST_ && !ctx.getHasContentLength()) {
                req.setError(411);
                std::cout << "length required error " << ctx.getHasContentLength() << std::endl;
            } else if (req.getMethod() == Method::POST_ && ctx.getContentLength() > ctx.getConfig()->getClientMaxBodySize()) {
                req.setError(413);
                std::cout << "payload too large error " << std::endl;
            } else if (!res.validatePath()) {
                req.setError(res.getStatusCode());
                res.serve(); // This will serve the appropriate error page based on the status code set in validatePath
                std::cout << "error in path not validated so returning " << std::endl;
            } else {
                std::cout << "path is validated " << std::endl;
                req.continueFeedingBody(); // Continue feeding body if needed, this will handle the case where headers are completed but body is not fully received yet
            }
            // check for 404, 405, 413, 411 and set the appropriate error code in req
            // 404 if no matching location
            // 405 if method not allowed in the matched location
            // 413 if content length exceeds max body size in the matched location
            // 411 if content length is not provided in post request
            // 401 if authentication is required and not provided or invalid (not implemented yet)

            // if resolving Error set the appropriate Error
            
            // req.showData();
            std::cout << "finished header resolving CL: " << req.getContentLength() << RESET << std::endl;
        }
        

        if (req.isComplete() || req.hasFailed()) {
            std::cout << "request " << (req.isComplete() ? "is completed " : "has failed") << " at the end of the loop req.isComplete() || req.hasFailed()" << std::endl;
            res.serve();  // Builds response into _writeBuffer
            return 0;     // Signal done reading
        }
        
        return bytesRead;  // Continue reading
    }
    
    if (bytesRead == 0) return -1;  // Client closed
    return (errno == EAGAIN || errno == EWOULDBLOCK) ? bytesRead : -1;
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
