#pragma once

#include <memory>
#include <mutex>
#include <unordered_map>
#include <condition_variable>
#include <atomic>
#include <csignal>
#include <string>
#include <vector>
#include "Graph.hpp"
#include "TaskHandler.hpp"
#include "PipelineHandler.hpp"
#include "MSTFactory.hpp"

class Server {
public:
    static constexpr int MAX_VERTICES = 500; // the metrics take O(V^3) time

    Server(int port, std::unique_ptr<TaskHandler> taskHandler);
    ~Server();
    void start();
    void stop();
    void handleClient(int clientSocket);
    void sendWelcomeMessage(int clientSocket);
    void sendResponse(int clientSocket, const std::string &response);
    MSTFactory& getMSTFactory();

    std::unordered_map<int, std::unique_ptr<Graph>>& getGraphs();
    std::mutex& getGraphsMutex();

private:
    static constexpr size_t MAX_COMMAND_LENGTH = 4096;
    static std::atomic<bool> running; // lock-free, so the signal handler may set it
    static void signalHandler(int signum);

    int port;
    MSTFactory mstFactory;
    int serverSocket;
    std::unique_ptr<TaskHandler> taskHandler;
    std::unordered_map<int, std::unique_ptr<Graph>> graphs;
    std::mutex graphsMutex;
    std::mutex clientsMutex;
    std::condition_variable clientsDone;
    std::vector<int> clients;
};
