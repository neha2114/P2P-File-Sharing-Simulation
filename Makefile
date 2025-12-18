CXX = g++
CXXFLAGS = -std=c++11 -pthread

all: server client peer

server: server.cpp
	$(CXX) $(CXXFLAGS) -o server server.cpp

client: client.cpp
	$(CXX) $(CXXFLAGS) -o client client.cpp

peer: peer.cpp
	$(CXX) $(CXXFLAGS) -o peer peer.cpp

clean:
	rm -f server client peer

.PHONY: all clean

