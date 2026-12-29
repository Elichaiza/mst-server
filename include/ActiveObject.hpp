#pragma once

#include <functional>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>

class ActiveObject {
public:
    ActiveObject();
    ~ActiveObject();
    void enqueue(std::function<void()> task);
    void stop();

private:
    void run();
    std::queue<std::function<void()>> tasks;
    std::mutex mtx;
    std::condition_variable cv;
    bool running;
    std::thread worker; // last: it starts running as soon as it is constructed
};
