# Simple P2P File Sharing System

A simple peer-to-peer file sharing system implemented in C++.

## Components

1. **server.cpp** - Central server that maintains a registry of files and which peers have them
2. **client.cpp** - Client that can register files, search for files, and download from peers
3. **peer.cpp** - Peer server that serves files to other peers

## Building

```bash
make
```

## Running

### 1. Start the server
```bash
./server
```

### 2. Start a peer (in separate terminals)
```bash
./peer 9001 "file1.txt" "Content of file1"
./peer 9002 "file2.txt" "Content of file2"
```

### 3. Register files with the server
```bash
./client localhost register file1.txt
./client localhost register file2.txt
```

Note: The client needs to know the peer's address. For local testing, you'll need to manually register with the correct peer address format (IP:PORT).

### 4. Search and download files
```bash
./client localhost search file1.txt
./client localhost list
```

## How it works

- The **server** maintains a registry mapping filenames to peer addresses
- **Peers** run a server that can serve files to other peers
- **Clients** can register files, search for files, and download from peers

## Limitations

This is a simplified implementation for demonstration purposes:
- No authentication or security
- Simple text-based protocol
- Limited error handling
- Manual peer address registration required
