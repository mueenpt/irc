#include "Commands.hpp"

#include "Server.hpp"
#include "Channel.hpp"
#include "Client.hpp"

#include <sstream>
#include <vector>
#include <map>
#include <set>
#include <cstdlib>
#include <cctype>

namespace
{
    std::string trim(const std::string &s)
    {
        size_t start = 0;
        while (start < s.size() && (s[start] == ' ' || s[start] == '\t'))
            ++start;

        size_t end = s.size();
        while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t'))
            --end;

        return s.substr(start, end - start);
    }

    std::vector<std::string> splitSpaces(const std::string &s)
    {
        std::vector<std::string> out;
        std::istringstream iss(s);
        std::string token;
        while (iss >> token)
            out.push_back(token);
        return out;
    }

    std::string toUpper(std::string s)
    {
        for (size_t i = 0; i < s.size(); ++i)
            s[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[i])));
        return s;
    }

    std::string takeTrailingMessage(const std::string &line)
    {
        size_t colon = line.find(" :");
        if (colon == std::string::npos)
            return "";
        return line.substr(colon + 2);
    }

    bool isValidChannelName(const std::string &name)
    {
        return !name.empty() && name[0] == '#';
    }

    void sendNotRegistered(Server &server, int fd)
    {
        server.sendMessage(fd, ":ircserv 451 * :You have not registered\r\n");
    }

    void sendNoSuchChannel(Server &server, int fd, const std::string &channel)
    {
        server.sendMessage(fd, ":ircserv 403 " + channel + " :No such channel\r\n");
    }

    void sendNeedMoreParams(Server &server, int fd, const std::string &cmd)
    {
        server.sendMessage(fd, ":ircserv 461 " + cmd + " :Not enough parameters\r\n");
    }

    void sendNotOnChannel(Server &server, int fd, const std::string &channel)
    {
        server.sendMessage(fd, ":ircserv 442 " + channel + " :You're not on that channel\r\n");
    }

    void sendChanOpPrivNeeded(Server &server, int fd, const std::string &channel)
    {
        server.sendMessage(fd, ":ircserv 482 " + channel + " :You're not channel operator\r\n");
    }

    void sendNoSuchNick(Server &server, int fd, const std::string &nick)
    {
        server.sendMessage(fd, ":ircserv 401 " + nick + " :No such nick\r\n");
    }

    void handleJoin(Server &server, int fd, const std::string &line)
    {
        std::vector<std::string> tokens = splitSpaces(line);
        if (tokens.size() < 2)
        {
            sendNeedMoreParams(server, fd, "JOIN");
            return;
        }

        std::string channelName = tokens[1];
        std::string providedKey;
        if (tokens.size() >= 3)
            providedKey = tokens[2];

        if (!isValidChannelName(channelName))
        {
            server.sendMessage(fd, ":ircserv 476 " + channelName + " :Bad Channel Mask\r\n");
            return;
        }

        std::map<std::string, Channel> &channels = server.getChannels();
        std::map<std::string, Channel>::iterator it = channels.find(channelName);

        if (it == channels.end())
        {
            channels[channelName] = Channel(channelName);
            it = channels.find(channelName);
            it->second.addOperator(fd);
        }

        Channel &channel = it->second;

        if (channel.hasMember(fd))
            return;

        if (channel.isInviteOnly() && !channel.isInvited(fd))
        {
            server.sendMessage(fd, ":ircserv 473 " + channelName + " :Cannot join channel (+i)\r\n");
            return;
        }

        if (channel.hasKey() && channel.getKey() != providedKey)
        {
            server.sendMessage(fd, ":ircserv 475 " + channelName + " :Cannot join channel (+k)\r\n");
            return;
        }

        if (channel.hasUserLimit() && channel.memberCount() >= static_cast<size_t>(channel.getUserLimit()))
        {
            server.sendMessage(fd, ":ircserv 471 " + channelName + " :Cannot join channel (+l)\r\n");
            return;
        }

        channel.addMember(fd);
        channel.revokeInvite(fd);

        std::string prefix = server.makePrefix(fd);
        std::string joinMsg = ":" + prefix + " JOIN " + channelName + "\r\n";
        server.broadcastToChannel(channelName, joinMsg, -1);

        if (!channel.getTopic().empty())
            server.sendMessage(fd, ":ircserv 332 " + server.getNickname(fd) + " " + channelName + " :" + channel.getTopic() + "\r\n");
        else
            server.sendMessage(fd, ":ircserv 331 " + server.getNickname(fd) + " " + channelName + " :No topic is set\r\n");
    }

    void handlePrivmsg(Server &server, int fd, const std::string &line)
    {
        std::vector<std::string> tokens = splitSpaces(line);
        if (tokens.size() < 2)
        {
            sendNeedMoreParams(server, fd, "PRIVMSG");
            return;
        }

        std::string target = tokens[1];
        std::string message = takeTrailingMessage(line);

        if (message.empty())
        {
            server.sendMessage(fd, ":ircserv 412 :No text to send\r\n");
            return;
        }

        std::string prefix = ":" + server.makePrefix(fd) + " PRIVMSG " + target + " :" + message + "\r\n";

        if (!target.empty() && target[0] == '#')
        {
            Channel *channel = server.findChannel(target);
            if (!channel)
            {
                sendNoSuchChannel(server, fd, target);
                return;
            }
            if (!channel->hasMember(fd))
            {
                sendNotOnChannel(server, fd, target);
                return;
            }

            server.broadcastToChannel(target, prefix, fd);
            return;
        }

        int targetFd = server.getFdByNickname(target);
        if (targetFd < 0)
        {
            sendNoSuchNick(server, fd, target);
            return;
        }

        server.sendMessage(targetFd, prefix);
    }

    void handleKick(Server &server, int fd, const std::string &line)
    {
        std::vector<std::string> tokens = splitSpaces(line);
        if (tokens.size() < 3)
        {
            sendNeedMoreParams(server, fd, "KICK");
            return;
        }

        std::string channelName = tokens[1];
        std::string targetNick = tokens[2];
        std::string reason = takeTrailingMessage(line);
        if (reason.empty())
            reason = "Kicked";

        Channel *channel = server.findChannel(channelName);
        if (!channel)
        {
            sendNoSuchChannel(server, fd, channelName);
            return;
        }
        if (!channel->hasMember(fd))
        {
            sendNotOnChannel(server, fd, channelName);
            return;
        }
        if (!channel->isOperator(fd))
        {
            sendChanOpPrivNeeded(server, fd, channelName);
            return;
        }

        int targetFd = server.getFdByNickname(targetNick);
        if (targetFd < 0)
        {
            sendNoSuchNick(server, fd, targetNick);
            return;
        }

        if (!channel->hasMember(targetFd))
        {
            server.sendMessage(fd, ":ircserv 441 " + targetNick + " " + channelName + " :They aren't on that channel\r\n");
            return;
        }

        std::string msg = ":" + server.makePrefix(fd) + " KICK " + channelName + " " + targetNick + " :" + reason + "\r\n";
        server.broadcastToChannel(channelName, msg, -1);

        channel->removeMember(targetFd);
        if (channel->empty())
            server.eraseChannel(channelName);
    }

    void handleInvite(Server &server, int fd, const std::string &line)
    {
        std::vector<std::string> tokens = splitSpaces(line);
        if (tokens.size() < 3)
        {
            sendNeedMoreParams(server, fd, "INVITE");
            return;
        }

        std::string targetNick = tokens[1];
        std::string channelName = tokens[2];

        Channel *channel = server.findChannel(channelName);
        if (!channel)
        {
            sendNoSuchChannel(server, fd, channelName);
            return;
        }
        if (!channel->hasMember(fd))
        {
            sendNotOnChannel(server, fd, channelName);
            return;
        }
        if (channel->isInviteOnly() && !channel->isOperator(fd))
        {
            sendChanOpPrivNeeded(server, fd, channelName);
            return;
        }

        int targetFd = server.getFdByNickname(targetNick);
        if (targetFd < 0)
        {
            sendNoSuchNick(server, fd, targetNick);
            return;
        }

        if (channel->hasMember(targetFd))
        {
            server.sendMessage(fd, ":ircserv 443 " + targetNick + " " + channelName + " :is already on channel\r\n");
            return;
        }

        channel->invite(targetFd);

        server.sendMessage(fd, ":ircserv 341 " + server.getNickname(fd) + " " + targetNick + " " + channelName + "\r\n");
        server.sendMessage(targetFd, ":" + server.makePrefix(fd) + " INVITE " + targetNick + " :" + channelName + "\r\n");
    }

    void handleTopic(Server &server, int fd, const std::string &line)
    {
        std::vector<std::string> tokens = splitSpaces(line);
        if (tokens.size() < 2)
        {
            sendNeedMoreParams(server, fd, "TOPIC");
            return;
        }

        std::string channelName = tokens[1];
        Channel *channel = server.findChannel(channelName);
        if (!channel)
        {
            sendNoSuchChannel(server, fd, channelName);
            return;
        }
        if (!channel->hasMember(fd))
        {
            sendNotOnChannel(server, fd, channelName);
            return;
        }

        size_t topicPos = line.find(" :");
        if (topicPos == std::string::npos)
        {
            if (channel->getTopic().empty())
                server.sendMessage(fd, ":ircserv 331 " + server.getNickname(fd) + " " + channelName + " :No topic is set\r\n");
            else
                server.sendMessage(fd, ":ircserv 332 " + server.getNickname(fd) + " " + channelName + " :" + channel->getTopic() + "\r\n");
            return;
        }

        if (channel->isTopicRestricted() && !channel->isOperator(fd))
        {
            sendChanOpPrivNeeded(server, fd, channelName);
            return;
        }

        std::string newTopic = line.substr(topicPos + 2);
        channel->setTopic(newTopic);

        std::string msg = ":" + server.makePrefix(fd) + " TOPIC " + channelName + " :" + newTopic + "\r\n";
        server.broadcastToChannel(channelName, msg, -1);
    }

    void handleMode(Server &server, int fd, const std::string &line)
    {
        std::vector<std::string> tokens = splitSpaces(line);
        if (tokens.size() < 2)
        {
            sendNeedMoreParams(server, fd, "MODE");
            return;
        }

        std::string channelName = tokens[1];
        Channel *channel = server.findChannel(channelName);
        if (!channel)
        {
            sendNoSuchChannel(server, fd, channelName);
            return;
        }

        if (tokens.size() == 2)
        {
            std::string modes = "+";
            if (channel->isInviteOnly())
                modes += "i";
            if (channel->isTopicRestricted())
                modes += "t";
            if (channel->hasKey())
                modes += "k";
            if (channel->hasUserLimit())
                modes += "l";

            server.sendMessage(fd, ":ircserv 324 " + server.getNickname(fd) + " " + channelName + " " + modes + "\r\n");
            return;
        }

        if (!channel->hasMember(fd))
        {
            sendNotOnChannel(server, fd, channelName);
            return;
        }

        if (!channel->isOperator(fd))
        {
            sendChanOpPrivNeeded(server, fd, channelName);
            return;
        }

        std::string modeString = tokens[2];
        bool adding = true;
        size_t paramIndex = 3;

        for (size_t i = 0; i < modeString.size(); ++i)
        {
            char m = modeString[i];
            if (m == '+')
            {
                adding = true;
                continue;
            }
            if (m == '-')
            {
                adding = false;
                continue;
            }

            if (m == 'i')
            {
                channel->setInviteOnly(adding);
            }
            else if (m == 't')
            {
                channel->setTopicRestricted(adding);
            }
            else if (m == 'k')
            {
                if (adding)
                {
                    if (paramIndex >= tokens.size())
                    {
                        sendNeedMoreParams(server, fd, "MODE");
                        return;
                    }
                    channel->setKey(tokens[paramIndex++]);
                }
                else
                {
                    channel->clearKey();
                }
            }
            else if (m == 'o')
            {
                if (paramIndex >= tokens.size())
                {
                    sendNeedMoreParams(server, fd, "MODE");
                    return;
                }
                std::string nick = tokens[paramIndex++];
                int targetFd = server.getFdByNickname(nick);
                if (targetFd < 0 || !channel->hasMember(targetFd))
                {
                    server.sendMessage(fd, ":ircserv 441 " + nick + " " + channelName + " :They aren't on that channel\r\n");
                    return;
                }
                if (adding)
                    channel->addOperator(targetFd);
                else
                    channel->removeOperator(targetFd);
            }
            else if (m == 'l')
            {
                if (adding)
                {
                    if (paramIndex >= tokens.size())
                    {
                        sendNeedMoreParams(server, fd, "MODE");
                        return;
                    }
                    int limit = std::atoi(tokens[paramIndex++].c_str());
                    if (limit <= 0)
                    {
                        server.sendMessage(fd, ":ircserv 696 " + channelName + " l :Invalid limit\r\n");
                        return;
                    }
                    channel->setUserLimit(limit);
                }
                else
                {
                    channel->clearUserLimit();
                }
            }
            else
            {
                server.sendMessage(fd, ":ircserv 472 " + std::string(1, m) + " :is unknown mode char to me\r\n");
                return;
            }
        }

        std::string announce = ":" + server.makePrefix(fd) + " MODE " + channelName + " " + modeString;
        for (size_t p = 3; p < tokens.size(); ++p)
            announce += " " + tokens[p];
        announce += "\r\n";

        server.broadcastToChannel(channelName, announce, -1);
    }
}

void Commands::execute(Server &server, int fd, const std::string &line)
{
    std::string cleaned = trim(line);
    if (cleaned.empty())
        return;

    Client *client = server.getClient(fd);
    if (!client)
        return;

    std::vector<std::string> tokens = splitSpaces(cleaned);
    if (tokens.empty())
        return;

    std::string command = toUpper(tokens[0]);

    if (command == "JOIN")
    {
        if (!client->isRegistered())
            return sendNotRegistered(server, fd);
        return handleJoin(server, fd, cleaned);
    }
    if (command == "PRIVMSG")
    {
        if (!client->isRegistered())
            return sendNotRegistered(server, fd);
        return handlePrivmsg(server, fd, cleaned);
    }
    if (command == "KICK")
    {
        if (!client->isRegistered())
            return sendNotRegistered(server, fd);
        return handleKick(server, fd, cleaned);
    }
    if (command == "INVITE")
    {
        if (!client->isRegistered())
            return sendNotRegistered(server, fd);
        return handleInvite(server, fd, cleaned);
    }
    if (command == "TOPIC")
    {
        if (!client->isRegistered())
            return sendNotRegistered(server, fd);
        return handleTopic(server, fd, cleaned);
    }
    if (command == "MODE")
    {
        if (!client->isRegistered())
            return sendNotRegistered(server, fd);
        return handleMode(server, fd, cleaned);
    }

    server.sendMessage(fd, ":ircserv 421 " + command + " :Unknown command\r\n");
}
