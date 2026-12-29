#include "LeaderFollowerPool.hpp"
#include "Server.hpp"
#include <sstream>
#include <unordered_map>
#include <memory>
#include <mutex>

LeaderFollowerPool::LeaderFollowerPool(Server& server, size_t numThreads)
    : server(server), stopflag(false), hasLeader(false) {
    for (size_t i = 0; i < numThreads; ++i) {
        workers.emplace_back(&LeaderFollowerPool::workerThread, this);
    }
}

LeaderFollowerPool::~LeaderFollowerPool() {
    stop();
}

void LeaderFollowerPool::handler(std::string command, int clientSocket, std::function<void()> /*task*/) {
    {
        std::unique_lock<std::mutex> lock(mtx);
        tasks.push([this, command, clientSocket] {
            processCommand(command, clientSocket);
        });
        cv.notify_one();
    }
}

void LeaderFollowerPool::promoteNewLeader() {
    currentLeader = std::this_thread::get_id();
    hasLeader = true;
}

void LeaderFollowerPool::workerThread() {
    while (true) {
        std::function<void()> task;
        {
            std::unique_lock<std::mutex> lock(mtx);
            cv.wait(lock, [this] {
                return stopflag || (!tasks.empty() && !hasLeader);
            });

            if (stopflag && tasks.empty()) {
                return; // Exit the thread
            }

            promoteNewLeader();
            task = std::move(tasks.front());
            tasks.pop();

            hasLeader = false;
            cv.notify_one();
        }

        try {
            task();
        } catch (const std::exception& e) {
            std::cerr << "Task exception: " << e.what() << std::endl;
        }
    }
}

void LeaderFollowerPool::processCommand(const std::string &command, int clientSocket) {
    std::istringstream iss(command);
    std::string cmd;
    iss >> cmd;

    if (cmd == "new_graph") {
        handleNewGraph(iss, clientSocket);
    } else if (cmd == "add_edge") {
        handleAddEdge(iss, clientSocket);
    } else if (cmd == "remove_edge") {
        handleRemoveEdge(iss, clientSocket);
    } else if (cmd == "MST") {
        handleMST(iss, clientSocket);
    } else if (cmd == "print_graph") {
        handlePrintGraph(iss, clientSocket);
    } else {
        server.sendResponse(clientSocket, "Unknown command\n");
    }
}

void LeaderFollowerPool::handleNewGraph(std::istringstream &iss, int clientSocket) {
    int graphId, numVertices;
    if (!(iss >> graphId >> numVertices) || numVertices < 1 || numVertices > Server::MAX_VERTICES) {
        server.sendResponse(clientSocket, "Invalid arguments.\n");
        return;
    }

    {
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        auto& graphs = server.getGraphs();
        if (graphs.find(graphId) != graphs.end()) {
            server.sendResponse(clientSocket, "Graph with ID " + std::to_string(graphId) + " already exists.\n");
            return;
        }
        graphs[graphId] = std::make_unique<Graph>(numVertices);
    }

    std::ostringstream response;
    response << "Graph with ID " << graphId << " and " << numVertices << " vertices created.\n";
    server.sendResponse(clientSocket, response.str());
}

void LeaderFollowerPool::handleAddEdge(std::istringstream &iss, int clientSocket) {
    int graphId, u, v, w;
    if (!(iss >> graphId >> u >> v >> w)) {
        server.sendResponse(clientSocket, "Invalid arguments.\n");
        return;
    }

    {
        auto& graphs = server.getGraphs();
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        auto it = graphs.find(graphId);
        if (it != graphs.end()) {
            bool added = it->second->addEdge(u, v, w);
            server.sendResponse(clientSocket, added ? "Edge added.\n" : "Invalid edge.\n");
        } else {
            server.sendResponse(clientSocket, "Graph not found.\n");
        }
    }
}

void LeaderFollowerPool::handleRemoveEdge(std::istringstream &iss, int clientSocket) {
    int graphId, u, v;
    if (!(iss >> graphId >> u >> v)) {
        server.sendResponse(clientSocket, "Invalid arguments.\n");
        return;
    }

    {
        auto& graphs = server.getGraphs();
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        auto it = graphs.find(graphId);
        if (it != graphs.end()) {
            bool removed = it->second->removeEdge(u, v);
            server.sendResponse(clientSocket, removed ? "Edge removed.\n" : "Edge not found.\n");
        } else {
            server.sendResponse(clientSocket, "Graph not found.\n");
        }
    }
}

void LeaderFollowerPool::handleMST(std::istringstream &iss, int clientSocket) {
    int graphId;
    std::string algorithmName;
    if (!(iss >> graphId >> algorithmName)) {
        server.sendResponse(clientSocket, "Invalid arguments.\n");
        return;
    }

    {
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        if (server.getGraphs().find(graphId) != server.getGraphs().end()) {
            try {
                auto mstAlgorithm = MSTFactory::createAlgorithm(algorithmName);
                MSTResult result = mstAlgorithm->findMST(*server.getGraphs()[graphId]);
                result.calculateMetrics(*server.getGraphs()[graphId]);

                std::ostringstream response;
                response << "MST total weight: " << result.totalWeight << "\n";
                response << "Longest distance: " << result.longestDistance << "\n";
                response << "Average distance: " << result.averageDistance << "\n";
                response << "Shortest distance: " << result.shortestDistance << "\n";
                server.sendResponse(clientSocket, response.str());
            } catch (const std::invalid_argument&) {
                server.sendResponse(clientSocket, "Invalid MST algorithm.\n");
            } catch (const std::exception &e) {
                server.sendResponse(clientSocket, "An error occurred while processing MST.\n");
                std::cerr << "Exception: " << e.what() << std::endl;
            }
        } else {
            server.sendResponse(clientSocket, "Graph not found.\n");
        }
    }
}

void LeaderFollowerPool::handlePrintGraph(std::istringstream &iss, int clientSocket) {
    int graphId;
    if (!(iss >> graphId)) {
        server.sendResponse(clientSocket, "Invalid arguments.\n");
        return;
    }

    {
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        if (server.getGraphs().find(graphId) != server.getGraphs().end()) {
            std::ostringstream response;
            server.getGraphs()[graphId]->print(response);
            server.sendResponse(clientSocket, response.str());
        } else {
            server.sendResponse(clientSocket, "Graph not found.\n");
        }
    }
}

void LeaderFollowerPool::stop() {
    {
        std::lock_guard<std::mutex> lock(mtx);
        stopflag = true;
    }
    cv.notify_all();
    for (std::thread& worker : workers) {
        if (worker.joinable()) {
            worker.join();
        }
    }
}
