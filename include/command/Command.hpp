#ifndef COMMAND_HPP
#define COMMAND_HPP

#include <string>

class Server;

class Command
{
public:
    static void execute(Server &server, int fd, const std::string &line);
};

#endif