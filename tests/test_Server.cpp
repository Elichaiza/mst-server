#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "Server.hpp"
#include "LeaderFollowerPool.hpp"
#include "PipelineHandler.hpp"
#include <arpa/inet.h>
#include <atomic>
#include <chrono>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

constexpr int TEST_PORT = 18080;

class Client {
public:
    Client() {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(TEST_PORT);
        addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        for (int attempt = 0; attempt < 100; ++attempt) { // the server may still be starting
            fd = socket(AF_INET, SOCK_STREAM, 0);
            if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) == 0) break;
            close(fd);
            fd = -1;
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
        }
        timeval timeout{5, 0};
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
        readUntil("Kruskal, Prim\n");
    }
    ~Client() { close(fd); }

    void write(const std::string& text) { send(fd, text.data(), text.size(), MSG_NOSIGNAL); }

    // Reads until the expected text arrives; false on a timeout or a closed connection
    bool readUntil(const std::string& expected) {
        char buffer[1024];
        size_t at;
        while ((at = received.find(expected)) == std::string::npos) {
            ssize_t n = recv(fd, buffer, sizeof(buffer), 0);
            if (n <= 0) return false;
            received.append(buffer, n);
        }
        received.erase(0, at + expected.size());
        return true;
    }

    bool ask(const std::string& command, const std::string& expected) {
        write(command + "\n");
        return readUntil(expected);
    }

private:
    int fd = -1;
    std::string received;
};

template <typename Handler, typename... Args>
void checkServer(Args... args) {
    Server server(TEST_PORT, std::make_unique<Handler>(server, args...));
    std::thread serverThread([&server] { server.start(); });

    {
        Client client;
        CHECK(client.ask("new_graph 1 4", "4 vertices created."));
        CHECK(client.ask("new_graph 1 4", "already exists."));
        CHECK(client.ask("add_edge 1 1 0 1", "Edge added."));
        CHECK(client.ask("add_edge 1 1 2 2", "Edge added."));
        CHECK(client.ask("add_edge 1 2 3 3", "Edge added."));
        CHECK(client.ask("add_edge 1 0 3 9", "Edge added."));
        CHECK(client.ask("MST 1 Kruskal", "MST total weight: 6"));
        CHECK(client.ask("MST 1 Prim", "MST total weight: 6"));

        CHECK(client.ask("add_edge 1 -1 0 5", "Invalid edge."));
        CHECK(client.ask("remove_edge 1 900000 1", "Edge not found."));
        CHECK(client.ask("new_graph 2 -5", "Invalid arguments."));
        CHECK(client.ask("add_edge 1 x", "Invalid arguments."));
        CHECK(client.ask("MST 1 Dijkstra", "Invalid MST algorithm."));
        CHECK(client.ask("MST 99 Prim", "Graph not found."));
        CHECK(client.ask("hello", "Unknown command"));

        // A command that arrives in two parts
        client.write("print_");
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK(client.ask("graph 1", "Graph with 4 vertices:"));
    }

    // Several clients at once
    std::atomic<int> succeeded{0};
    std::vector<std::thread> threads;
    for (int id = 100; id < 108; ++id) {
        threads.emplace_back([id, &succeeded] {
            Client client;
            const std::string graph = std::to_string(id);
            if (client.ask("new_graph " + graph + " 3", "created.") &&
                client.ask("add_edge " + graph + " 0 1 4", "Edge added.") &&
                client.ask("add_edge " + graph + " 1 2 5", "Edge added.") &&
                client.ask("MST " + graph + " Prim", "MST total weight: 9")) {
                ++succeeded;
            }
        });
    }
    for (auto& thread : threads) thread.join();
    CHECK(succeeded == 8);

    server.stop();
    serverThread.join();
}

TEST_CASE("Server with the Leader-Follower pool") { checkServer<LeaderFollowerPool>(size_t{4}); }
TEST_CASE("Server with the Pipeline") { checkServer<PipelineHandler>(); }
