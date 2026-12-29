#include "PipelineHandler.hpp"
#include "Server.hpp"
#include "MSTFactory.hpp"
#include <sstream>

PipelineHandler::PipelineHandler(Server& server) : server(server) {
    printGraphStage = std::make_shared<PipelineStage>();
    mstCalculateMetricsStage = std::make_shared<PipelineStage>();
    mstStage = std::make_shared<PipelineStage>(mstCalculateMetricsStage);
    removeEdgeStage = std::make_shared<PipelineStage>();
    addEdgeStage = std::make_shared<PipelineStage>();
    newGraphStage = std::make_shared<PipelineStage>();
}

void PipelineHandler::handler(std::string command, int clientSocket, std::function<void()> /*task*/) {
    processCommand(command, clientSocket);
}

void PipelineHandler::processCommand(const std::string &command, int clientSocket) {
    std::istringstream iss(command);
    std::string cmd;
    iss >> cmd;

    if (cmd == "new_graph") {
        int graphId, numVertices;
        if (!(iss >> graphId >> numVertices) || numVertices < 1 || numVertices > Server::MAX_VERTICES) {
            server.sendResponse(clientSocket, "Invalid arguments.\n");
            return;
        }
        newGraphStage->enqueue([this, graphId, numVertices, clientSocket] {
            handleNewGraph(graphId, numVertices, clientSocket);
        });
    } else if (cmd == "add_edge") {
        int graphId, u, v, w;
        if (!(iss >> graphId >> u >> v >> w)) {
            server.sendResponse(clientSocket, "Invalid arguments.\n");
            return;
        }
        addEdgeStage->enqueue([this, graphId, u, v, w, clientSocket] {
            handleAddEdge(graphId, u, v, w, clientSocket);
        });
    } else if (cmd == "remove_edge") {
        int graphId, u, v;
        if (!(iss >> graphId >> u >> v)) {
            server.sendResponse(clientSocket, "Invalid arguments.\n");
            return;
        }
        removeEdgeStage->enqueue([this, graphId, u, v, clientSocket] {
            handleRemoveEdge(graphId, u, v, clientSocket);
        });
    } else if (cmd == "MST") {
        int graphId;
        std::string algorithmName;
        if (!(iss >> graphId >> algorithmName)) {
            server.sendResponse(clientSocket, "Invalid arguments.\n");
            return;
        }
        mstStage->enqueue([this, graphId, algorithmName, clientSocket] {
            handleMST(graphId, algorithmName, clientSocket);
        });
    } else if (cmd == "print_graph") {
        int graphId;
        if (!(iss >> graphId)) {
            server.sendResponse(clientSocket, "Invalid arguments.\n");
            return;
        }
        printGraphStage->enqueue([this, graphId, clientSocket] {
            handlePrintGraph(graphId, clientSocket);
        });
    } else {
        // Handle unknown command
        server.sendResponse(clientSocket, "Unknown command\n");
    }
}

void PipelineHandler::handleNewGraph(int graphId, int numVertices, int clientSocket) {
    {
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        auto& graphs = server.getGraphs();

        // Check if the graph with the given ID already exists
        if (graphs.find(graphId) != graphs.end()) {
            server.sendResponse(clientSocket, "Graph with ID " + std::to_string(graphId) + " already exists.\n");
            return;
        }

        // Create a new graph and add it to the map
        graphs[graphId] = std::make_unique<Graph>(numVertices);
    }

    // Send a response back to the client
    server.sendResponse(clientSocket, "Graph with ID " + std::to_string(graphId) + " and " + std::to_string(numVertices) + " vertices created.\n");
}

void PipelineHandler::handleAddEdge(int graphId, int u, int v, int w, int clientSocket) {
    {
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        auto& graphs = server.getGraphs();

        // Check if the graph with the given ID exists
        if (graphs.find(graphId) != graphs.end()) {
            bool added = graphs[graphId]->addEdge(u, v, w);
            server.sendResponse(clientSocket, added ? "Edge added.\n" : "Invalid edge.\n");
        } else {
            server.sendResponse(clientSocket, "Graph not found.\n");
        }
    }
}

void PipelineHandler::handleRemoveEdge(int graphId, int u, int v, int clientSocket) {
    {
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        auto& graphs = server.getGraphs();

        // Check if the graph with the given ID exists
        if (graphs.find(graphId) != graphs.end()) {
            bool removed = graphs[graphId]->removeEdge(u, v);
            server.sendResponse(clientSocket, removed ? "Edge removed.\n" : "Edge not found.\n");
        } else {
            server.sendResponse(clientSocket, "Graph not found.\n");
        }
    }
}

void PipelineHandler::handleMST(int graphId, const std::string &algorithmName, int clientSocket) {
    std::lock_guard<std::mutex> lock(server.getGraphsMutex());
    auto& graphs = server.getGraphs();
    auto it = graphs.find(graphId);
    if (it == graphs.end()) {
        server.sendResponse(clientSocket, "Graph not found.\n");
        return;
    }
    try {
        MSTResult result = MSTFactory::createAlgorithm(algorithmName)->findMST(*it->second);

        std::ostringstream oss;
        oss << "MST for graph " << graphId << " using " << algorithmName << " algorithm:\n";
        for (const auto& edge : result.edges) {
            oss << edge.first.first << " - " << edge.first.second << " : " << edge.second << "\n";
        }
        server.sendResponse(clientSocket, oss.str());

        // The next stage computes the metrics
        handleCalculateMetrics(graphId, algorithmName, clientSocket);
    } catch (const std::invalid_argument&) {
        server.sendResponse(clientSocket, "Invalid MST algorithm.\n");
    }
}

void PipelineHandler::handleCalculateMetrics(int graphId, const std::string &algorithmName, int clientSocket) {
    mstCalculateMetricsStage->enqueue([this, graphId, algorithmName, clientSocket] {
        std::lock_guard<std::mutex> lock(server.getGraphsMutex());
        auto& graphs = server.getGraphs();
        if (graphs.find(graphId) != graphs.end()) {
            Graph& graph = *graphs[graphId];
            MSTResult result = server.getMSTFactory().createAlgorithm(algorithmName)->findMST(graph);
            result.calculateMetrics(graph);

            std::ostringstream oss;
            oss << "MST total weight: " << result.totalWeight << "\n";
            oss << "Longest distance: " << result.longestDistance << "\n";
            oss << "Average distance: " << result.averageDistance << "\n";
            oss << "Shortest distance: " << result.shortestDistance << "\n";
            server.sendResponse(clientSocket, oss.str());
        } else {
            server.sendResponse(clientSocket, "Graph not found.\n");
        }
    });
}

void PipelineHandler::handlePrintGraph(int graphId, int clientSocket) {
    std::lock_guard<std::mutex> lock(server.getGraphsMutex());
    auto& graphs = server.getGraphs();

    if (graphs.find(graphId) != graphs.end()) {
        std::ostringstream oss;
        graphs[graphId]->print(oss);
        server.sendResponse(clientSocket, oss.str());
    } else {
        server.sendResponse(clientSocket, "Graph not found.\n");
    }
}

void PipelineHandler::stop() {
    printGraphStage->stop();
    mstStage->stop();
    mstCalculateMetricsStage->stop();
    removeEdgeStage->stop();
    addEdgeStage->stop();
    newGraphStage->stop();
}
