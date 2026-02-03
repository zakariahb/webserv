#include "iostream"
#include "vector"
#include "sstream"
#include "fstream"
#include "map"

class Client
{
    public:
    std::map<std::string, std::string> map;
    std::vector<std::ofstream> files;
};


void fill_map(std::map<std::string, std::string> &map,
    std::string &line, bool &eol, std::string &value)
{
    if (line.empty())
    {
        if (eol)
            value += '\n';
        eol = true;
        return;
    }
    if (eol)
    {
        value += line;
        value += '\n';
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
        first = str.substr(1, str.find('=') - 1);
        second = str.substr(str.find('=') + 2 ,  (str.find_last_of('"') -  str.find('=')) - 2);
        map.insert(std::make_pair(first, second));
    }
}
void parce_url_uncoded(std::ifstream &body)
{
    Client client;
    std::string    line;
    while (std::getline(body, line , '&'))
    {
        std::string first = line.substr(0, line.find('='));
        std::string second = line.substr(line.find('=') + 1, line.length() - line.find('=') - 1);
        client.map.insert(std::make_pair(first, second));
    }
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
                file << value;
                file.close();
                client.files.push_back(file);
            }
            else if(it == map.end())
            {
                it = map.find("name");
                if (it == map.end())
                    break;
                std::string second = value ;
                std::string first = (*it).second;
                client.map.insert(std::make_pair(first, second));
                it = client.map.begin();
                for (; it != client.map.end(); it++)
                {
                    std::cout << "map.first : [" <<  (*it).first  << ']' << std::endl;
                    std::cout << "map.second : [" <<  (*it).second  << ']' << std::endl;
                }
            }
            value.clear();
            map.clear();
        }
        else if (line == end)
            break;
    }
   
}

std::string generatename()
{
    time_t timestamp = time(NULL);
    struct tm datetime = *localtime(&timestamp);
    std::string name (std::to_string(datetime.tm_hour) 
    + ':' + std::to_string(datetime.tm_min) 
    + ':' + std::to_string(datetime.tm_sec));
    return name;
}
void parce_text(std::ifstream &body)
{
    Client client;

    std::string line;
    std::string value;
    while (std::getline(body, line, '\n'))
        value += line += '\n';
    std::string name = generatename();
    std::ofstream file(name.c_str());
    file << value;
    file.close();
    client.files.push_back(file);
}

void post(std::ifstream &in)
{
    std::string boundry = "--delimiter12345";

    std::string content = "text/plain";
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