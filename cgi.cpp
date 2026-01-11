/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   cgi.cpp                                            :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: zalaksya <zalaksya@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/01/06 11:49:34 by zalaksya          #+#    #+#             */
/*   Updated: 2026/01/11 15:34:25 by zalaksya         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "server_linux.hpp"

void ft_delete()
{
    // check the permision 
	// if file exist 
	// delete using std::remouve
	std::string  path = "/mnt/homes/zalaksya/webserv";
	struct stat info;
	if (stat(path.c_str(), &info) != 0)
	{
		
		std::cout << "resourse not found" << std::endl;
		return ;
	}
	info.
	// if (info.st_mode)
	// if ()
	// std::
	                                
}


#include "iostream"
std::string cgi_file()
{
    std::string j ;
	std::string path = "/login.cgi";
	char  *argv[] = { (char *)"/cgi-bin/login.cgi", NULL};
    char *envp[] = {
    (char *)"GATEWAY_INTERFACE=CGI/1.1",
    (char *)"SERVER_PROTOCOL=HTTP/1.1",
    (char *)"REQUEST_METHOD=GET",
    (char *)"SCRIPT_NAME=/cgi-bin/test.cgi",
    (char *)"SCRIPT_FILENAME=/var/www/cgi-bin/test.cgi",
    (char *)"QUERY_STRING=name=bob",
    (char *)"SERVER_NAME=localhost",
    (char *)"SERVER_PORT=8080",
    (char *)"REMOTE_ADDR=127.0.0.1",
    (char *)"HTTP_USER_AGENT=curl/8.5.0",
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
		close(in_fd[1]);
		if (!body.empty())
			write(in_fd[1], body.c_str(), body.length());
		int n = 0;
		
		std::string out;
		char buffer[1024];
		while((read(out_fd[0], &buffer, sizeof(buffer))) > 0)
			out.append(buffer);
		close(out_fd[0]);
		int status;
		
		waitpid(pid, &status, 0);
		return out;
	}
}
