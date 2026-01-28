#include "iostream"

void parce_url_uncoded(std::vector<char> &body)
{

}
void parce_multipart(std::vector<char> &body)
{

}  
void parce_text(std::vector<char> &body)
{

}    

void post()
{
    std::vector<char> body;
    std::string  content;
    if (content = "application/x-www-form-urlencoded")
        parce_url_uncoded(body);
    else if (content = "multipart/form-data")
        parce_multipart(body);  
    else if (content = "text/plain")
        parce_text(body);    
}