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

Request::Request(std::ifstream &file)
    : method(Method::NONE_), uri(""), httpVersion(""), path(""), 
    query(""), body(), contentLength(0), errorCode(0), completed(false) {
    
    
    enum State {
        PARSING_HEADERS,
        PARSING_BODY,
        PARSE_DONE,
        PARSE_FAILED
    } state;

    while (true) {
        int buff_size = (std::rand() % 42) + 1; 
        std::vector<char> buffer (buff_size);
        file.read(buffer.data(), buff_size);
        std::streamsize bytes = file.gcount();
        if (bytes < 0)
        {
            break ;
        }
        // if still need the header, I will do it in string so it is easy to manipulate (find and get till new line etc...) (suitable for GET requests as they are not big 8kb)
        std::string rawData(buffer.begin(), buffer.end());
        parseBuffer(buffer);
        //if not I will use the vector char itself to fill the variable/file depending on the content-length.

    }
}

bool Request::isCompleted() const {
    if (completed) {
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
    return completed;
}

bool Request::parseBuffer(std::vector<char> &rawData) {
    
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
        parseRequest(line);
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

void Request::parseRequest(std::string &line) {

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

    if (method == Method::NONE_ || !(iss >> uri) || uri[0] != '/') {
        errorCode = 400;
        return ;
    }
    size_t qpos = uri.find("?");
    if (qpos != std::string::npos) {
        query = uri.substr(qpos + 1);
        uri = uri.substr(0, qpos);
    }
    if (!(iss >> httpVersion))
        return ;
    if (httpVersion == "HTTP/1.0")
        return ;
    else if (httpVersion.size() >= 5)
        errorCode = 505;
    else
        errorCode = 400;
}


Request::Request(const Request &other) {
    (void)other;
}

Request& Request::operator=(const Request &other) {
    (void)other;
}

Request::~Request() { }