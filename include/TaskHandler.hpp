// TaskHandler.hpp
#pragma once
#include <functional>
#include <string>
#include <iostream>

class TaskHandler {
public:
    virtual ~TaskHandler() = default;
    virtual void handler(std::string command , int clientSocket , std::function<void()> task) = 0;
    virtual void stop() = 0;
};
