#include "Server.hpp"

#include <iostream>
#include <stdexcept>
#include <cstring>

#include <unistd.h>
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

void Server::setup_socket()
{
    server_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (server_fd < 0)
        throw std::runtime_error("Failed to create socket");

    int opt = 1;

    if (setsockopt(server_fd,
                   SOL_SOCKET,
                   SO_REUSEADDR,
                   &opt,
                   sizeof(opt)) < 0)
    {
        throw std::runtime_error("Failed to set socket options");
    }

    sockaddr_in server_addr;

    memset(&server_addr, 0, sizeof(server_addr));

    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_fd,
             (sockaddr *)&server_addr,
             sizeof(server_addr)) < 0)
    {
        throw std::runtime_error("Failed to bind socket");
    }

    if (listen(server_fd, SOMAXCONN) < 0)
    {
        throw std::runtime_error("Failed to listen");
    }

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

        if (ready < 0)
            throw std::runtime_error("poll failed");

        for (size_t i = 0; i < poll_fds.size(); i++)
        {
            if (poll_fds[i].revents & POLLIN)
            {
                if (poll_fds[i].fd == server_fd)
                {
                    int client_fd = accept(server_fd, NULL, NULL);

                    if (client_fd < 0)
                    {
                        std::cerr << "accept failed"
                                  << std::endl;
                        continue;
                    }

                    std::cout << "Client connected: "
                              << client_fd
                              << std::endl;

                    pollfd client_poll;

                    client_poll.fd = client_fd;
                    client_poll.events = POLLIN;
                    client_poll.revents = 0;

                    poll_fds.push_back(client_poll);
                    clients[client_fd] = Client(client_fd);
                    std::cout << "Client object created for fd "
                              << client_fd
                              << std::endl;
                }
                else
                {
                    char buffer[1024];

                    ssize_t bytes = recv(
                        poll_fds[i].fd,
                        buffer,
                        sizeof(buffer) - 1,
                        0);

                    if (bytes <= 0)
                    {
                        std::cout << "Client disconnected: "
                                  << poll_fds[i].fd
                                  << std::endl;

                        close(poll_fds[i].fd);
                        clients.erase(poll_fds[i].fd);

                        poll_fds.erase(
                            poll_fds.begin() + i);

                        i--;

                        continue;
                    }

                    buffer[bytes] = '\0';

                    std::string message(buffer);

                    handleCommand(poll_fds[i].fd, message);
                }
            }
        }
    }
}

void Server::handleCommand(int fd,const std::string &message)
{
    (void)fd;
    if (message.find("PASS ") == 0)
    {
        std::string pass =
            message.substr(5);

        if (!pass.empty() &&
            pass[pass.size() - 1] == '\n')
            pass.erase(pass.size() - 1);

        if (!pass.empty() &&
            pass[pass.size() - 1] == '\r')
            pass.erase(pass.size() - 1);

        if (pass == password)
        {
            clients[fd].setPasswordOk(true);

            std::string reply =
                "Password accepted\r\n";

            send(fd,
                reply.c_str(),
                reply.size(),
                0);
        }
        else
        {
            std::string reply =
                "Wrong password\r\n";

            send(fd,
                reply.c_str(),
                reply.size(),
                0);
        }
    }
}

