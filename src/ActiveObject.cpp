#include "ActiveObject.hpp"

ActiveObject::ActiveObject() : running(true), worker(&ActiveObject::run, this) {}

ActiveObject::~ActiveObject() {
    stop();
}

void ActiveObject::enqueue(std::function<void()> task) {
    {
        std::lock_guard<std::mutex> lock(mtx);
        tasks.push(std::move(task));
    }
    cv.notify_one();
}

void ActiveObject::stop() {
    {
        std::lock_guard<std::mutex> lock(mtx);
        if (!running) return; // already stopped
        running = false;
        while (!tasks.empty()) { // drop the tasks still waiting
            tasks.pop();
        }
    }
    cv.notify_all();
    if (worker.joinable()) {
        worker.join();
    }
}

void ActiveObject::run() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [this] { return !tasks.empty() || !running; });
            if (!running && tasks.empty()) break;
            task = std::move(tasks.front());
            tasks.pop();
        }
        task(); // run the task outside the critical section
    }
}
