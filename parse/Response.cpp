#include "../webserv.hpp"

Response::Response(Request &req, ClientContext &ctx, std::vector<char> &wbuff)
    : status_code(200), contentType(""), contentLength(0), req(req), ctx(ctx), wbuff(wbuff), fileToServe(""), isDir(false), isCGI(false), _fileStream(NULL), _fileRemaining(0), _additionalHeaders("") {
    if (this->req.isComplete())
        std::cout << std::endl;
}

void Response::serve(){
    if (req.getErrorCode() != 0) {
        status_code = req.getErrorCode();
        std::cout << MAGENTA << "serving early error Response ===>" << status_code << RESET << std::endl;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
        std::cout << YELLOW << "early error Response done ===>" << status_code << RESET << std::endl;
        return ;
    }
    
    if (ctx.getLocation()->isRedirect()) {
        status_code = ctx.getLocation()->getRedirect().first;
        std::string response = buildPlainResponse();
        contentLength = response.size();
        serveHeader();
        wbuff.insert(wbuff.end(), response.begin(), response.end());
        return ;
    }
    // req.showData();
    if (req.getMethod() == Method::GET_)
        serveGet(fileToServe);
    else if (req.getMethod() == Method::POST_)
        servePost(fileToServe);
    else if (req.getMethod() == Method::DELETE_)
        serveDelete(fileToServe);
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

std::string Response::getErrorPage() {
    std::map<int, std::pair<bool, std::string> > errorPages = ctx.getConfig()->getErrorPages_();
    std::map<int, std::pair<bool, std::string> >::const_iterator it = errorPages.find(status_code);
    if (it != errorPages.end()) {
        if (!it->second.first) {
            contentLength = it->second.second.size();
            return it->second.second;
        }
        std::cout << GREEN "file inteded to be open is " << it->second.second << RESET << std::endl;
        std::string errPagePath = joinPath(ctx.getConfig()->getRoot(), it->second.second);
        std::ifstream errFile(errPagePath.c_str());
        if (!errFile.is_open()) {
            status_code = 500;
            return "Server Error!";
        }
        std::stringstream buffer;
        buffer << errFile.rdbuf();
        std::string tmp = buffer.str();
        contentLength = tmp.size();
        return tmp;
    }
    return "";
}

void Response::serveGet(std::string &filePath) {
    if (isDir)
        serveFolder(filePath);
    else if (isCGI)
        serveCGI(filePath, "GET");
    else
        serveStaticFile(filePath);
}

std::string intToString(size_t number)
{
    std::stringstream ss;
    ss << number;
    return ss.str();
}

std::map<std::string, std::string> parseHeaders(const std::string& raw) {
    std::map<std::string, std::string> headers;
    std::istringstream stream(raw);
    std::string line;

    while (std::getline(stream, line)) {
        size_t colonPos = line.find(':');
        
        if (colonPos != std::string::npos) {
            headers.insert(splitLine(line));
        }
    }
    return headers;
}

void Response::serveCGI(std::string &filePath, std::string method)
{
    std::vector<std::string> env;

    std::string length = intToString(ctx.getContentLength());
    env.push_back("CONTENT_LENGTH=" + length);
    env.push_back("CONTENT_TYPE=" + req.getHeader("content-type"));
    env.push_back("QUERY_STRING=" + req.getQuery());
    env.push_back("REQUEST_METHOD=" + method);
    env.push_back("SERVER_PROTOCOL=HTTP/1.0");
    env.push_back("GATEWAY_INTERFACE=CGI/1.1");
    env.push_back("SCRIPT_FILENAME=" + filePath);
    env.push_back("SCRIPT_NAME=" + req.getPath());
    env.push_back("PATH_INFO=");
    if (!req.getHeader("cookie").empty())
        env.push_back("HTTP_COOKIE=" + req.getHeader("cookie"));    
    env.push_back("REDIRECT_STATUS=200");

    std::vector<char *> envp;
    std::vector<std::string>::iterator it = env.begin();
    envp.reserve(env.size() + 1);
    for (;it != env.end();it++)
        envp.push_back(const_cast<char*>(it->c_str()));
    envp.push_back(NULL);

    std::string interpreter = getCgiInterpreter();
    char* const args[] = { 
        const_cast<char*>(interpreter.c_str()), 
        const_cast<char*>(fileToServe.c_str()), 
        NULL 
    };

    int in_fd[2];
    int out_fd[2];
    if (pipe(in_fd) == -1 || pipe(out_fd) == -1)
    {
        status_code = 502;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
        return;
    }
    fcntl(out_fd[0], F_SETFL, O_NONBLOCK);
    pid_t pid = fork();
    if (pid == -1)
    {
        status_code = 502;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
        return;
    }
    if (pid == 0) {
        dup2(in_fd[0], STDIN_FILENO);       
        dup2(out_fd[1], STDOUT_FILENO);
        
        close(in_fd[0]); close(in_fd[1]);
        close(out_fd[0]); close(out_fd[1]);
        execve(args[0], args, &envp[0]);
        status_code = 502;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
        exit(1); 
    } else {
        time_t start = time(0);
        close(in_fd[0]);
        close(out_fd[1]);
        if (method == "POST") {
            std::string file = req.getBodyPath();
            std::ifstream intfile(file.c_str());
            std::string line;
            std::ifstream f(file.c_str(), std::ios::binary);
            std::string body((std::istreambuf_iterator<char>(f)),
                  std::istreambuf_iterator<char>());
                if (!body.empty()) {
                    write(in_fd[1], body.c_str(), body.length());
                }
        }
        close(in_fd[1]);
        
        std::string out;
        char buffer[4096];
        int status;
        while (true) {
            if (time(0) - start > 5) {
                kill(pid, SIGKILL);
                waitpid(pid, &status, 0);
                status_code = 504;
                std::string response = getErrorPage();
                serveHeader();
                serveError(response);
                return;
            }
            ssize_t bytes = read(out_fd[0], buffer, sizeof(buffer));
            if (bytes > 0)
                out.append(buffer, bytes);
            else if (bytes == 0)
                break;
        }
        close(out_fd[0]);
        waitpid(pid, &status, WNOHANG);
        serveResponseCGI(out);
        return ;
    }
}

void Response::serveSessionExample(std::string &filePath) {
    req.showData();
    std::cout << YELLOW << "session_manager address ===>" << ctx.getSessionManager() << RESET << std::endl;
    std::string cookieHeader = req.getHeader("cookie");

    if (filePath.find("/index.html") != std::string::npos) {

        t_session browserCookies;
        if (!cookieHeader.empty())
            browserCookies = SessionManager::parseCookies(cookieHeader);

        t_session sessionData;
        for (t_session::iterator it = browserCookies.begin(); it != browserCookies.end(); ++it) {
            if (it->first != "AAZWS_SESSION")
                sessionData[it->first] = it->second;
        }

        std::string sessionId;
        t_session::iterator aazws = browserCookies.find("AAZWS_SESSION");
        if (aazws != browserCookies.end() && ctx.getSessionManager()->getSession(aazws->second) != NULL) {
            sessionId = aazws->second;
            // *ctx.getSessionManager()->getSession(sessionId) = sessionData;
        }
        std::cout << "sessionId " << sessionId << std::endl;
        if (sessionId.empty())
            sessionId = ctx.getSessionManager()->addSession(sessionData);
        
        std::cout << "sessionId2 " << sessionId << std::endl;

        _additionalHeaders = "Set-Cookie: AAZWS_SESSION=" + sessionId + "; Path=/;";

        std::ifstream tmpIfs(filePath.c_str());
        if (!tmpIfs.is_open()) {
            status_code = 500;
            std::string errResp = getErrorPage();
            serveHeader();
            serveError(errResp);
            return;
        }
        std::stringstream ss;
        ss << tmpIfs.rdbuf();
        std::string response = ss.str();

        std::string sessionHtml;
        t_session *uSession = ctx.getSessionManager()->getSession(sessionId);
        if (uSession != NULL && !uSession->empty()) {
            for (t_session::iterator it = uSession->begin(); it != uSession->end(); ++it)
                sessionHtml += "<tr><td>" + it->first + "</td><td>" + urlDecode(it->second) + "</td></tr>";
        } else {
            sessionHtml = "<tr><td colspan=\"2\" class=\"empty\">No active session.</td></tr>";
        }


        ctx.getSessionManager()->printSessions();

        size_t pos = response.find("{{ SESSIONS_FROM_SERVER }}");
        if (pos != std::string::npos)
            response.replace(pos, 26, sessionHtml);

        contentLength = response.size();
        contentType = "text/html";
        serveHeader();
        wbuff.insert(wbuff.end(), response.begin(), response.end());
        return;
    }

    if (filePath.find("/logout.html") != std::string::npos) {
        if (!cookieHeader.empty()) {
            t_session gotCookies = SessionManager::parseCookies(cookieHeader);
            t_session::iterator it = gotCookies.find("AAZWS_SESSION");
            if (it != gotCookies.end()) {
                ctx.getSessionManager()->removeSession(it->second);
                _additionalHeaders = "Set-Cookie: AAZWS_SESSION=; Path=/; Max-Age=0; HttpOnly";
            }
        }
    }

    // if (filePath.find("/login.html") != std::string::npos) {
    //     if (!cookieHeader.empty()) {
    //         t_session gotCookies = SessionManager::parseCookies(cookieHeader);
    //         t_session::iterator it = gotCookies.find("AAZWS_SESSION");
    //         if (it != gotCookies.end())
    //             _additionalHeaders = "Set-Cookie: AAZWS_SESSION=" + it->second + "; Path=/;";
    //     }
    // }

    _fileStream = new std::ifstream(filePath.c_str(), std::ios::binary);
    if (!_fileStream->is_open()) {
        delete _fileStream;
        _fileStream = NULL;
        status_code = 500;
        std::string errResp = getErrorPage();
        serveHeader();
        serveError(errResp);
        return;
    }
    _fileStream->seekg(0, std::ios::end);
    contentLength = _fileStream->tellg();
    _fileStream->seekg(0, std::ios::beg);
    contentType = getMimeType(filePath);
    _fileRemaining = contentLength;
    serveHeader();
}

void Response::serveStaticFile(std::string &filePath) {
    if (access(filePath.c_str(), F_OK) != 0) {
        status_code = 404;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
        return ;
    } else if (access(filePath.c_str(), R_OK) != 0) {
        status_code = 403;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
        return ;
    }
    if (ctx.getLocation()->getPath() == "/session") {
        serveSessionExample(filePath);
        return ;
    }
    _fileStream = new std::ifstream(filePath.c_str(), std::ios::binary);
    if (!_fileStream->is_open()) {
        delete _fileStream;
        _fileStream = NULL;
        status_code = 500;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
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

    std::string basePath = req.getPath();
    if (basePath.empty() || basePath[basePath.size() - 1] != '/')
        basePath += '/';

    DIR* dir = opendir(filePath.c_str());
    if (!dir) {
        status_code = errno == EACCES ? 403 : 404;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
        return ;
    }

    list += "<!DOCTYPE html>\r\n";
    list += "<html lang=\"en\">\r\n";
    list += "<head>\r\n";
    list += "<meta charset=\"UTF-8\">\r\n";
    list += "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\r\n";
    list += "<title>Index of " + req.getPath() + "</title>\r\n";

    list += "<style>\r\n";
    list += "body { font-family: Arial, sans-serif; background:#0f172a; color:#e2e8f0; margin:0; padding:20px; }\r\n";
    list += "h1 { font-size:22px; margin-bottom:10px; }\r\n";
    list += ".container { max-width:900px; margin:auto; }\r\n";
    list += "table { width:100%; border-collapse: collapse; margin-top:15px; }\r\n";
    list += "th, td { padding:10px; text-align:left; }\r\n";
    list += "th { border-bottom:1px solid #334155; color:#94a3b8; }\r\n";
    list += "tr:hover { background:#1e293b; }\r\n";
    list += "a { color:#38bdf8; text-decoration:none; }\r\n";
    list += "a:hover { text-decoration:underline; }\r\n";
    list += ".dir { color:#22c55e; }\r\n";
    list += ".file { color:#e2e8f0; }\r\n";
    list += ".footer { margin-top:20px; font-size:12px; color:#64748b; }\r\n";list += ".credits { margin-top:30px; padding-top:15px; border-top:1px solid #334155; display:flex; justify-content:space-around; }\r\n";
    list += ".person { display:flex; align-items:center; gap:10px; }\r\n";
    list += ".person img { width:40px; height:40px; border-radius:50%; object-fit:cover; border:2px solid #334155; }\r\n";
    list += ".person a { color:#e2e8f0; font-size:14px; }\r\n";
    list += ".person a:hover { color:#38bdf8; }\r\n";
    list += "</style>\r\n";

    list += "</head>\r\n";
    list += "<body>\r\n";
    list += "<div class=\"container\">\r\n";

    list += "<h1>Index of " + req.getPath() + "</h1>\r\n";
    list += "<table>\r\n";
    list += "<tr><th>Name</th><th>Type</th></tr>\r\n";

    struct dirent* entry;
    while ((entry = readdir(dir)) != NULL) {
        std::string name = entry->d_name;
        if (name == ".")
            continue;
        bool is_dir = (entry->d_type == DT_DIR);

        list += "<tr>";
        list += "<td><a href=\"" + basePath + name + "\" class=\"" + (is_dir ? "dir" : "file") + "\">";
        list += (is_dir ? "📁 " : "📄 ") + name;
        list += "</a></td>";
        list += "<td>" + std::string(is_dir ? "Directory" : "File") + "</td>";
        list += "</tr>\r\n";
    }
    closedir(dir);

    list += "</table>\r\n";
    list += "<div class=\"footer\">Webserv42 Directory Listing</div>\r\n";
    list += "<div class=\"credits\">";


    // Person 1
    list += "<div class=\"person\">";
    list += "<img src=\"https://cdn.intra.42.fr/users/806ad2f231069b86aff6a24a34070d1b/zalaksya.jpg\" alt=\"Zakaria Laksyar\">";
    list += "<a href=\"https://profile.intra.42.fr/users/zalaksya\" target=\"_blank\">Zakaria Laksyar</a>";
    list += "</div>";

    // Person 2
    list += "<div class=\"person\">";
    list += "<img src=\"https://cdn.intra.42.fr/users/18424117af6a46097d9038978ac497ad/aessaadi.jpg\" alt=\"Ayoub Essaadi\">";
    list += "<a href=\"https://profile.intra.42.fr/users/aessaadi\" target=\"_blank\">Ayoub Essaadi</a>";
    list += "</div>";

    // Person 3
    list += "<div class=\"person\">";
    list += "<img src=\"https://cdn.intra.42.fr/users/d5cb4fbe9f24c23572880177f3428ec0/amsaq.jpeg\" alt=\"Amine Msaq\">";
    list += "<a href=\"https://profile.intra.42.fr/users/amsaq\" target=\"_blank\">Amine Msaq</a>";
    list += "</div>";

    list += "</div>";
    list += "</div>\r\n";
    list += "</body>\r\n";
    list += "</html>\r\n";

    contentLength = list.size();
    contentType = "text/html";
    serveHeader();

    // change later
    wbuff.insert(wbuff.end(), list.begin(), list.end());

}

std::string Response::buildPlainResponse() {
    std::stringstream content;
    content << status_code << " " << statusPair()[status_code] << "\r\n";
    std::string str = content.str();
    return str;
}

void Response::deleteFile(const std::string &filePath) {
    if (remove(filePath.c_str()) == -1)
        status_code = errno == EACCES ? 403 : 500;
    else
        status_code = 204;
}

void Response::deleteDirectory(const std::string &dirPath) {
    DIR *dir = opendir(dirPath.c_str());
    if (!dir) { status_code = 403; return; }

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        std::string name = entry->d_name;
        if (name == "." || name == "..")
            continue;
        std::string full = dirPath + "/" + name;
        struct stat sb;
        if (stat(full.c_str(), &sb) == 0 && S_ISDIR(sb.st_mode))
            deleteDirectory(full);
        else
            remove(full.c_str());
    }
    closedir(dir);
    if (rmdir(dirPath.c_str()) == -1)
        status_code = 500;
    else
        status_code = 204;
}

void Response::serveDelete(std::string &filePath) {
    if (isCGI) {
        status_code = 501;
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
        return ;
    }
    struct stat sb;
    if (stat(filePath.c_str(), &sb) == -1) {
        status_code = 404;
        return;
    }
    if (S_ISDIR(sb.st_mode))
        deleteDirectory(filePath);
    else
        deleteFile(filePath);
    
    if (status_code >= 400) {
        // setContentLength();
        std::string response = getErrorPage();
        serveHeader();
        serveError(response);
    } else if (status_code >= 200 && status_code < 300) {
        std::string response = buildPlainResponse();
        contentLength = response.size();
        serveHeader();
        wbuff.insert(wbuff.end(), response.begin(), response.end());
    }
}

/*

// show error >= 400
status_code = 403;
std::string response = getErrorPage();
serveHeader();
serveError(response);
return ;



// build normal response (not error) < 400
status_code = 201;
std::string response = buildPlainResponse();
contentLength = response.size();
serveHeader();
wbuff.insert(wbuff.end(), response.begin(), response.end());
return ;

*/

std::map<int, std::string> Response::statusPair() {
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
    status.insert(std::pair<int, std::string>(502, "Bad Gateway"));
    status.insert(std::pair<int, std::string>(503, "Service Unavailable"));
    status.insert(std::pair<int, std::string>(504, "Gateway Timeout"));
    status.insert(std::pair<int, std::string>(505, "HTTP Version Not Supported"));
    return status;
}

void Response::serveResponseCGI(std::string &str) {
    std::cout << "ext : " << ext << std::endl;
    if (ext == ".py")
    {
        status_code = 200;
        contentLength = str.size();
        contentType = "text/html";
        serveHeader();
        wbuff.insert(wbuff.end(), str.begin(), str.end());
    }
    else 
    {
        std::time_t t = std::time(NULL);
        std::tm* tm_struct = std::gmtime(&t);
        
        std::string ba = str.substr(0, str.find("\r\n\r\n"));
        std::cout << "ext2 : " << ext << std::endl;
        std::string out = str.substr(str.find("\r\n\r\n") + 4, str.length() - (str.find("\r\n\r\n") + 4));
        std::cout << "ext3 : " << ext << std::endl;
        std::map<std::string, std::string>  headers = parseHeaders(ba);
        
        

        status_code = 200;
        char buffer[128];
        std::strftime(buffer, sizeof(buffer), "%a, %d %b %Y %H:%M:%S GMT", tm_struct);
        std::string dt(buffer);
        std::stringstream content;
        content << "HTTP/1.0 " << status_code << " " << statusPair()[status_code] << "\r\n";
        content << "Server: WebServ/42\r\n";
        content << "Date: " << dt << "\r\n";
        content << "Content-Length: " << out.size() << "\r\n";
        std::map<std::string, std::string>::iterator headerContentType = headers.find("content-type");
        if (headerContentType != headers.end()) {
            contentType = headers["content-type"];
            headers.erase("content-type");
        }
        else
            contentType = "text/html";
        content << "Content-Type: " << contentType << "\r\n";
        for (std::map<std::string, std::string>::iterator it = headers.begin(); it != headers.end(); it++) {
            std::cout << "[" << it->first << "] : [" << it->second << "]" << std::endl;
            content << it->first << ": " << it->second << "\r\n";
        }
        content << "Connection: close\r\n\r\n";

        
        // content << "Cache-Control: " <<  headers["cache-control"] << std::endl;
        // content << "Expires: " <<  headers["Expires"] << std::endl;
        // content << "Pragma: " <<  headers["Pragma"] << std::endl;
        // content << "Set-Cookie: " <<  headers["Set-Cookie"] << std::endl;
        // if (status_code != 400 && ctx.getLocation() && ctx.getLocation()->isRedirect())
        //     content << "Location: " << ctx.getLocation()->getRedirect().second << "\r\n";
        
        std::string res = content.str();
        wbuff.insert(wbuff.end(), res.begin(), res.end());
        wbuff.insert(wbuff.end(), out.begin(), out.end());
        
        // std::ofstream file("zakaria");

        // file << wbuff.data();
    }
}

void Response::serveHeader() {
    
    std::time_t t = std::time(NULL);
    std::tm* tm_struct = std::gmtime(&t);

    char buffer[128];
    std::strftime(buffer, sizeof(buffer), "%a, %d %b %Y %H:%M:%S GMT", tm_struct);
    std::string dt(buffer);
    std::stringstream content;
    content << "HTTP/1.0 " << status_code << " " << statusPair()[status_code] << "\r\n";
    content << "Server: WebServ/42\r\n";
    content << "Date: " << dt << "\r\n";
    content << "Content-Type: " << contentType << "\r\n";
    content << "Content-Length: " << contentLength << "\r\n";
    if (status_code != 400 && ctx.getLocation() && ctx.getLocation()->isRedirect())
        content << "Location: " << ctx.getLocation()->getRedirect().second << "\r\n";
    if (!_additionalHeaders.empty())
        content << _additionalHeaders << "\r\n";
    content << "Connection: close\r\n\r\n";
    std::string str = content.str();
    wbuff.insert(wbuff.end(), str.begin(), str.end());

}
 
void Response::serveError(const std::string &response) {
    if (!response.empty())
        wbuff.insert(wbuff.end(), response.begin(), response.end());
    wbuff.insert(wbuff.end(), "\r\n", "\r\n");
}

bool Response::isCgiFile(const std::string &filepath) {
    size_t dot = filepath.rfind('.');
    if (dot == std::string::npos)
        return false;
    ext = filepath.substr(dot);
    if (ctx.getLocation()->hasCgiExtension(ext))
        return true;
    ext.clear();
    return false;
}

std::string Response::getCgiInterpreter() {
    if (ext.empty())
        return "";
    const std::map<std::string, std::string>& m = ctx.getLocation()->getCgiExtensions();
    std::map<std::string, std::string>::const_iterator it = m.find(ext);
    if (it == m.end())
        return "";
    std::cout << ext << " -> " << it->second << std::endl;
    return it->second;
}

bool Response::validatePath() {
    struct stat sb;

    fileToServe = ctx.getResolvedPath();

    std::cout << "filetoserve: ["  << fileToServe << "] access() = " << stat(fileToServe.c_str(), &sb) << std::endl; 
    if (stat(fileToServe.c_str(), &sb) != 0) {
        status_code = (errno == EACCES || errno == EPERM) ? 403 : 404;
        std::cout << " stat failed errno " << errno << std::endl;
    }
    else if (S_ISDIR(sb.st_mode)) {
        for (size_t i = 0; i < ctx.getLocation()->getIndex().size(); i++)
        {
            std::cout << "trying " << (fileToServe + "/" + ctx.getLocation()->getIndex()[i]) << std::endl;
            if (stat((fileToServe + "/" + ctx.getLocation()->getIndex()[i]).c_str(), &sb) == 0 && S_ISREG(sb.st_mode)) {
                fileToServe += "/" + ctx.getLocation()->getIndex()[i];
                std::cout << GREEN << "Index file to serve is " << fileToServe << RESET << std::endl;
                isCGI = isCgiFile(fileToServe);
                return true;
            }
        }
        if (ctx.getLocation()->isAutoindex() == true) {
            isDir = true;
            return true;
        } else
            status_code = 404;
    } else if (S_ISREG(sb.st_mode)) {
        std::cout << " regular file should test for access " << std::endl;
        isCGI = isCgiFile(fileToServe);
        return true;
    } else
        status_code = 403;
    std::cout << YELLOW "Stats code from validatePath() " << status_code << RESET << std::endl;
    return false;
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




bool isTarget(char c)
{
    return c == '=' || c == '"' || c == ' ';
}

std::string trimBothEndsMulti(const std::string &str)
{
    size_t start = 0;
    size_t end = str.length();

    while (start < end && isTarget(str[start]))
        start++;
    while (end > start && isTarget(str[end - 1]))
        end--;
    return str.substr(start, end - start);
}

void printMap(const std::map<std::string, std::string> &map)
{
    for (std::map<std::string, std::string>::const_iterator pair = map.begin(); pair != map.end(); ++pair)
    {
        std::cout << pair->first << " : " << pair->second << std::endl;
    }
}

std::string getName()
{
    time_t timestamp = time(NULL);
    struct tm datetime = *localtime(&timestamp);
    std::string name(intToString(datetime.tm_hour) + ':' + intToString(datetime.tm_min) + ':' + intToString(datetime.tm_sec));
    return name;
}
void fill_map(std::string &line, bool &flag, std::map<std::string, std::string> &map)
{
    (void)flag;
    std::pair<std::string , std::string> pair;

    // std::cout << "line : " << line << std::endl;
    std::stringstream ss(line);
    std::string str;
    while (std::getline(ss, str, ';'))
    {
        std::cout << "loop\n";
        if (str.find(':') != std::string::npos)
        {
            pair.first = str.substr(0, str.find(':'));
            pair.second = str.substr(str.find(':') + 1, str.length() - str.find(':') - 1);
            pair.first = trimBothEndsMulti(pair.first);
            pair.second = trimBothEndsMulti(pair.second);
        }
        else if (str.find('=') != std::string::npos)
        {
            pair.first = str.substr(0, str.find('='));
            pair.second = str.substr(str.find('=') + 1, str.length() - str.find('=') - 2);
            pair.first = trimBothEndsMulti(pair.first);
            pair.second = trimBothEndsMulti(pair.second);
        }
        map.insert(pair);
    }
}
// int execute(std::map<std::string, std::string> &map, std::string &value, ClientContext &ctx)
// {
//     std::string path = ctx.getLocation()->getUploadPath();
//     if (map.find("filename") != map.end())
//     {
//         std::ofstream infile((path + '/'+ map["filename"]).c_str());
//         infile << value;
//         infile.close();
        
//     }
//     else if (map.find("name") != map.end())
//     {
//         std::pair<std::string, std::string> pair;
//         pair.first = map.at("name");
//         pair.second = value;
//         ctx.setInfo(pair);
//     }
//     return(0);
// }




int execute_stream(std::map<std::string, std::string> &map, std::ifstream &body,
                   const std::string &start_boundary, const std::string &end_boundary,
                   ClientContext &ctx)
{
    (void)end_boundary;
    std::string path = ctx.getLocation()->getUploadPath();
    bool is_file = map.find("filename") != map.end();

    std::ofstream outfile;
    if (is_file) {
        std::string fullPath = path + "/" + map["filename"];
        outfile.open(fullPath.c_str(), std::ios::out | std::ios::binary);
        if (!outfile.is_open()) return 1;
    }

    const size_t CHUNK = 4096;

    // 🔥 IMPORTANT: full delimiter includes CRLF
    std::string delim = "\r\n" + start_boundary;

    // keep enough bytes to detect boundary even if split
    const size_t GUARD = delim.size() + 4;

    std::string window;
    std::string field_value;

    while (true) {
        char buf[CHUNK];
        body.read(buf, CHUNK);
        std::streamsize n = body.gcount();
        if (n > 0)
            window.append(buf, n);

        size_t pos = window.find(delim);
        if (pos != std::string::npos) {
            // ✅ content ends BEFORE \r\n
            std::string content = window.substr(0, pos);
            if (content.size() >= 10) {
                std::cout << "LAST 10 BYTES: ";
                for (size_t i = content.size() - 10; i < content.size(); i++) {
                    unsigned char c = content[i];
                    std::cout << std::hex << (int)c << " ";
                }
                std::cout << std::dec << std::endl;
            } else {
                std::cout << "CONTENT TOO SMALL, SIZE=" << content.size() << std::endl;
            }
            if (is_file) {
                outfile.write(content.data(), content.size());
                outfile.close();
            } else if (map.find("name") != map.end()) {
                field_value += content;
                ctx.setInfo(std::make_pair(map["name"], field_value));
            }

            // move past "\r\n--boundary"
            size_t i = pos + delim.size();

            // check for end boundary "--"
            bool is_end = false;
            if (window.size() >= i + 2 && window.substr(i, 2) == "--") {
                is_end = true;
                i += 2;
            }

            // skip trailing "\r\n"
            if (window.size() >= i + 2 && window.substr(i, 2) == "\r\n")
                i += 2;

            // remove everything up to next part
            window.erase(0, i);

            return is_end ? 2 : 0;
        }

        // flush safe bytes
        if (window.size() > GUARD) {
            size_t safe = window.size() - GUARD;

            // 🔥 never flush if boundary could be inside safe zone
            size_t possible = window.find("\r\n--", safe > 4 ? safe - 4 : 0);
            if (possible != std::string::npos && possible < window.size())
                safe = possible;

            outfile.write(window.data(), safe);
            window.erase(0, safe);
        }

        if (body.eof() && n == 0)
            break;
    }

    if (is_file)
        outfile.close();

    return 1;
}

int parce_multipart(std::ifstream &body, std::string &boundary, ClientContext &ctx) {
    std::string line;
    std::map<std::string, std::string> part_headers;

    std::string start_boundary = "--" + boundary;
    std::string end_boundary   = "--" + boundary + "--";

    // skip the first boundary line
    if (!std::getline(body, line)) return 1;

    bool flag = false;
    while (true) {
        part_headers.clear();

        // read headers
        while (std::getline(body, line) && line != "\r" && !line.empty())
            fill_map(line, flag, part_headers);

        int result = execute_stream(part_headers, body, start_boundary, end_boundary, ctx);

        if (result == 2) return 0;
        if (result == 1) return 1;

        // ❌ DO NOT consume anything here anymore
    }
    return 0;
}







int execute(std::map<std::string, std::string> &map, std::string &value, ClientContext &ctx) {
    std::string path = ctx.getLocation()->getUploadPath();
    std::cout << "ayayay\n";
    if (map.find("filename") != map.end()) {
        std::string fullPath = path + "/" + map["filename"];
        // Open in binary mode
        std::ofstream outfile(fullPath.c_str(), std::ios::out | std::ios::binary);
        if (!outfile.is_open()) return 1;

        // Use write() for binary data instead of <<
        outfile.write(value.data(), value.size());
        outfile.close();
    } else if (map.find("name") != map.end()) {
        ctx.setInfo(std::make_pair(map["name"], value));
    }
    return 0;
}

// std::string readUntilRN(std::ifstream& file, int flag) {
//     (void)flag;
//     std::string result;
//     char c;

//     while (file.get(c)) 
//     {
//         if (c == '\r') 
//         {
//             if (file.peek() == '\n') {
//                 file.get();
//                 break;
//             }
//         }
//         result += c;
//     }
//     return result;
// }
// std::string readValue(std::ifstream& file, int flag) {
//     std::string result;
//     char c;

//     while (file.get(c)) {
//         if (c == '\r') {
//             if(flag)
//                 std::cout << "hhh\n";
//             if (file.peek() == '\n') {
//                 file.get();
//                 break;
//             }
//         }
//         result += c;
//     }
//     return result;
// }
// int parce_multipart(std::ifstream &body, std::string &boundary, ClientContext &ctx)
// {

//     bool flag = false;
//     std::string line;
//     std::string value = "";
//     std::map<std::string , std::string> map;
//     // line = readUntilRN(body, flag);
//     std::string end = boundary;
//     end = end.erase(end.length() - 1);
//     end += "--\r";
//     std::getline(body, line, '\n');
//     while (std::getline(body, line, '\n'))
//     { 
//         // line = readUntilRN(body, flag);
//         if (line == end){

//             execute(map, value, ctx);
//             break;
//         }
//         if (line == boundary)
//         {
//             execute(map, value, ctx);
//             flag = false;
//             map.clear();
//             value.clear();
//             continue;
//         }
//         if (flag)
//         {
            
//             value += line;
//             continue;
//         }
//         fill_map(line, flag, map);
//     }
//     return (0);
// }


void parce_text(std::ifstream &body)
{
    std::string line;
    std::string value;
    while (std::getline(body, line, '\n'))
        value += line += '\n';
    std::string name = getName();
    std::ofstream file(name.c_str());
    file << value;
    file.close();
}

int get_boundary(std::string &content, std::string &boundary)
{
    std::string type = content.substr(0, 19);
    if (type == "multipart/form-data")
    {
        size_t pos = content.find("boundary=");
        if (pos == std::string::npos)
        {
            boundary = "";
            return (0);
        }
        boundary = "--" + content.substr(pos + 9);
    }
    else
        boundary = "";
    return (0);
}

void parce_urlencoded(std::ifstream &body, ClientContext &ctx)
{
    std::string    line;
    while (std::getline(body, line , '&'))
    {
        std::string first = line.substr(0, line.find('='));
        std::string second = line.substr(line.find('=') + 1, line.length() - line.find('=') - 1);
        ctx.setInfo(std::make_pair(first, second));
    }
}

void Response::servePost(std::string &filePath)
{
    if (isCGI)
    {
        serveCGI(filePath, "POST");
        return ;
    }
    std::string boundary;
    std::ifstream in(req.getBodyPath().c_str());
    
    std::string content = req.getHeader("content-type");
    if (content == "text/plain") {
        parce_text(in);
        status_code = 200;
        std::string response = buildPlainResponse();
        contentLength = response.size();
        serveHeader();
        wbuff.insert(wbuff.end(), response.begin(), response.end());
        return ;
    }
    else if (content == "application/x-www-form-urlencoded")
    {
        parce_urlencoded(in, ctx);
        status_code = 200;
        std::string response = buildPlainResponse();
        contentLength = response.size();
        serveHeader();
        wbuff.insert(wbuff.end(), response.begin(), response.end());
        return;
    }
    if (!get_boundary(content, boundary)) {
        if (boundary.empty() || !ctx.getLocation()->isUploadEnabled())
        {
            if (boundary.empty())
                status_code = 400;
            if (!ctx.getLocation()->isUploadEnabled())
                status_code = 403;
            std::string response = getErrorPage();
            serveHeader();
            serveError(response);
            return ;
            
        }
        parce_multipart(in, boundary, ctx);
        status_code = 201;
        std::string response = buildPlainResponse();
        contentLength = response.size();
        serveHeader();
        wbuff.insert(wbuff.end(), response.begin(), response.end());
        return ;
    }
}


