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

std::vector<char *> Request::getEnv()
{
    std::vector<char *> env;
    std::string length = "CONTENT-LENGTH=" + contentLength; 
    env.push_back(length);
    return env;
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

std::string Request::toLower(const std::string &s)
{
    std::string res = s;
    for (size_t i = 0; i < res.size(); ++i)
        res[i] = std::tolower(static_cast<unsigned char>(res[i]));
    return res;
}

std::pair<std::string, std::string> Request::splitLine(const std::string &line) {
    size_t pos = line.find(":");
    if (pos != std::string::npos) {
        std::string key = Request::trim(line.substr(0, pos));
        std::string value = Request::trim(line.substr(pos + 1));
        key = Request::toLower(key);
        return std::make_pair(
                key,
                value
        );
    }
        
    return std::make_pair("","");
}

Request::Request()
    : parsingState(State::REQLINE), method(Method::NONE_), uri(""), httpVersion(""), path(""), 
    query(""), body(""), buffer(), contentLength(0), errorCode(0), tmpBodyFile("") {
        std::ostringstream oss;
        oss << std::rand();
        tmpBodyFile = TMP_PATH + oss.str();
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
        // std::cout << BOLD << CYAN << " ============================> PARSING REQUEST LINE " << RESET << std::endl;
        size_t pos = findCRLF(0, buffer);
        if (pos == std::string::npos) {
            if (buffer.size() > 8192) parsingState = State::FAILED;
            return;
        }
        
        std::string line(buffer.begin(), buffer.begin() + pos);
        parseRequestLine(line);
        buffer.erase(buffer.begin(), buffer.begin() + pos + 2);
        
        if (parsingState == State::FAILED)
            return;
        parsingState = State::HEADERS;
    }

    // Step 2: Parse headers
    if (parsingState == State::HEADERS) {
        // std::cout << BOLD << CYAN << " ============================> PARSING HEADER " << RESET << std::endl;
        std::string str(buffer.begin(), buffer.end());
        size_t end = str.find("\r\n\r\n");
        if (end == std::string::npos) {
            if (str == "\r\n") {
                buffer.clear();
                parsingState = State::HEADERS_COMPLETE;
                return;
            }
            // std::cout << "waiting headers to be completed means \\r\\n\\r\\n" << std::endl;
            return;
        }
        // std::cout << "headers to parse [" << str << "] end: " << end << std::endl;
        if (end == 0) { // no headers found just \r\n\r\n
            buffer.erase(buffer.begin(), buffer.begin() + 4);
            parsingState = State::HEADERS_COMPLETE;
            return;
        }
        parseHeaders(str.substr(0, end + 2));
        // std::cout << "before erasing old buffer " << std::endl;
        buffer.erase(buffer.begin(), buffer.begin() + end + 4);
        // std::cout << "after erasing old buffer " << std::endl;
        if (parsingState == State::FAILED)
            return;
        parsingState = State::HEADERS_COMPLETE;
        return;
    }

    // Step 3: Parse body
    if (parsingState == State::BODY) {
        // std::cout << BOLD << CYAN << " ============================> PARSING BODY " << RESET << std::endl;
        // std::cout << "################[" << buffer.size() << "] len: " << len << "##################" << std::endl;
        // std::cout << BOLD << RED << " starting... " << RESET << std::endl;
        parseFileBody();
    }
}


void Request::continueFeedingBody() {
    parsingState = method == Method::POST_ ? State::BODY : State::DONE;
    if (parsingState == State::BODY) {
        if (buffer.size() >= 2 && buffer[0] == '\r' && buffer[1] == '\n')
            buffer.erase(buffer.begin(), buffer.begin() + 2);
        parseFileBody();
    }
}

std::string Request::getBodyPath() const {
    return tmpBodyFile;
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

void Request::parseFileBody() {
    if (contentLength == 0) {
        parsingState = State::DONE;
        return ;
    }
    std::cout << "start parseFileBody " << contentLength << std::endl;
    size_t toWrite = std::min(buffer.size(), contentLength);

    std::ofstream ofs(tmpBodyFile.c_str(), std::ios::binary | std::ios::app);
    if (!ofs) {
        setError(500);
        return;
    }
    std::cout << YELLOW << "writing data: " << std::endl;

    std::cout << std::string(buffer.data(), toWrite) << std::endl;

    ofs.write(buffer.data(), toWrite);
    std::cout << "end writing data" << RESET << std::endl;
    ofs.close();
        contentLength -= toWrite;
    buffer.erase(buffer.begin(), buffer.begin() + toWrite);
    std::cout << "end parseFileBody " << contentLength << std::endl;

    if (contentLength == 0)
        parsingState = State::DONE;
}

void Request::parseHeaders(const std::string &str) {
    size_t pos = 0; 
    size_t lineEnd = 0;
    std::string line;
    // std::cout << "trying to parse headers ......... from [" << str  << "]" << std::endl;
    while (pos < str.size()) {
        lineEnd = str.find("\r\n", pos);
        // std::cout << "position of CRLF is " << lineEnd << std::endl;
        // std::cout << "====> CURRENT LINE PARSEHEADERS STR \033[1;31m{" << str << "}\033[0m"  << lineEnd << std::endl << std::endl;
        // std::cout << "====> current line parseHeaders pos " << pos << " lineEnd "  << lineEnd << std::endl;
        if (lineEnd == std::string::npos)
            break ;

        line = str.substr(pos, lineEnd - pos);
        // std::cout << "line is [" << line << "]" << std::endl;
        if (line.empty()) {
            pos = lineEnd + 2;
            // std::cout << MAGENTA << "NNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNNN " << RESET << std::endl;
            continue ;
        }

        // std::cout << "====> found : in the line "  << line.find(":") << std::endl;
        if (line.find(":", 0) == std::string::npos) {
            // std::cout << MAGENTA << "PPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP " << RESET << std::endl;
            parsingState = State::FAILED;
            break ;
        }
        // std::cout << "our line is " << line << std::endl;
        headers.insert(Request::splitLine(line));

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
    // if (uri.size() > 1)
    //     uri = uri.substr(0, uri.find_last_of('/'));
    std::cout << "uri is [" << uri << "]" << std::endl;
    size_t qpos = uri.find("?");
    if (qpos != std::string::npos) {
        query = uri.substr(qpos + 1);
    }
    path = uri.substr(0, qpos);
}

State::step Request::getParsingState() const { return parsingState; }

Request::~Request() {
    // if (!tmpBodyFile.empty()) {
    //     if (std::remove(tmpBodyFile.c_str()) == 0)
    //         std::cout << "removed body file " << tmpBodyFile.c_str() << std::endl;
    // }
}

Method::type Request::getMethod() const {
    return this->method;
}

std::string Request::getPath() const { return this->path; }

void Request::showData() {
    std::cout << "showoing data" << std::endl;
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
    std::cout << std::endl
              << std::endl;

    std::cout << "Header Fields: " << std::endl;
    for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it)
    {
        std::cout << "[" << it->first << "]: [" << it->second << "]" << std::endl;
    }
}

const std::string Request::getHeader(std::string key) const {
    const std::map<std::string, std::string>& hdrs = getHeaders();
    std::map<std::string, std::string>::const_iterator it = hdrs.find(key);
    if (it != hdrs.end()) {
        return it->second;
    }
    return "";
}