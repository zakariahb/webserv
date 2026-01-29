#include "iostream"
#include "vector"
void parce_url_uncoded(std::vector<std::string> &body)
{

}
void parce_multipart(std::vector<std::string> &body, std::string &boundry)
{
    (void)body;
    std::string line;
    std::stringstream ss;
    
    ss = line;
    // while(std::getline(ss, line, boundry))
    //     std::cout << "line : " << line << std::endl;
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

int main()
{
    post();
    return (0);
}