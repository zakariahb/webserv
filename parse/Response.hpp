/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Response.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aessaadi <aessaadi@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/28 15:53:20 by aessaadi          #+#    #+#             */
/*   Updated: 2026/03/30 12:08:49 by aessaadi         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */


#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include "../webserv.hpp"

class Response {
  private:
    int status_code;
    std::string contentType;
    size_t contentLength;
    Request &req;
    ClientContext& ctx;
    std::vector<char> &wbuff;
    bool getResponse;
  public:
    Response(Request &req, ClientContext& ctx, std::vector<char> &wbuff);
    bool validatePath();
    void serve();
    void serveGet(std::string &filePath, bool isDir);
    void servePost(std::string &filePath);
    void serveDelete(std::string &filePath);
    void serveHeader();
    void serveError();
    void serveStaticFile(std::string &filePath);
    void serveFolder(std::string &filePath);
    void setContentLength(std::string &path);
    void setContentLength();
    // std::string getContent() const;
    const ServerConfig &getConfig() const;
    ~Response();
};

#endif