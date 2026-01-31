#include "iostream"
#include "vector"
#include "sstream"
#include "fstream"
#include "map"



void fill_map(std::map<std::string , std::string> &map, std::string &line, bool &eol)
{
    if (line.empty())
    {
        eol = true;
        return ;
    }
    
}
void parce_url_uncoded(std::ifstream &body)
{

}
void parce_multipart(std::ifstream &body, std::string &boundry)
{
    bool eol = false;
    std::map<std::string , std::string>;
    std::string end(boundry + "--");
    std::cout << "end : " << end << std::endl;
    std::string line;
    while(std::getline(body,line, '\n'))
    {
       if (line != boundry)
            fill_map(map);
    }
}  
void parce_text(std::ifstream &body)
{

}    




void post(std::ifstream &in)
{
    std::string boundry = "--delimiter12345--";

    std::string  content = "multipart/form-data";
    if (content == "application/x-www-form-urlencoded")
        parce_url_uncoded(in);
    else if (content == "multipart/form-data")
        parce_multipart(in, boundry);  
    else if (content == "text/plain")
        parce_text(in);    
}

bool is_valid(std::string &line)
{

    return (true);
}
int main()
{

    std::string name = "filename";
    std::ifstream in(name.c_str());
   
    post(in);
    return (0);
}