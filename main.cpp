#include "sys/wait.h"
#include "iostream"
#include <unistd.h>
#include "iostream"

#include "vector"



//#include <fcntl.h>
//
//fcntl(pipefd[0], F_SETFL, O_NONBLOCK);
//fcntl(pipefd[1], F_SETFL, O_NONBLOCK);
//
int main()
{
    // "abcd" \n
    // {'a','b', 'k'}
    // // cgi_file();
    // std::string val = "delimiter12345";

    char * c++ p = {'Z','A','K','A','R','I','A'};

    std::string s("zakaria");
    std::vector<char> v(s.begin(), s.end()); 
    std::string s2("-----");
    std::string cc(p);
    v.insert(v.end(), s2.begin(), s2.end());
    for (size_t i = 0; i < v.size(); ++i)
        std::cout << v[i];
    return 0;
}










