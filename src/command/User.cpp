#include "CommandHandlers.hpp"
#include "Parser.hpp"
#include "Server.hpp"

#include <sstream>
#include <iostream>

void handleUser(Server &server, int fd, const std::string &line)
{
    std::string userPart = line.substr(5);
    std::istringstream iss(userPart);
    std::string username, mode, unused, realname;

    iss >> username;
    if (username.empty())
    {
        server.sendMessage(fd, ":ircserv 461 USER :Not enough parameters\r\n");
        return;
    }

    iss >> mode >> unused;
    std::getline(iss, realname);
    size_t colonPos = realname.find(':');
    if (colonPos != std::string::npos)
        realname = realname.substr(colonPos + 1);
    while (!realname.empty() && (realname[0] == ' ' || realname[0] == '\t'))
        realname.erase(0, 1);

    server.getClient(fd)->setUsername(username);
    std::cout << "Username set to: " << username << std::endl;
    server.checkRegistration(fd);
}
