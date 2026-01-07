/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cgi.cpp                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: zalaksya <zalaksya@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/06 11:49:34 by zalaksya          #+#    #+#             */
/*   Updated: 2026/01/07 10:37:26 by zalaksya         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "server_linux.hpp"

char **set_env()
{
    const char **env = { 
         
    }
    char *envp[] = {
    "GATEWAY_INTERFACE=CGI/1.1",
    "SERVER_PROTOCOL=HTTP/1.1",
    "REQUEST_METHOD=GET",
    "SCRIPT_NAME=/cgi-bin/test.cgi",
    "SCRIPT_FILENAME=/var/www/cgi-bin/test.cgi",
    "QUERY_STRING=name=bob",
    "SERVER_NAME=localhost",
    "SERVER_PORT=8080",
    "REMOTE_ADDR=127.0.0.1",
    "HTTP_USER_AGENT=curl/8.5.0",
    NULL
};

}

void cgi_file()
{
    pid_t pid = fork();
    if (pid == 0)
    {
        set_env();
        execve(  , envp);
    }     
}
