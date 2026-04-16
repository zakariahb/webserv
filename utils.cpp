#include "webserv.hpp"

std::string joinPath(const std::string &base, const std::string &path) {
    if (path.empty())
        return "";
    if (path[0] == '/')
        return path;
    if (base.empty())
        return path;
    if (base[base.size() - 1] == '/')
        return base + path;
    return base + "/" + path;
}

std::string urlDecode(const std::string& src) {
    std::string ret;
    char ch;
    int i, j;
    for (i = 0; i < (int)src.length(); i++) {
        if (src[i] == '%') {
            std::sscanf(src.substr(i + 1, 2).c_str(), "%x", &j);
            ch = static_cast<char>(j);
            ret += ch;
            i += 2;
        } else if (src[i] == '+') {
            ret += ' ';
        } else {
            ret += src[i];
        }
    }
    return ret;
}


std::string trim(const std::string &s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start])))
        start++;
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1])))
        end--;
    return s.substr(start, end - start);
}

std::string toLower(const std::string &s) {
    std::string res = s;
    for (size_t i = 0; i < res.size(); ++i)
        res[i] = std::tolower(static_cast<unsigned char>(res[i]));
    return res;
}

std::pair<std::string, std::string> splitLine(const std::string &line) {
    size_t pos = line.find(":");
    if (pos != std::string::npos) {
        std::string key = trim(line.substr(0, pos));
        std::string value = trim(line.substr(pos + 1));
        key = toLower(key);
        return std::make_pair(
                key,
                value
        );
    }
        
    return std::make_pair("","");
}

std::string getHeaderDate() {
    std::time_t t = std::time(NULL);
    std::tm* tm_struct = std::gmtime(&t);
    char buffer[128];
    std::strftime(buffer, sizeof(buffer), "%a, %d %b %Y %H:%M:%S GMT", tm_struct);

    return std::string(buffer);
}