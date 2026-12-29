#include "Server.hpp"
#include <iostream>
#include <algorithm>
#include <cerrno>
#include <sstream>
#include <thread>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <csignal>

std::atomic<bool> Server::running{true};

void Server::signalHandler(int) {
    running = false;
}

Server::Server(int port, std::unique_ptr<TaskHandler> taskHandler)
    : port(port),
      mstFactory(),
      serverSocket(-1),
      taskHandler(std::move(taskHandler)),
      graphs(),
      graphsMutex(),
      clientsMutex(),
      clientsDone(),
      clients() {}

Server::~Server() {
    if (serverSocket != -1) {
        close(serverSocket);
    }
}

void Server::start() {
    running = true;
    struct sigaction sa;
    sa.sa_handler = signalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, nullptr);

    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket == -1) {
        std::cerr << "Failed to create socket" << std::endl;
        return;
    }

    int yes = 1;
    setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(serverSocket, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) == -1) {
        std::cerr << "Failed to bind socket" << std::endl;
        close(serverSocket);
        return;
    }

    if (listen(serverSocket, 5) == -1) {
        std::cerr << "Failed to listen on socket" << std::endl;
        close(serverSocket);
        return;
    }

    std::cout << "Server started on port " << port << std::endl;

    while (running) {
        fd_set readfds;
        struct timeval tv;
        FD_ZERO(&readfds);
        FD_SET(serverSocket, &readfds);
        tv.tv_sec = 1;
        tv.tv_usec = 0;

        int activity = select(serverSocket + 1, &readfds, nullptr, nullptr, &tv);
        if (activity < 0 && errno != EINTR) {
            std::cerr << "Select error" << std::endl;
            break;
        }

        if (activity > 0) {
            int clientSocket = accept(serverSocket, nullptr, nullptr);
            if (clientSocket == -1) {
                if (errno != EINTR) {
                    std::cerr << "Failed to accept client connection" << std::endl;
                }
                continue;
            }
            {
                std::lock_guard<std::mutex> lock(clientsMutex);
                clients.push_back(clientSocket);
            }

            std::thread([this, clientSocket] {
                handleClient(clientSocket);
            }).detach();
        }
    }

    close(serverSocket);
    serverSocket = -1;

    // Wake the clients that are waiting in recv, wait for their threads, then stop the workers
    {
        std::unique_lock<std::mutex> lock(clientsMutex);
        for (int clientSocket : clients) {
            shutdown(clientSocket, SHUT_RDWR);
        }
        clientsDone.wait(lock, [this] { return clients.empty(); });
    }
    taskHandler->stop();
}

void Server::handleClient(int clientSocket) {
    sendWelcomeMessage(clientSocket);

    // TCP is a byte stream: one read can hold several commands, or part of one
    std::string pending;
    char buffer[1024];
    ssize_t bytesRead;
    while ((bytesRead = recv(clientSocket, buffer, sizeof(buffer), 0)) > 0) {
        pending.append(buffer, bytesRead);

        size_t end;
        while ((end = pending.find('\n')) != std::string::npos) {
            std::string command = pending.substr(0, end);
            pending.erase(0, end + 1);
            if (command.find_first_not_of(" \t\r") != std::string::npos) {
                taskHandler->handler(command, clientSocket, []{});
            }
        }
        if (pending.size() > MAX_COMMAND_LENGTH) break;
    }

    std::lock_guard<std::mutex> lock(clientsMutex);
    clients.erase(std::remove(clients.begin(), clients.end(), clientSocket), clients.end());
    close(clientSocket);
    clientsDone.notify_all();
}

void Server::sendWelcomeMessage(int clientSocket) {
    std::ostringstream oss;
    oss << "Welcome to the MST Server!\n";
    oss << "Please create a new graph using the command: new_graph <graphId> <numVertices>\n";
    oss << "Available commands:\n";
    oss << "  add_edge <graphId> <u> <v> <w>\n";
    oss << "  remove_edge <graphId> <u> <v>\n";
    oss << "  print_graph <graphId>\n";
    oss << "  MST <graphId> <algorithmName>\n";
    oss << "Available MST algorithms: Kruskal, Prim\n";
    sendResponse(clientSocket, oss.str());
}

void Server::sendResponse(int clientSocket, const std::string &response) {
    size_t sent = 0;
    while (sent < response.size()) {
        // MSG_NOSIGNAL: a client that has left must not kill the server with SIGPIPE
        ssize_t n = send(clientSocket, response.data() + sent, response.size() - sent, MSG_NOSIGNAL);
        if (n <= 0) return;
        sent += n;
    }
}

MSTFactory& Server::getMSTFactory() {
    return mstFactory;
}

std::unordered_map<int, std::unique_ptr<Graph>>& Server::getGraphs() {
    return graphs;
}

std::mutex& Server::getGraphsMutex() {
    return graphsMutex;
}

// Asks start() to finish; it cleans up and returns within about a second
void Server::stop() {
    running = false;
}
