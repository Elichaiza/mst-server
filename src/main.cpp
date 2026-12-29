#include "Server.hpp"
#include "PipelineHandler.hpp"
#include "LeaderFollowerPool.hpp"
#include <iostream>
#include <string>

constexpr int PORT = 8080;
constexpr size_t POOL_THREADS = 4;

int main(int argc, char* argv[]) {
    const std::string mode = argc == 2 ? argv[1] : "";

    if (mode == "-p") {
        std::cout << "Starting server with Pipeline pattern" << std::endl;
        Server server(PORT, std::make_unique<PipelineHandler>(server));
        server.start();
    } else if (mode == "-l") {
        std::cout << "Starting server with Leader-Follower pattern" << std::endl;
        Server server(PORT, std::make_unique<LeaderFollowerPool>(server, POOL_THREADS));
        server.start();
    } else {
        std::cerr << "Usage: " << argv[0] << " -p|-l" << std::endl;
        return 1;
    }
    return 0;
}
