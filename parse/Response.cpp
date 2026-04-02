#include "../webserv.hpp"

Response::Response(Request &req, ClientContext &ctx, std::vector<char> &wbuff)
    : status_code(200), contentType(""), contentLength(0), req(req), ctx(ctx), wbuff(wbuff), fileToServe(""), isDir(false), isCGI(false), _fileStream(NULL), _fileRemaining(0) {
    if (this->req.isComplete())
        std::cout << std::endl;
}

void Response::serve() {

    // std::cout << "status code " << status_code << std::endl;
    if (req.getErrorCode() != 0) {
        status_code = req.getErrorCode();
        std::cout << MAGENTA << "serving Response ===>" << status_code << RESET << std::endl;
        setContentLength();
        serveHeader();
        serveError();
        return ;
    }
    // std::string str = "HTTP/1.0 200 OK\r\nContent-Length: 13\r\n\r\nHello World!\n";
    // for (size_t i = 0; i < str.size(); i++)
    //     wbuff.push_back(str[i]);
    // return ;

    // calculate Length here whether the length of the file/response
    setContentLength(fileToServe);
    if (req.getMethod() == Method::POST_)
        servePost(fileToServe);
    else if (req.getMethod() == Method::DELETE_)
        serveDelete(fileToServe);
    else if (req.getMethod() == Method::GET_)
        serveGet(fileToServe);
    // std::cout << content.str();
}

void Response::setContentLength(std::string &path) {
    if (status_code != 200)
        return ;
    std::ifstream file(path.c_str(), std::ios::binary | std::ios::ate);
    if (!file.is_open())
        contentLength = 0;
    else {
        contentLength = file.tellg();
        file.close();
    }
}

void Response::setContentLength() {
    std::map<int, std::string> errorPages = ctx.getConfig()->getErrorPages_();
    std::map<int, std::string>::const_iterator it = errorPages.find(status_code);
    if (it != errorPages.end()) {
        contentLength = it->second.size();
        return ;
    }
}

void Response::serveGet(std::string &filePath) {
    if (isDir)
        serveFolder(filePath);
    else if (isCGI)
        serveCGI(filePath);
    else
        serveStaticFile(filePath);
}

void Response::serveCGI(std::string &filePath) {
    (void)filePath;
}

void Response::serveStaticFile(std::string &filePath) {
    _fileStream = new std::ifstream(filePath.c_str(), std::ios::binary);
    if (!_fileStream->is_open()) {
        delete _fileStream;
        _fileStream = NULL;
        status_code = 500;
        return ;
    }
    _fileStream->seekg(0, std::ios::end);
    contentLength = _fileStream->tellg();
    _fileStream->seekg(0, std::ios::beg);
    contentType = getMimeType(filePath);
    _fileRemaining = contentLength;
    serveHeader();
}
void Response::serveFolder(std::string &filePath) {
    std::string list;

    list += "<html>\r\n";
    list += "<head><title>Index of " + req.getPath() + "</title></head>\r\n";
    list += "<body>";
    list += "<h1>Index of " + req.getPath() + "</h1><hr><pre>";
    DIR* dir = opendir(filePath.c_str());
    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        list += "<a href=\"/" + req.getPath() + "/" + std::string(entry->d_name) +"\">" + std::string(entry->d_name) +"</a>\r\n";
    }
    closedir(dir);
    list += "</pre><hr></body>\r\n";
    list += "</html>";

    contentLength = list.size();
    contentType = "text/html";
    serveHeader();

    // change later
    wbuff.insert(wbuff.end(), list.begin(), list.end());

}

void Response::serveDelete(std::string &filePath) {
    if (isDir) {
        // explore all subfolders and delete them
    } else if (isCGI) {
        // send as post request to cgi maybe and add delete to form
    } else {
        // if (std::remove(filePath.c_str()) == 0) {
        // remove the file
        // }
    }
    (void)filePath;
}

void Response::serveHeader() {
    std::map<int, std::string> status;

    status.insert(std::pair<int, std::string>(200, "OK"));
    status.insert(std::pair<int, std::string>(201, "Created"));
    status.insert(std::pair<int, std::string>(202, "Accepted"));
    status.insert(std::pair<int, std::string>(204, "No Content"));

    status.insert(std::pair<int, std::string>(301, "Moved Permanently"));
    status.insert(std::pair<int, std::string>(302, "Moved Temporarily"));
    status.insert(std::pair<int, std::string>(304, "Not Modified"));

    status.insert(std::pair<int, std::string>(401, "Unauthorized"));
    status.insert(std::pair<int, std::string>(403, "Forbidden"));
    status.insert(std::pair<int, std::string>(404, "Not Found"));
    status.insert(std::pair<int, std::string>(405, "Method Not Allowed"));
    status.insert(std::pair<int, std::string>(411, "Length Required"));
    status.insert(std::pair<int, std::string>(413, "Content Too Large"));

    status.insert(std::pair<int, std::string>(500, "Internal Server Error"));
    status.insert(std::pair<int, std::string>(501, "Not Implemented"));
    status.insert(std::pair<int, std::string>(502, "Bad Gateway")); // 
    status.insert(std::pair<int, std::string>(503, "Service Unavailable"));
    status.insert(std::pair<int, std::string>(505, "HTTP Version Not Supported"));

    std::time_t t = std::time(NULL);
    std::tm* tm_struct = std::gmtime(&t);

    char buffer[128];
    std::strftime(buffer, sizeof(buffer), "%a, %d %b %Y %H:%M:%S GMT", tm_struct);
    std::string dt(buffer);
    std::stringstream content;
    content << "HTTP/1.0 " << status_code << " " << status[status_code] << "\r\n";
    content << "Server: WebServ/42\r\n";
    content << "Date: " << dt << "\r\n";
    content << "Content-Type: " << contentType << "\r\n";
    content << "Content-Length: " << contentLength << "\r\n";
    content << "Connection: close\r\n\r\n";
    std::string str = content.str();
    wbuff.insert(wbuff.end(), str.begin(), str.end());

}

void Response::serveError() {
    std::map<int, std::string> errorPages = ctx.getConfig()->getErrorPages_();
    std::map<int, std::string>::const_iterator it = errorPages.find(status_code);
    if (it != errorPages.end()) {
        // const std::string& resp = it->second;
        wbuff.insert(wbuff.end(), it->second.begin(), it->second.end());
    }
    wbuff.insert(wbuff.end(), "\r\n", "\r\n");
}

bool Response::validatePath() {
    struct stat sb;

    fileToServe = ctx.getResolvedPath();

    if (stat(fileToServe.c_str(), &sb) == -1)
        status_code = errno == EACCES ? 403 : 404;
    else if (S_ISDIR(sb.st_mode)) {
        if (ctx.getConfig()->getAutoindex() == false) {
            for (size_t i = 0; i < ctx.getConfig()->getIndex().size(); i++)
            {
                std::cout << "trying " << (fileToServe + ctx.getConfig()->getIndex()[i]) << std::endl;
                if (stat((fileToServe + "/" + ctx.getConfig()->getIndex()[i]).c_str(), &sb) == 0 && S_ISREG(sb.st_mode)) {
                    fileToServe += "/" + ctx.getConfig()->getIndex()[i];
                    break ;
                }
            }
        }
        else {
            isDir = true;
        }
    }
    else if (!S_ISREG(sb.st_mode))
        status_code = 403;
    return status_code == 200;
    
}

Response::~Response() {
    if (_fileStream) {
        _fileStream->close();
        delete _fileStream;
    }
}

int Response::getStatusCode() const {
    return status_code;
}

std::string Response::getMimeType(const std::string& path) {
    size_t dot = path.rfind('.');
    if (dot == std::string::npos)
        return "application/octet-stream";
    std::string ext = path.substr(dot + 1);
    for (int i = 0; MIME_TABLE[i].ext; ++i)
        if (ext == MIME_TABLE[i].ext)
            return MIME_TABLE[i].mime;
    return "application/octet-stream";
}



bool Response::hasFilePending() const {
    return _fileStream != NULL && _fileStream->is_open() && _fileRemaining > 0;
}

void Response::streamNextChunk() {
    char chunk[65536];
    size_t toRead = std::min(_fileRemaining, sizeof(chunk));
    _fileStream->read(chunk, toRead);
    size_t got = _fileStream->gcount();
    wbuff.insert(wbuff.end(), chunk, chunk + got);
    _fileRemaining -= got;
    if (_fileRemaining == 0) {
        _fileStream->close();
        delete _fileStream;
        _fileStream = NULL;
    }
}
















/* POST PART */

class Clien
{
public:
    std::map<std::string, std::string> map;
};

void fill_map(std::map<std::string, std::string> &map,
              std::string &line, bool &eol, std::string &value)
{
    std::cout << "zakaria : " << line << std::endl;
    if (line.empty())
    {
        if (eol)
            value += '\n';
        eol = true;
        return;
    }
    if (eol)
    {
        value += line;
        value += '\n';
        return;
    }
    std::stringstream ss(line);
    std::string str;
    getline(ss, str, ';');
    std::string first = str.substr(0, str.find(':'));
    std::string second = str.substr(str.find(':') + 2, str.length() - (str.find(':')));
    map.insert(std::make_pair(first, second));
    while (getline(ss, str, ';'))
    {
        first = str.substr(1, str.find('=') - 1);
        second = str.substr(str.find('=') + 2, (str.find_last_of('"') - str.find('=')) - 2);
        map.insert(std::make_pair(first, second));
    }
}
void parce_url_uncoded(std::ifstream &body)
{
    Clien client;
    std::string line;
    while (std::getline(body, line, '&'))
    {
        std::string first = line.substr(0, line.find('='));
        std::string second = line.substr(line.find('=') + 1, line.length() - line.find('=') - 1);
        client.map.insert(std::make_pair(first, second));
    }
}
#include "map"

void make_something(std::string &line, std::string &boundaary, bool &flag)
{
    if (line == boundaary)
        return ;
    (void)boundaary;
    if (line == "\r"){
        flag = true;
        return ;
    }
        std::cout << "\nziko\n";
    std::map<std::string , std::string> map;
    std::pair<std::string , std::string> pair;
    std::stringstream ss(line);
    std::string str;
    while (std::getline(ss, str, ';'))
    {
        if (str.find(':') != std::string::npos)
        {
            pair.first = str.substr(0, str.find(':'));
            pair.second = str.substr(str.find(':'), str.length() - str.find(':'));
            std::cout << "pair.first : " << pair.first << std::endl;
            std::cout << "pair.second : " << pair.second << std::endl;
        }
        else if (str.find('=') != std::string::npos)
        {
            pair.first = str.substr(0, str.find('='));
            pair.second = str.substr(str.find('='), str.length() - str.find('='));
            std::cout << "pair.first : " << pair.first << std::endl;
            std::cout << "pair.second : " << pair.second << std::endl;
        }
        if (str == "\r")
            break;
        std::cout << "str : " << str << std::endl;
    }
    



}

void parce_multipart(std::ifstream &body, std::string &boundary)
{
    Clien client;
    bool flag = false;
    std::map<std::string, std::string> map;
    std::string end(boundary + "--");
    std::string line;
    std::string value;
    std::getline(body, line, '\n');
    // std::cout << "line : " << line << std::endl;
    while (std::getline(body, line, '\n'))
    {
        if (line == end)
            break;
        make_something(line, boundary,flag);





















      
    }
}
std::string intToString(int number)
{
    std::stringstream ss;
    ss << number;
    return ss.str();
}
std::string getName()
{
    time_t timestamp = time(NULL);
    struct tm datetime = *localtime(&timestamp);
    std::string name(intToString(datetime.tm_hour) + ':' + intToString(datetime.tm_min) + ':' + intToString(datetime.tm_sec));
    return name;
}
void parce_text(std::ifstream &body)
{
    Clien client;

    std::string line;
    std::string value;
    while (std::getline(body, line, '\n'))
        value += line += '\n';
    std::string name = getName();
    std::ofstream file(name.c_str());
    file << value;
    file.close();
}

int check_multipart(std::string &content, std::string &boundary)
{
    std::string type = content.substr(0, 19);
    std::cout << "type : " << type << std::endl;
    if (type == "multipart/form-data")
    {
        size_t pos = content.find("boundary=");
        if (pos == std::string::npos)
            return (1);
        boundary = content.substr(pos + 10);
        std::cout << "boundary : " << boundary << std::endl;
    }
    return (0);
}
void Response::servePost(std::string &filePath)
{
    // req.showData();
    std::string boundary;
    (void)filePath;
    std::ifstream on(req.getBodyPath().c_str());
    std::string body;
    while (std::getline(on, body, '\n'))
    {
        std::cout << "body : " << body << std::endl;
    }
    std::ifstream in(req.getBodyPath().c_str());
    std::string content = req.getHeader("content-type");
    if (content.empty())
        content = "application/x-www-form-urlencoded";
    if (content == "application/x-www-form-urlencoded") {
        parce_url_uncoded(in);
        return ;
    }
    else if (content == "text/plain") {
        parce_text(in);
        return ;
    }
    else if (!check_multipart(content, boundary)) {
        parce_multipart(in, boundary);
        return ;
    }
}
