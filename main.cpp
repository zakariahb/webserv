// #include "server_linux.hpp"

// int main() {
//     Server server(5600);
//     server.run();
//     return 0;
// }



#include "iostream"

int main()
{
	std::string str("zakaria");

	str.erase(6, 2);
	std::cout << "str  : " << str << std::endl;
	return (0);

}