#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <string>

class Client
{
private:
    int fd;

    std::string nickname;
    std::string username;

    bool password_ok;
    bool registered;

public:
    Client();
    Client(int fd);

    int getFd() const;

    std::string getNickname() const;
    std::string getUsername() const;

    bool isPasswordOk() const;
    bool isRegistered() const;

    void setNickname(const std::string &nickname);
    void setUsername(const std::string &username);

    void setPasswordOk(bool value);
    void setRegistered(bool value);
};

#endif