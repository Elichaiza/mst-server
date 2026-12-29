#pragma once

#include "ActiveObject.hpp"
#include <functional>
#include <memory>

class PipelineStage  {
public:
    PipelineStage(std::shared_ptr<PipelineStage> nextStage = nullptr);
    void enqueue(std::function<void()> task);
    void stop();

private:
    ActiveObject activeObject;
    std::shared_ptr<PipelineStage> nextStage;
};
