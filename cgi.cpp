/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cgi.cpp                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: zalaksya <zalaksya@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/06 11:49:34 by zalaksya          #+#    #+#             */
/*   Updated: 2026/01/09 17:26:53 by zalaksya         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "server_linux.hpp"

// void delete()
// {
    
// }


// char **set_env()
// {
    

// return envp;

// }

#include "iostream"
void cgi_file()
{
    std::string j ;
	std::string path = "/login.cgi";
	char  *argv[] = { "/cgi-bin/login.cgi", NULL};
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
    int in_fd[2];
    int out_fd[2];
	pipe(in_fd);
	pipe(out_fd);
    pid_t pid = fork();
	if (pid == 0)
    {
		dup2(in_fd[0], STDIN_FILENO);		
		dup2(out_fd[1], STDOUT_FILENO);
		close (in_fd[1]);
		close (out_fd[0]);		
        execve(path.c_str(), argv , envp);
		exit(1);
    }
	else
	{
		close(in_fd[0]);
		close(out_fd[1]);

		std::string body;
		
		int n = 0;
		while((n = read(in_fd[0])))
		
		
	}
	wait(&pid);     
}
