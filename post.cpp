// #include "iostream"
// #include "vector"
// #include "sstream"
// #include "fstream"
// #include "map"

// class client
// {
//     std::map<std::string, std::string> map;
// };


// void fill_map(std::map<std::string, std::string> &map, std::string &line, bool &eol)
// {
//     if (line.empty())
//     {
//         eol = true;
//         return;
//     }
//     if (eol)
//     {
//         // std::cout << "ziko\n";
//         eol = false;
//         std::string value = line;
//         return ;
//     }
//     std::stringstream ss(line);
//     getline(ss, line, ';');
//     std::string first;
//     //  = line.substr(0, line.find(':'));
//     std::string second ;
//     // = line.substr(line.find(':') + 2, line.length() - (line.find(':')));

//     while (getline(ss, line, ';'))
//     {
//         std::cout << "line : " << line << "\n";
//         second = line.substr(line.find('=')   line.length() - (line.find_last_of('"')));
//         std::cout << "zakaria :" << line << std::endl;
//         break;
//     }
//     map.insert(std::make_pair(first, second));
//     std::map<std::string , std::string>::iterator it = map.begin();
//     std::cout << "map.first : [" <<  (*it).first  << ']' << std::endl;
//     std::cout << "map.second : [" <<  (*it).second  << ']' << std::endl;
//     std::cout << "\n\n\n";
// }
// void parce_url_uncoded(std::ifstream &body)
// {
// }
// void parce_multipart(std::ifstream &body, std::string &boundry)
// {
//     bool eol = false;
//     std::map<std::string, std::string> map;
//     std::string end(boundry + "--");
//     std::string line;
//     while (std::getline(body, line, '\n'))
//     {
//         if (line != boundry && line != end)
//             fill_map(map, line, eol);
//         // if (line == boundry)
//         //     ft_exute(map, value);
//         else if (line == end)
//             break;
//     }
// }
// void parce_text(std::ifstream &body)
// {
// }

// void post(std::ifstream &in)
// {
//     std::string boundry = "--delimiter12345";

//     std::string content = "multipart/form-data";
//     if (content == "application/x-www-form-urlencoded")
//         parce_url_uncoded(in);
//     else if (content == "multipart/form-data")
//         parce_multipart(in, boundry);
//     else if (content == "text/plain")
//         parce_text(in);
// }

// int main()
// {

//     std::string name = "filename";
//     std::ifstream in(name.c_str());

//     post(in);
//     return (0);
// }




#include "iostream"
#include "vector"
#include "sstream"
#include "fstream"
#include "map"

class Client
{
    public:
    std::map<std::string, std::string> map;
};


void fill_map(std::map<std::string, std::string> &map,
    std::string &line, bool &eol, std::string &value)
{

    if (line.empty())
    {
        eol = true;
        return;
    }
    if (eol)
    {
        // eol = false;
        value += line;
        return ;
    }
    std::stringstream ss(line);
    std::string str;
    getline(ss, str, ';');
    std::string first = str.substr(0, str.find(':'));
    std::string second = str.substr(str.find(':') + 2, str.length() - (str.find(':')));
    map.insert(std::make_pair(first, second));
    while (getline(ss, str, ';'))
    {
        // std::cout << "res : " << str.find_last_of('"') -  str.find('=') << std::endl;
        first = str.substr(1, str.find('=') - 1);
        second = str.substr(str.find('=') + 2 ,  (str.find_last_of('"') -  str.find('=')) - 2);
        // std::cout << "second :" << second << std::endl;
        map.insert(std::make_pair(first, second));
    }
    // map.insert(std::make_pair(first, second));
    // std::map<std::string , std::string>::iterator it = map.begin();
    // std::cout << "map.first : [" <<  (*it).first  << ']' << std::endl;
    // std::cout << "map.second : [" <<  (*it).second  << ']' << std::endl;
    // std::cout << "\n\n\n";


}
void parce_url_uncoded(std::ifstream &body)
{
}

void ft_excute()
{
}
void parce_multipart(std::ifstream &body, std::string &boundry)
{
    Client client;
    bool eol = false;
    std::map<std::string, std::string> map;
    std::string end(boundry + "--");
    std::string line;
    std::string value;
    std::getline(body, line, '\n');
    while (std::getline(body, line, '\n'))
    {
        if (line != boundry && line != end)
            fill_map(map, line, eol, value);
        if (line == boundry || line == end)
        {
            eol = false;
            std::map<std::string, std::string>::iterator it = map.find("filename");
            if (it != map.end())
            {
                std::ofstream file((*it).second);
                if (file.fail())
                file << value;
                std::string k;

                std::getline(file, k , '\n'); 
                std::cout << "k : " << k << std::endl;
                file.close();
            }
            else if(it == map.end())
            {
                it = map.find("name");
                std::string second = value ;
                std::string first = (*it).second;
                client.map.insert(std::make_pair(first, second));
            }



            // here where i have to executr every part alone
            // and after that generat the response 
            it = map.begin();
            for (; it != map.end(); it++)
            {
            
                std::cout << "map.first : [" <<  (*it).first  << ']' << std::endl;
                std::cout << "map.second : [" <<  (*it).second  << ']' << std::endl;
            }
            std::cout << "value : [" << value << ']' << std::endl;
            value.clear();
            map.clear();
        }
        else if (line == end)
            break;
    }
   
}
void parce_text(std::ifstream &body)
{
}

void post(std::ifstream &in)
{
    std::string boundry = "--delimiter12345";

    std::string content = "multipart/form-data";
    if (content == "application/x-www-form-urlencoded")
        parce_url_uncoded(in);
    else if (content == "multipart/form-data")
        parce_multipart(in, boundry);
    else if (content == "text/plain")
        parce_text(in);
}

int main()
{

    std::string name = "filename";
    std::ifstream in(name.c_str());

    post(in);
    return (0);
}