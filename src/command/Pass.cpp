#include "CommandHandlers.hpp"
#include "CommandReplies.hpp"
#include "Parser.hpp"
#include "Server.hpp"

#include <iostream>

void handlePass(Server &server, int fd, const std::string &line)
{
    std::string pass = Parser::trim(line.substr(5));

    if (pass == server.getPassword())
    {
        server.getClient(fd)->setPasswordOk(true);
        server.sendMessage(fd, "Password accepted\r\n");
        server.checkRegistration(fd);
    }
    else
    {
        std::cout << "Wrong password" << std::endl;
        server.sendMessage(fd, ":ircserv 464 * :Password incorrect\r\n");
    }
}
