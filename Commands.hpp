#ifndef COMMANDS_HPP
#define COMMANDS_HPP

#include <string>

class Server;

class Commands
{
public:
    static void execute(Server &server, int fd, const std::string &line);
};

#endif