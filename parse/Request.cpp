#include "../webserv.hpp"

const std::map<std::string, std::string> Request::getHeaders() const {
    return headers;
}

void Request::setContentLength(size_t length) {
    contentLength = length;
}

size_t Request::getContentLength() const {
    return contentLength;
}

std::string Request::trim(const std::string &line)
{
    size_t start = 0;
    while (start < line.size() && std::isspace(static_cast<unsigned char>(line[start])))
        start++;
    size_t end = line.size();
    while (end > start && std::isspace(static_cast<unsigned char>(line[end - 1])))
        end--;
    return line.substr(start, end - start);
}

std::pair<std::string, std::string> Request::splitLine(const std::string &line) {
    size_t pos = line.find(":");
    if (pos != std::string::npos)
        return std::make_pair(
                Request::trim(line.substr(0, pos)),
                Request::trim(line.substr(pos + 1))
        );
    return std::make_pair("","");
}

Request::Request(ServerConfig &config)
    : config(&config), parsingState(State::REQLINE), method(Method::NONE_), uri(""), httpVersion(""), path(""), 
    query(""), body(""), buffer(), contentLength(0), errorCode(0){

}

bool Request::isComplete() const {
    return parsingState == State::DONE;
}

bool Request::headersCompleted() const {
    return parsingState == State::HEADERS_COMPLETE;
}

bool Request::hasFailed() const {
    return parsingState == State::FAILED;
}

size_t Request::findCRLF(size_t start, std::vector<char> &data) {
    for (size_t i = start; i < data.size(); i++) {
        if (buffer[i] == '\r' && buffer[i+1] == '\n')
            return i;
    }
    return std::string::npos;
}

void Request::feedData(const char* data, size_t len) {
    buffer.insert(buffer.end(), data, data + len);
    
    // Step 1: Parse request line
    if (parsingState == State::REQLINE) {
        size_t pos = findCRLF(0, buffer);
        if (pos == std::string::npos) {
            if (buffer.size() > 8192) parsingState = State::FAILED;
            return;
        }
        
        std::string line(buffer.begin(), buffer.begin() + pos);
        parseRequestLine(line);
        buffer.erase(buffer.begin(), buffer.begin() + pos + 2);
        
        if (parsingState == State::FAILED) return;
        parsingState = State::HEADERS;
    }

    // Step 2: Parse headers
    if (parsingState == State::HEADERS) {
        std::string str(buffer.begin(), buffer.end());
        size_t end = str.find("\r\n\r\n");
        if (end == std::string::npos) {
            if (buffer.size() > 8192) parsingState = State::FAILED;
            return;
        }
        
        parseHeaders(str.substr(0, end));
        buffer.erase(buffer.begin(), buffer.begin() + end + 4);

        if (parsingState == State::FAILED)
            return;
        parsingState = State::HEADERS_COMPLETE;
        return ;
    }

    // Step 3: Parse body
    if (parsingState == State::BODY) {
        std::cout << "################[" << buffer.data() << "]##################";
        // if payload , parse them as body ...
        // if GET, ignore the body
        // if big, save it to temp file
        //  size_t bodyReceived = buffer.size();
        if (contentLength > 1048576) {
            parseFileBody();
        } else {
            parseStrBody();
        }
        parsingState = State::DONE;
    }

}


void Request::continueToBody() {
    parsingState = method == Method::POST_ ? State::BODY : State::DONE;
}


const Location* Request::findMatchingLocation() const {
    const std::vector<Location>& locations = config->getLocs();
    const Location* bestMatch = NULL;
    size_t longestMatch = 0;
    
    for (size_t i = 0; i < locations.size(); ++i) {
        std::string locPath = locations[i].getPath();
        
        // find() returns 0 if string starts with locPath
        if (path.find(locPath) == 0) {
            if (locPath.size() > longestMatch) {
                bestMatch = &locations[i];
                longestMatch = locPath.size();
            }
        }
    }
    
    return bestMatch;
}

bool Request::isMethodAllowed(const Location* loc) const {
    if (loc == NULL) return false;
    std::string methods[4];
    methods[0] = "NONE";
    methods[1] = "GET";
    methods[2] = "POST";
    methods[3] = "DELETE";
    const std::vector<std::string>& allowedMethods = loc->getAllowedMethods();
    for (size_t i = 0; i < allowedMethods.size(); ++i) {
        if (methods[method] == allowedMethods[i]) {
            return true;
        }
    }
    return false;
}

void Request::setError(int code) {
    errorCode = code;
    parsingState = State::FAILED;
}

// void Request::validateRequest() {
//     // CHECK_CONFIG if the path is valid and allowed in the current server/location
//    location = const_cast<Location*>(findMatchingLocation());
//     if (location == NULL) {
//         errorCode = 404;
//         parsingState = State::FAILED;
//         return ;
//     }
//     std::cout << "PATH: " << location->getRoot() << std::endl;
//     // CHECK_CONFIG if the method is allowed in the current server/location
//     if (!isMethodAllowed(location)) {
//         errorCode = 405;
//         parsingState = State::FAILED;
//         return ;
//     }
    
//     // CHECK_CONFIG if the body size is within limits
//     // if (method == Method::POST_ && contentLength > loc->getMaxBodySize()) {
//     //     errorCode = 413;
//     //     parsingState = State::FAILED;
//     //     return ;
//     // }
//     // set error code if any of the above checks fail
// }

void Request::parseStrBody() {}
void Request::parseFileBody() {}

void Request::parseHeaders(const std::string &str) {
    size_t pos = 0; 
    size_t lineEnd = 0;
    std::string line;
    while (pos < str.size()) {
        lineEnd = str.find("\r\n", pos);

        // std::cout << "====> CURRENT LINE PARSEHEADERS STR \033[1;31m{" << str << "}\033[0m"  << lineEnd << std::endl << std::endl;
        // std::cout << "====> current line parseHeaders pos " << pos << " lineEnd "  << lineEnd << std::endl;
        if (lineEnd != std::string::npos) {
            line = str.substr(pos, lineEnd - pos);
            if (line.empty())
                break ;
            // std::cout << "====> found : in the line "  << line.find(":") << std::endl;
            if (line.find(":", 0) == std::string::npos) {
                parsingState = State::FAILED;
                break ;
            }
            
            headers.insert(Request::splitLine(line));
        }
        else    
            break ;
        pos = lineEnd + 2;
    }
}

void Request::parseRequestLine(std::string &line) {

    std::istringstream iss(line);
    std::string w;

    if (method == Method::NONE_ && (iss >> w))
    {
        if (w == "GET")
            method = Method::GET_;
        else if (w == "POST")
            method = Method::POST_;
        else if (w == "DELETE")
            method = Method::DELETE_;
    }

    if (!(iss >> uri) || uri.empty() || uri[0] != '/') {
        setError(400);
        return ;
    }
    if (!(iss >> httpVersion) || httpVersion.size() != 8 || httpVersion.substr(0, 7) != "HTTP/1.") {
        setError(400);
        return ;
    }
    if (httpVersion[7] != '0' && httpVersion[7] != '1') {
        setError(505);
        return ;
    }
    if (method == Method::NONE_) {
        setError(405);
        return ;
    }
    size_t qpos = uri.find("?");
    if (qpos != std::string::npos) {
        query = uri.substr(qpos + 1);
    }
    path = uri.substr(0, qpos);
    
    
    std::cout << GREEN << "[" << httpVersion << "]" << RESET << std::endl;
}


Request::~Request() { }

Method::type Request::getMethod() const {
    return this->method;
}

std::string Request::getPath() const {
    return this->path;
}

const ServerConfig &Request::getConfig() const {
    return *config;
}

void Request::showData() {
    std::vector<std::string> v;
    v.push_back("REQLINE");
    v.push_back("HEADERS");
    v.push_back("BODY");
    v.push_back("DONE");
    v.push_back("FAILED");

    std::cout << "METHOD [" << (method == Method::GET_ ? "GET" : (method == Method::POST_ ? "POST" : (method == Method::DELETE_ ? "DELETE" : "NONE")));
    std::cout << "] URI [" << uri;
    std::cout << "] PATH [" << path;
    std::cout << "] Query [" << query;
    std::cout << "] HTTP_VERSION [" << httpVersion;
    std::cout << "] ERROR [" << errorCode;
    std::cout << "] PARSING STATE [" << (v[parsingState]) << "]";
    std::cout << std::endl << std::endl;

    std::cout << "Header Fields: " << std::endl;
    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it) {
        std::cout << "[" << it->first << "]: [" << it->second << "]" << std::endl;
    }
    // getConfig().print();
    std::cout << YELLOW << "Root: " << getConfig().getRoot();
    std::cout << " allowed methods: " << getConfig().getAutoindex() << RESET << std::endl;
}
