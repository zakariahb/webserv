// #include "server_linux.hpp"

// int main() {
//     Server server(5600);
//     server.run();
//     return 0;
// }


#include "iostream"
#include <unistd.h>
#include "iostream"
// std::string cgi_file()
// {
//     std::string j ;
// 	std::string path = "/mnt/homes/zalaksya/webserv/file.py";
// 	char  *argv[] = { (char *)"/file.py", NULL};
//     char *envp[] = {
//     (char *)"GATEWAY_INTERFACE=CGI/1.1",
//     (char *)"SERVER_PROTOCOL=HTTP/1.1",
//     (char *)"REQUEST_METHOD=GET",
//     (char *)"SCRIPT_NAME=/cgi-bin/test.cgi",
//     (char *)"SCRIPT_FILENAME=/var/www/cgi-bin/test.cgi",
//     (char *)"QUERY_STRING=name=bob",
//     (char *)"SERVER_NAME=localhost",
//     (char *)"SERVER_PORT=8080",
//     (char *)"REMOTE_ADDR=127.0.0.1",
//     (char *)"HTTP_USER_AGENT=curl/8.5.0",
//     NULL
// };
//     int in_fd[2];
//     int out_fd[2];
// 	pipe(in_fd);
// 	pipe(out_fd);
//     pid_t pid = fork();
// 	// std::cout << "zakaria0\n";
// 	if (pid == 0)
//     {
// 		// std::cout << "zakaria1\n";
// 		dup2(in_fd[0], STDIN_FILENO);		
// 		dup2(out_fd[1], STDOUT_FILENO);
// 		close (in_fd[1]);
// 		close (out_fd[0]);
// 		execve(path.c_str(), argv , envp);
// 		exit(1);
//     }
// 	else
// 	{
// 		// std::cout << "zakaria2\n";
// 		close(in_fd[0]);
// 		close(out_fd[1]);

// 		std::string body;
// 		close(in_fd[1]);
// 		if (!body.empty())
// 			write(in_fd[1], body.c_str(), body.length());
		
// 		std::string out;
// 		char buffer[1024];
// 		while((read(out_fd[0], &buffer, sizeof(buffer))) > 0)
// 			out.append(buffer);
// 		close(out_fd[0]);
// 		int status;
		
// 		waitpid(pid, &status, 0);
// 		std::cout <<   "cgi : " << out << std::endl;
// 		return out;
// 	}
// 	// std::cout << "zakaria3\n";
// }


//ARGS 

//c++
//file
//-o
//file



//path


//user/bin/c++ 

#include <unistd.h>
#include <iostream>

extern char **environ;

#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

extern char **environ;

#include <unistd.h>
#include <sys/wait.h>
#include <stdio.h>

extern char **environ;

int main(void)
{
    pid_t pid;

    /* ---------- Compile ---------- */
    pid = fork();
    if (pid == 0) {
        char *compile_args[] = {
            (char *)"c++",
            (char *)"file.cpp",
            (char *)"-o",
            (char *)"file",
            NULL
        };
        execve("/usr/bin/c++", compile_args, environ);
        perror("execve compile");
        return 1;
    }

    wait(NULL);  // wait for compilation to finish

    /* ---------- Execute ---------- */
    pid = fork();
    if (pid == 0) {
        char *run_args[] = {
            (char *)"./file",
            NULL
        };
        execve("./file", run_args, environ);
        perror("execve run");
        return 1;
    }

    wait(NULL);  // wait for program to finish

    return 0;
}

