#pragma once

#include "TaskHandler.hpp"
#include "Graph.hpp"
#include "MSTFactory.hpp"
#include <vector>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <queue>
#include <sstream>

class Server; // Forward declaration

class LeaderFollowerPool : public TaskHandler {
public:
    LeaderFollowerPool(Server& server, size_t numThreads);
    ~LeaderFollowerPool();
    void handler(std::string command, int clientSocket, std::function<void()> task) override;
    void stop() override;

private:
    void workerThread();
    void promoteNewLeader();
    void processCommand(const std::string &command, int clientSocket);
    void handleNewGraph(std::istringstream &iss, int clientSocket);
    void handleAddEdge(std::istringstream &iss, int clientSocket);
    void handleRemoveEdge(std::istringstream &iss, int clientSocket);
    void handleMST(std::istringstream &iss, int clientSocket);
    void handlePrintGraph(std::istringstream &iss, int clientSocket);

    Server& server;
    std::queue<std::function<void()>> tasks;
    std::mutex mtx;
    std::condition_variable cv;
    bool stopflag;
    std::thread::id currentLeader;  // Track current leader
    bool hasLeader;                 // Flag to track if we have a leader
    std::vector<std::thread> workers; // only started in the constructor body, after the rest exists
};
