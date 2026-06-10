#ifndef CLIENT_HPP
#define CLIENT_HPP
#include <string>

class Client
{
private:
    int fd;

    std::string buffer;
    bool password_ok;
    std::string nickname;
public:
    Client();
    Client(int fd);

    int getFd() const;
    std::string &getBuffer();

    void appendBuffer(const std::string &data);

    void clearBuffer();
    bool isPasswordOk() const;
    void setPasswordOk(bool value);
    std::string getNickname() const;

    void setNickname(const std::string &nickname);
};

#endif