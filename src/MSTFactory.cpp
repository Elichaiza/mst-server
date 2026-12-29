#include "MSTFactory.hpp"
#include "KruskalMST.hpp"
#include "PrimMST.hpp"
#include <algorithm>

std::unique_ptr<MSTAlgorithm> MSTFactory::createAlgorithm(const std::string& algorithmName) {
    // Convert algorithm name to lowercase for case-insensitive comparison
    std::string name = algorithmName;
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);

    if (name == "kruskal") {
        return std::make_unique<KruskalMST>();
    } else if (name == "prim") {
        return std::make_unique<PrimMST>();
    }

    throw std::invalid_argument("Unknown MST algorithm: " + algorithmName);
}

std::vector<std::string> MSTFactory::getAvailableAlgorithms() {
    return {"Kruskal", "Prim"};
}
