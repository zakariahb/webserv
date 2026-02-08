#include "Request.hpp"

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

Request::Request()
    : parsingState(State::REQLINE), method(Method::NONE_), uri(""), httpVersion(""), path(""), 
    query(""), body(), buffer(), contentLength(0), errorCode(0) {

}

bool Request::isComplete() const {
    if (parsingState == State::DONE) {
        std::cout << "METHOD [" << (method == Method::GET_ ? "GET" : (method == Method::POST_ ? "POST" : (method == Method::DELETE_ ? "DELETE" : "NONE")));
        std::cout << "] URI [" << uri;
        std::cout << "] Query [" << query;
        std::cout << "] HTTP_VERSION [" << httpVersion << "]";
        std::cout << "] ERROR [" << errorCode << "]";
        std::cout << std::endl << std::endl;
        std::cout << "Header Fields: " << std::endl;
        for (std::map<std::string, std::string>::iterator it = headers.begin(); it != headers.end(); ++it) {
            std::cout << "[" << it->first << "]: [" << it->second << "]" << std::endl;  
        }
        std::cout << "Body ---Start--- \n";
        std::cout.write(&body[0], body.size());  // Use write for binary safety
        std::cout << "\nBody ---End--- \n" << std::endl;
    }
    return parsingState == State::DONE;
}

bool Request::hasFailed() const {
    return parsingState == State::FAILED;
}

size_t Request::findCRLF(size_t start) {
    for (size_t i = start; i < headerEndPos - 1; i++) {
        if (buffer[i] == '\r' && buffer[i+1] == '\n')
            return i;
    }
    return std::string::npos;
}

void Request::feedData(const std::vector<char> &chunk) {
    buffer.insert(buffer.end(), chunk.begin(), chunk.end());
    if (parsingState == State::REQLINE) {
        size_t pos = findCRLF(0);
        if (pos == std::string::npos)
        {
            if (buffer.size() > 8192)
                parsingState = State::FAILED;
            return ;
        }
        std::string req(buffer.begin(), buffer.begin() + pos);
        parseRequestLine(req);
        if (parsingState == State::FAILED)
            return ;
        
        buffer.erase(buffer.begin(), buffer.begin() + pos + 2);
    }

    if (parsingState == State::HEADERS) {
        std::string str(buffer.begin(), buffer.end());
        
        size_t headersEnd = str.find("\r\n\r\n");
        if (headersEnd != std::string::npos) {
            if (buffer.size() > 8192)
                parsingState = State::FAILED;
            return ;
        }
        parseHeaders(str.substr(0, headersEnd));

        

    }

    if (parsingState == State::BODY) {
        // if payload , parse them as body ...
        // if GET, ignore the body
        // if big, save it to temp file

    }

    if (parsingState == State::DONE || parsingState == State::)

}

void Request::parseData(const std::vector<char> &rawData) {
    size_t pos = 0;
    std::string line;
    
    // Find first line ending
    size_t lineEnd = 0;
    while (lineEnd < rawData.size() && rawData[lineEnd] != '\n')
        lineEnd++;
    
    if (lineEnd > 0) {
        line.assign(rawData.begin(), rawData.begin() + lineEnd);
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        parseRequestLine(line);
    }
    
    pos = lineEnd + 1;
    
    // Parse headers
    while (pos < rawData.size()) {
        lineEnd = pos;
        while (lineEnd < rawData.size() && rawData[lineEnd] != '\n')
            lineEnd++;
        
        line.assign(rawData.begin() + pos, rawData.begin() + lineEnd);
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);
        
        if (line.empty())
            break;  // End of headers
        
        if (line.find(":") != std::string::npos)
            headers.insert(Request::splitLine(line));
        
        pos = lineEnd + 1;
    }
    
    // Body starts after empty line
    if (pos < rawData.size()) {
        body.assign(rawData.begin() + pos, rawData.end());
        contentLength = body.size();
    }
}

void Request::parseHeaders(std::string &line) {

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

    if (method == Method::NONE_ || !(iss >> uri) || uri.empty() || uri[0] != '/') {
        errorCode = 400;
        parsingState = State::FAILED;
        return ;
    }
    size_t qpos = uri.find("?");
    if (qpos != std::string::npos) {
        query = uri.substr(qpos + 1);
        uri = uri.substr(0, qpos);
    }
    if (!(iss >> httpVersion)) {
        this->parsingState = State::FAILED;
        return ;
    }
    if (httpVersion == "HTTP/1.0") {
        this->parsingState = State::HEADERS;
        return ;
    }
    errorCode = (httpVersion.size() >= 5) ? 505 : 400;
    this->parsingState = State::FAILED;
}

Request::Request(const Request &other) {
    (void)other;
}

Request& Request::operator=(const Request &other) {
    (void)other;
}

Request::~Request() { }