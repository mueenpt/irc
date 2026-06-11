#ifndef SERVER_HPP
#define SERVER_HPP

#include <string>
#include <vector>
#include <poll.h>
#include <map>

#include "Client.hpp"

class Server
{
private:
    int server_fd;

    int port;
    std::string password;

    std::vector<pollfd> poll_fds;
    std::map<int, Client> clients;

public:
    Server(int port, const std::string &password);
    ~Server();

    void setupSocket();
    void run();
    void handleCommand(int fd,const std::string &command);
    void checkRegistration(int fd);
    void sendMessage(int fd, const std::string &message);
    void removeClient(size_t index);
};

#endif