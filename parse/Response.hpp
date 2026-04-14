/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Response.hpp                                       :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aessaadi <aessaadi@student.1337.ma>        +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/02/28 15:53:20 by aessaadi          #+#    #+#             */
/*   Updated: 2026/04/14 18:49:38 by aessaadi         ###   ########.fr       */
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
    std::string fileToServe;
    bool isDir;
    bool isCGI;
    std::ifstream* _fileStream;
    size_t _fileRemaining;
    std::string ext;
    std::map<std::string, std::string> additionalHeaders;
    std::string _additionalHeaders;
  public:
    Response(Request &req, ClientContext& ctx, std::vector<char> &wbuff);
    static std::map<int, std::string> statusPair();
    std::string buildPlainResponse();
    bool validatePath();
    void serve();
    void serveGet(std::string &filePath);
    void servePost(std::string &filePath);
    void serveDelete(std::string &filePath);
    void serveHeader();
    void serveResponseCGI(std::string &str);
    void serveError(const std::string &response);
    void serveStaticFile(std::string &filePath);
    void serveSessionExample(std::string &filePath);
    void serveCGI(std::string &filePath, std::string method);
    void serveFolder(std::string &filePath);
    void setContentLength(std::string &path);
    std::string getErrorPage();
    int getStatusCode() const;
    std::string getMimeType(const std::string& path);
    bool hasFilePending() const;
    void streamNextChunk();
    void deleteFile(const std::string &filePath);
    void deleteDirectory(const std::string &dirPath);
    bool isCgiFile(const std::string &filepath);
    std::string getCgiInterpreter();
    ~Response();
};




#endif