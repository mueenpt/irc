#include "Channel.hpp"

Channel::Channel()
    : invite_only(false),
      topic_restricted(false),
      user_limit(-1)
{
}

Channel::Channel(const std::string &name)
    : name(name),
      invite_only(false),
      topic_restricted(false),
      user_limit(-1)
{
}

const std::string &Channel::getName() const
{
    return name;
}

const std::string &Channel::getTopic() const
{
    return topic;
}

void Channel::setTopic(const std::string &new_topic)
{
    topic = new_topic;
}

bool Channel::isInviteOnly() const
{
    return invite_only;
}

void Channel::setInviteOnly(bool value)
{
    invite_only = value;
}

bool Channel::isTopicRestricted() const
{
    return topic_restricted;
}

void Channel::setTopicRestricted(bool value)
{
    topic_restricted = value;
}

bool Channel::hasKey() const
{
    return !key.empty();
}

const std::string &Channel::getKey() const
{
    return key;
}

void Channel::setKey(const std::string &new_key)
{
    key = new_key;
}

void Channel::clearKey()
{
    key.clear();
}

bool Channel::hasUserLimit() const
{
    return user_limit >= 0;
}

int Channel::getUserLimit() const
{
    return user_limit;
}

void Channel::setUserLimit(int limit)
{
    user_limit = limit;
}

void Channel::clearUserLimit()
{
    user_limit = -1;
}

bool Channel::hasMember(int fd) const
{
    return members.find(fd) != members.end();
}

void Channel::addMember(int fd)
{
    members.insert(fd);
}

void Channel::removeMember(int fd)
{
    members.erase(fd);
    operators.erase(fd);
    invited.erase(fd);
}

bool Channel::empty() const
{
    return members.empty();
}

bool Channel::isOperator(int fd) const
{
    return operators.find(fd) != operators.end();
}

void Channel::addOperator(int fd)
{
    operators.insert(fd);
}

void Channel::removeOperator(int fd)
{
    operators.erase(fd);
}

bool Channel::isInvited(int fd) const
{
    return invited.find(fd) != invited.end();
}

void Channel::invite(int fd)
{
    invited.insert(fd);
}

void Channel::revokeInvite(int fd)
{
    invited.erase(fd);
}

size_t Channel::memberCount() const
{
    return members.size();
}

const std::set<int> &Channel::getMembers() const
{
    return members;
}
