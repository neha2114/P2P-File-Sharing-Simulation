#include <iostream>
#include <string>
#include <map>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <thread>
#include <fstream>

class Peer {
private:
    std::map<std::string, std::string> files; // map filename to content
    int peerPort;
    int peerSocket;

    void handlePeerRequest(int clientSocket) {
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

        if (command == "GET") {
            if (files.find(filename) != files.end()) {
                std::string content = files[filename];
                send(clientSocket, content.c_str(), content.length(), 0);
            } else {
                send(clientSocket, "FILE_NOT_FOUND\n", 15, 0);
            }
        }
        close(clientSocket);
    }

    void startPeerServer() {
        peerSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (peerSocket < 0) return;

        sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_addr.s_addr = INADDR_ANY;
        addr.sin_port = htons(peerPort);

        if (bind(peerSocket, (sockaddr*)&addr, sizeof(addr)) < 0) {
            close(peerSocket);
            return;
        }

        if (listen(peerSocket, 5) < 0) {
            close(peerSocket);
            return;
        }

        std::cout << "Peer server listening on port " << peerPort << std::endl;
        while (true) {
            sockaddr_in clientAddr;
            socklen_t clientLen = sizeof(clientAddr);
            int clientSocket = accept(peerSocket, (sockaddr*)&clientAddr, &clientLen);
            if (clientSocket < 0) continue;
            handlePeerRequest(clientSocket);
        }
    }

public:
    Peer(int port) : peerPort(port), peerSocket(-1) {
        std::thread serverThread(&Peer::startPeerServer, this);
        serverThread.detach();
    }

    void addFile(const std::string& filename, const std::string& content) {
        files[filename] = content;
        std::cout << "Added file: " << filename << std::endl;
    }

    ~Peer() {
        if (peerSocket >= 0) close(peerSocket);
    }
};

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <peer_port> [filename content]\n";
        return 1;
    }

    int port = std::stoi(argv[1]);
    Peer peer(port);

    if (argc >= 4) {
        peer.addFile(argv[2], argv[3]);
    } else {
        peer.addFile("test.txt", "Hello from peer!");
    }

    std::cout << "Peer running. Press Enter to exit...\n";
    std::cin.get();
    return 0;
}

