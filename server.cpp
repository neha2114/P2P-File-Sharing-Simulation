#include <iostream>
#include <map>
#include <set>
#include <string>
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

class P2PServer {
private:
    std::map<std::string, std::set<std::string>> fileRegistry; // filename -> set of peer addresses
    int serverSocket;
    int port;

public:
    P2PServer(int p) : port(p), serverSocket(-1) {}

    bool start() {
        serverSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (serverSocket < 0) {
            std::cerr << "Error creating socket\n";
            return false;
        }

        sockaddr_in serverAddr;
        memset(&serverAddr, 0, sizeof(serverAddr));
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_addr.s_addr = INADDR_ANY;
        serverAddr.sin_port = htons(port);

        if (bind(serverSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            std::cerr << "Error binding socket\n";
            return false;
        }

        if (listen(serverSocket, 5) < 0) {
            std::cerr << "Error listening\n";
            return false;
        }

        std::cout << "P2P Server started on port " << port << std::endl;
        return true;
    }

    void handleClient(int clientSocket, std::string clientAddr) {
        char buffer[1024];
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead <= 0) {
            close(clientSocket);
            return;
        }
        buffer[bytesRead] = '\0';
        std::string request(buffer);
        std::istringstream iss(request);
        std::string command, filename;
        iss >> command >> filename;

        if (command == "REGISTER") {
            fileRegistry[filename].insert(clientAddr);
            send(clientSocket, "OK\n", 3, 0);
            std::cout << "Registered: " << filename << " from " << clientAddr << std::endl;
        } else if (command == "SEARCH") {
            std::string response;
            if (fileRegistry.find(filename) != fileRegistry.end()) {
                for (const auto& peer : fileRegistry[filename]) {
                    response += peer + " ";
                }
                response += "\n";
            } else {
                response = "NOT_FOUND\n";
            }
            send(clientSocket, response.c_str(), response.length(), 0);
        } else if (command == "LIST") {
            std::string response;
            for (const auto& entry : fileRegistry) {
                response += entry.first + " ";
            }
            response += "\n";
            send(clientSocket, response.c_str(), response.length(), 0);
        }

        close(clientSocket);
    }

    void run() {
        while (true) {
            sockaddr_in clientAddr;
            socklen_t clientLen = sizeof(clientAddr);
            int clientSocket = accept(serverSocket, (sockaddr*)&clientAddr, &clientLen);
            if (clientSocket < 0) continue;

            char clientIP[INET_ADDRSTRLEN];
            inet_ntop(AF_INET, &clientAddr.sin_addr, clientIP, INET_ADDRSTRLEN);
            std::string clientAddress = std::string(clientIP) + ":" + std::to_string(ntohs(clientAddr.sin_port));

            handleClient(clientSocket, clientAddress);
        }
    }

    ~P2PServer() {
        if (serverSocket >= 0) close(serverSocket);
    }
};

int main() {
    P2PServer server(8080);
    if (!server.start()) return 1;
    server.run();
    return 0;
}

