#include "Server.hpp"

#include <iostream>
#include <stdexcept>
#include <cstring>

#include <unistd.h>
#include <fcntl.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

Server::Server(int port, const std::string &password)
    : server_fd(-1),
      port(port),
      password(password)
{
}

Server::~Server()
{
    if (server_fd != -1)
        close(server_fd);
}

void Server::setupSocket()
{
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
        throw std::runtime_error("socket failed");

    int opt = 1;

    if (setsockopt(server_fd,
                   SOL_SOCKET,
                   SO_REUSEADDR,
                   &opt,
                   sizeof(opt)) < 0)
        throw std::runtime_error("setsockopt failed");

    sockaddr_in server_addr;

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_fd,
             (sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
        throw std::runtime_error("bind failed");

    if (listen(server_fd, SOMAXCONN) < 0)
        throw std::runtime_error("listen failed");

    if (fcntl(server_fd, F_SETFL, O_NONBLOCK) < 0)
        throw std::runtime_error("fcntl failed");

    std::cout << "Server listening on port "
              << port << std::endl;
}

void Server::run()
{
    pollfd server_poll;

    server_poll.fd = server_fd;
    server_poll.events = POLLIN;
    server_poll.revents = 0;

    poll_fds.push_back(server_poll);

    while (true)
{
    int ready = poll(&poll_fds[0],
                     poll_fds.size(),
                     -1);

    std::cout << "ready = "
              << ready
              << std::endl;

    if (ready < 0)
        throw std::runtime_error("poll failed");

    for (size_t i = 0; i < poll_fds.size(); i++)
    {
        std::cout << "fd = "
                  << poll_fds[i].fd
                  << " revents = "
                  << poll_fds[i].revents
                  << std::endl;

        if (!(poll_fds[i].revents & POLLIN))
            continue;

        if (poll_fds[i].fd == server_fd)
        {
            int client_fd = accept(server_fd,
                                   NULL,
                                   NULL);

            if (client_fd < 0)
                continue;

            if (fcntl(client_fd,
                      F_SETFL,
                      O_NONBLOCK) < 0)
            {
                close(client_fd);
                continue;
            }

            pollfd client_poll;

            client_poll.fd = client_fd;
            client_poll.events = POLLIN;
            client_poll.revents = 0;

            poll_fds.push_back(client_poll);

            clients[client_fd] = Client(client_fd);

            std::cout << "Client connected: "
                      << client_fd
                      << std::endl;
        }
        else
        {
            std::cout << "Reading from fd "
                      << poll_fds[i].fd
                      << std::endl;

            char buffer[1024];

            ssize_t bytes = recv(
                poll_fds[i].fd,
                buffer,
                sizeof(buffer) - 1,
                0);

            std::cout << "recv returned "
                      << bytes
                      << std::endl;

            if (bytes <= 0)
            {
                std::cout << "Client disconnected: "
                          << poll_fds[i].fd
                          << std::endl;

                removeClient(i);

                i--;

                continue;
            }

            buffer[bytes] = '\0';

            Client &client =
                clients[poll_fds[i].fd];

            client.appendBuffer(buffer);

            std::string &data =
                client.getBuffer();

            size_t pos;

            while ((pos = data.find('\n'))
                    != std::string::npos)
            {
                std::string command =
                    data.substr(0, pos);

                if (!command.empty() &&
                    command[command.size() - 1] == '\r')
                {
                    command.erase(command.size() - 1);
                }

                data.erase(0, pos + 1);

                handleCommand(
                    poll_fds[i].fd,
                    command);
            }

            std::cout << "Current buffer: "
                    << clients[poll_fds[i].fd].getBuffer()
                    << std::endl;
        }
    }
}
}

void Server::handleCommand(
    int fd,
    const std::string &command)
{
    std::cout << "Command received: ["
          << command
          << "]"
          << std::endl;
    if (command.find("PASS ") == 0)
    {
        std::string pass =
            command.substr(5);

        if (pass == password)
        {
            clients[fd].setPasswordOk(true);

            sendMessage(
                fd,
                "Password accepted\r\n");

            checkRegistration(fd);
        }
        else
        {
            std::cout
                << "Wrong password"
                << std::endl;
        }
    }
    else if (command.find("NICK ") == 0)
    {
        std::string nick =
            command.substr(5);

        clients[fd].setNickname(nick);

        std::cout
            << "Nickname set to: "
            << nick
            << std::endl;
        checkRegistration(fd);
    }
    else if (command.find("USER ") == 0)
    {
        std::string user =
            command.substr(5);

        clients[fd].setUsername(user);

        std::cout
            << "Username set to: "
            << user
            << std::endl;
        checkRegistration(fd);
    }
}

void Server::checkRegistration(int fd)
{
    Client &client = clients[fd];

    if (client.isRegistered())
        return;

    if (client.isPasswordOk()
        && !client.getNickname().empty()
        && !client.getUsername().empty())
    {
        client.setRegistered(true);

        std::cout
            << "Client "
            << fd
            << " registered!"
            << std::endl;
    }
}

void Server::sendMessage(
    int fd,
    const std::string &message)
{
    send(
        fd,
        message.c_str(),
        message.size(),
        0);
}

void Server::removeClient(size_t index)
{
    int fd = poll_fds[index].fd;

    std::cout
        << "Client disconnected: "
        << fd
        << std::endl;

    close(fd);

    clients.erase(fd);

    poll_fds.erase(
        poll_fds.begin() + index);
}