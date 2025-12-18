#include <iostream>
#include <string>
#include <sstream>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <vector>

class P2PClient {
private:
    std::string serverHost;
    int serverPort;

    int connectToServer() {
        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) return -1;

        sockaddr_in serverAddr;
        memset(&serverAddr, 0, sizeof(serverAddr));
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(serverPort);
        inet_pton(AF_INET, serverHost.c_str(), &serverAddr.sin_addr);

        if (connect(sock, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            close(sock);
            return -1;
        }
        return sock;
    }

    std::string sendRequest(const std::string& request) {
        int sock = connectToServer();
        if (sock < 0) return "ERROR: Could not connect to server";

        send(sock, request.c_str(), request.length(), 0);
        char buffer[1024];
        int bytesRead = recv(sock, buffer, sizeof(buffer) - 1, 0);
        close(sock);

        if (bytesRead <= 0) return "ERROR: No response";
        buffer[bytesRead] = '\0';
        return std::string(buffer);
    }

    bool downloadFromPeer(const std::string& peerAddr, const std::string& filename) {
        size_t colonPos = peerAddr.find(':');
        if (colonPos == std::string::npos) return false;

        std::string peerIP = peerAddr.substr(0, colonPos);
        int peerPort = std::stoi(peerAddr.substr(colonPos + 1));

        int sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) return false;

        sockaddr_in peerAddrStruct;
        memset(&peerAddrStruct, 0, sizeof(peerAddrStruct));
        peerAddrStruct.sin_family = AF_INET;
        peerAddrStruct.sin_port = htons(peerPort);
        inet_pton(AF_INET, peerIP.c_str(), &peerAddrStruct.sin_addr);

        if (connect(sock, (sockaddr*)&peerAddrStruct, sizeof(peerAddrStruct)) < 0) {
            close(sock);
            return false;
        }

        std::string request = "GET " + filename + "\n";
        send(sock, request.c_str(), request.length(), 0);

        char buffer[1024];
        int bytesRead = recv(sock, buffer, sizeof(buffer) - 1, 0);
        close(sock);

        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            std::cout << "Downloaded from " << peerAddr << ": " << buffer;
            return true;
        }
        return false;
    }

public:
    P2PClient(const std::string& host, int port) : serverHost(host), serverPort(port) {}

    void registerFile(const std::string& filename) {
        std::string response = sendRequest("REGISTER " + filename + "\n");
        std::cout << "Server response: " << response;
    }

    void searchFile(const std::string& filename) {
        std::string response = sendRequest("SEARCH " + filename + "\n");
        if (response.find("NOT_FOUND") != std::string::npos) {
            std::cout << "File not found\n";
            return;
        }

        std::istringstream iss(response);
        std::string peer;
        std::vector<std::string> peers;
        while (iss >> peer) {
            peers.push_back(peer);
            std::cout << "Found at: " << peer << std::endl;
        }

        if (!peers.empty()) {
            std::cout << "Downloading from " << peers[0] << "...\n";
            downloadFromPeer(peers[0], filename);
        }
    }

    void listFiles() {
        std::string response = sendRequest("LIST\n");
        std::cout << "Available files: " << response;
    }
};

int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cout << "Usage: " << argv[0] << " <server_ip> <command> [args...]\n";
        std::cout << "Commands: register <filename>, search <filename>, list\n";
        return 1;
    }

    P2PClient client(argv[1], 8080);
    std::string command = argv[2];

    if (command == "register" && argc >= 4) {
        client.registerFile(argv[3]);
    } else if (command == "search" && argc >= 4) {
        client.searchFile(argv[3]);
    } else if (command == "list") {
        client.listFiles();
    } else {
        std::cout << "Invalid command\n";
        return 1;
    }

    return 0;
}

