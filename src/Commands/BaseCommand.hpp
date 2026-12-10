#pragma once

class Facade;

class BaseCommand
{
public:
    virtual ~BaseCommand() = default;

private:
    friend class Facade;

    virtual void dispatch(const Facade &facade) = 0;
};
