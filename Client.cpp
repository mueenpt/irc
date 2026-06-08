#include "Client.hpp"

Client::Client()
    : fd(-1),
      password_ok(false),
      registered(false)
{
}

Client::Client(int fd)
    : fd(fd),
      password_ok(false),
      registered(false)
{
}

int Client::getFd() const
{
    return fd;
}

std::string Client::getNickname() const
{
    return nickname;
}

std::string Client::getUsername() const
{
    return username;
}

bool Client::isPasswordOk() const
{
    return password_ok;
}

bool Client::isRegistered() const
{
    return registered;
}

void Client::setNickname(const std::string &nickname)
{
    this->nickname = nickname;
}

void Client::setUsername(const std::string &username)
{
    this->username = username;
}

void Client::setPasswordOk(bool value)
{
    password_ok = value;
}

void Client::setRegistered(bool value)
{
    registered = value;
}