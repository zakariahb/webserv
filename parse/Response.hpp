/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Response.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aessaadi <aessaadi@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/28 15:53:20 by aessaadi          #+#    #+#             */
/*   Updated: 2026/03/15 23:50:43 by aessaadi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include "Request.hpp"
#include <sys/stat.h>
#include <dirent.h>
#include "../webserv.hpp"

class Request;
class Response {
  private:
    std::vector<ServerConfig> config;
    int status_code;
    std::string contentType;
    size_t contentLength;
    // std::map<int, std::string> status;
    Request &req;
    std::vector<char> &writeBuffer;
  public:
    Response(Request &req, std::vector<char> &writeBuffer, const std::vector<ServerConfig> &configs);
    void serve();
    void serveGet(std::string &filePath, bool isDir);
    void servePost(std::string &filePath);
    void serveDelete(std::string &filePath);
    void serveHeader();
    void serveError();
    void serveStaticFile(std::string &filePath);
    void serveFolder(std::string &filePath);
    void setContentLength(std::string &path);
    // std::string getContent() const;
    const ServerConfig &getConfig() const;
    ~Response();
};

#endif