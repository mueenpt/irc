#include "Command.hpp"

#include "CommandHandlers.hpp"
#include "Parser.hpp"
#include "Server.hpp"

#include <vector>

void Command::execute(Server &server, int fd, const std::string &line)
{
    std::string cleaned = Parser::trim(line);
    if (cleaned.empty())
        return;

    std::vector<std::string> tokens = Parser::splitSpaces(cleaned);
    if (tokens.empty())
        return;

    std::string command = Parser::toUpper(tokens[0]);

    if (command == "PASS") return handlePass(server, fd, cleaned);
    if (command == "NICK") return handleNick(server, fd, cleaned);
    if (command == "USER") return handleUser(server, fd, cleaned);
    if (command == "JOIN") return handleJoin(server, fd, cleaned);
    if (command == "PRIVMSG") return handlePrivmsg(server, fd, cleaned);
    if (command == "KICK") return handleKick(server, fd, cleaned);
    if (command == "INVITE") return handleInvite(server, fd, cleaned);
    if (command == "TOPIC") return handleTopic(server, fd, cleaned);
    if (command == "MODE") return handleMode(server, fd, cleaned);
    if (command == "PART") return handlePart(server, fd, cleaned);
    if (command == "QUIT") return handleQuit(server, fd, cleaned);

    server.sendMessage(fd, ":ircserv 421 " + command + " :Unknown command\r\n");
}
