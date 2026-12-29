#include "PipelineStages.hpp"
#include <iostream>

PipelineStage::PipelineStage(std::shared_ptr<PipelineStage> nextStage)
    : nextStage(nextStage) {}

void PipelineStage::enqueue(std::function<void()> task) {
    activeObject.enqueue([this, task] {
        task();
        if (nextStage) {
            nextStage->enqueue([]{
            
            });
        }
    });
}

void PipelineStage::stop() {
    activeObject.stop();
}
