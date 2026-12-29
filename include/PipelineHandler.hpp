#pragma once

#include "TaskHandler.hpp"
#include "PipelineStages.hpp"
#include <memory>
#include <string>

class Server; // Forward declaration

class PipelineHandler : public TaskHandler {
public:
    PipelineHandler(Server& server);
    void handler(std::string command, int clientSocket, std::function<void()> task) override;
    void stop() override;

private:
    void processCommand(const std::string &command, int clientSocket);
    void handleNewGraph(int graphId, int numVertices, int clientSocket);
    void handleAddEdge(int graphId, int u, int v, int w, int clientSocket);
    void handleRemoveEdge(int graphId, int u, int v, int clientSocket);
    void handleMST(int graphId, const std::string &algorithmName, int clientSocket);
    void handlePrintGraph(int graphId, int clientSocket);
    void handleCalculateMetrics(int graphId, const std::string &algorithmName, int clientSocket);

    Server& server;
    std::shared_ptr<PipelineStage> printGraphStage;
    std::shared_ptr<PipelineStage> mstStage;
    std::shared_ptr<PipelineStage> mstCalculateMetricsStage;
    std::shared_ptr<PipelineStage> removeEdgeStage;
    std::shared_ptr<PipelineStage> addEdgeStage;
    std::shared_ptr<PipelineStage> newGraphStage;
};
