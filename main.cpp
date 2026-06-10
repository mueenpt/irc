#include "Server.hpp"

#include <iostream>
#include <cstdlib>

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        std::cerr
            << "Usage: ./ircserv <port> <password>"
            << std::endl;
        return (1);
    }

    try
    {
        int port = std::atoi(argv[1]);

        std::string password = argv[2];

        Server server(port, password);

        server.setupSocket();
        server.run();
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << std::endl;
        return (1);
    }

    return (0);
}