/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Response.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aessaadi <aessaadi@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/28 15:53:20 by aessaadi          #+#    #+#             */
/*   Updated: 2026/03/11 15:48:11 by aessaadi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include "Request.hpp"
#include <sys/stat.h>
#include <dirent.h>

class Request;
class Response {
  private:
    int status_code;
    std::string contentType;
    size_t contentLength;
    std::stringstream content;
    // std::map<int, std::string> status;
    Request &req;
    std::vector<char> &writeBuffer;
  public:
    Response(Request &req, std::vector<char> &writeBuffer);
    void serve();
    void serveGet(std::string &filePath, bool isDir);
    void servePost(std::string &filePath);
    void serveDelete(std::string &filePath);
    void serveHeader();
    void serveError();
    void serveStaticFile(std::string &filePath);
    void serveFolder(std::string &filePath);
    void setContentLength(std::string &path);
    std::string getContent() const;
    ~Response();
};

#endif