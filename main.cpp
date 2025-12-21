#include "server_linux.hpp"

int main() {
    Server server(5600);
    server.run();
    return 0;
}
