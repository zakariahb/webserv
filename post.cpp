#include "iostream"
#include "vector"
#include "sstream"
#include "fstream"

void parce_url_uncoded(std::vector<std::string> &body)
{

}
void parce_multipart(std::vector<std::string> &body, std::string &boundry)
{
    
}  
void parce_text(std::vector<std::string> &body)
{

}    


std::vector<std::string> group_body(std::vector<char> &body)
{
    std::string s;
    s.insert(s.end(), body.begin(), body.end());
    std::vector<std::string> vec;
    vec.push_back(s);
    return vec;
}

void post()
{
    std::vector<char> body = {'z','a','k','a','r','i','a'};
    std::vector<std::string> vec = group_body(body);
    std::string boundry;

    std::string  content;
    if (content == "application/x-www-form-urlencoded")
        parce_url_uncoded(vec);
    else if (content == "multipart/form-data")
        parce_multipart(vec, boundry);  
    else if (content == "text/plain")
        parce_text(vec);    
}

bool is_valid(std::string &line)
{

    return (true);
}
int main()
{

    std::string name = "filename";
    std::ifstream in(name.c_str());
    std::string line;
    std::string boundry = "--delimiter12345--";
    std::ofstream out;

    while(std::getline(in,line, '\n'))
    {
        std::cout << "line : [" << line << ']' << std::endl;
    }
    post();
    return (0);
}