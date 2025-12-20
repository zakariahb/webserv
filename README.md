### Multi-Client TCP Server – Detailed Explanation

This document outlines the design, implementation, and key engineering decisions behind a multi-client TCP server written in C++98. Let’s break down the core concepts, system calls, and the architecture used in this server to handle multiple client connections efficiently.

---

## 1️⃣ Core Concepts

### **TCP Server Basics**

1. **Socket**  
   A socket is an endpoint for network communication. Think of it like a "door" through which data can be sent or received. 

2. **Bind**  
   Binding assigns the socket to a specific IP address and port. Without binding, the server doesn’t know where to listen for incoming client requests.

3. **Listen**  
   After binding, the socket must be placed in passive mode using the `listen()` system call, so it can accept incoming connections.

4. **Accept**  
   When a client attempts to connect, the server uses `accept()` to create a new socket dedicated to that client. The original socket stays open to accept more clients.

5. **Select / Poll / Epoll**  
   These are mechanisms for monitoring multiple sockets (i.e., connections) without needing to spawn additional threads for each client. This makes the server more scalable.

6. **Send / Recv**  
   These system calls are used to send and receive data over the TCP connection. TCP guarantees reliable, in-order delivery of data.

---

### **Key Engineering Decisions**

1. **Single-threaded using `select()`**  
   A single-threaded, event-driven design is chosen for this server. It uses the `select()` system call to monitor multiple sockets in a non-blocking way, which is scalable for moderate numbers of clients.

2. **Dynamic list of clients (using `vector<int>`)**  
   The server keeps track of active client connections using a dynamic list (`vector<int>`). This allows the server to manage multiple clients efficiently without hardcoding the number of connections.

3. **`FD_SET` + `fdmax`**  
   The `FD_SET` and `fdmax` are required by `select()` to specify the set of sockets to monitor. `fdmax` represents the highest file descriptor, which defines the range of file descriptors to check.

---

## 2️⃣ Detailed System Call Explanation

### **Socket Creation**

```cpp
int listening = socket(AF_INET, SOCK_STREAM, 0);
```

- **`socket()`**: Creates a new network endpoint (socket). Here, we use `SOCK_STREAM` because we are working with a TCP connection, which is stream-oriented and connection-based.
- **Engineering Reasoning**: TCP is connection-oriented, and we use `SOCK_STREAM` to create a TCP socket. If this call fails (returns -1), it indicates that the server could not operate due to resource issues (e.g., no available ports or network errors).

### **Allow Address Reuse**

```cpp
setsockopt(listening, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
```

- **`setsockopt()`**: Allows the server to reuse the socket address. This is crucial when the server is restarted because, without it, the OS might keep the port in the `TIME_WAIT` state, blocking further use of the same port.
- **Engineering Mindset**: We ensure the server is robust and can restart without issues (e.g., after a crash).

### **Binding to IP and Port**

```cpp
struct sockaddr_in hint;
hint.sin_family = AF_INET;
hint.sin_port = htons(54000);
inet_pton(AF_INET, "0.0.0.0", &hint.sin_addr);
bind(listening, (struct sockaddr*)&hint, sizeof(hint));
```

- **`bind()`**: Assigns the socket to a specific IP and port. 
    - **`0.0.0.0`** means listen on all available network interfaces.
    - **`htons()`**: Converts the port number to network byte order (big-endian).
- **Engineering Reasoning**: The `bind()` call may fail if the port is already in use. Always check for errors when binding.

### **Listening for Incoming Connections**

```cpp
listen(listening, SOMAXCONN);
```

- **`listen()`**: Puts the socket into listening mode and specifies the size of the incoming connection queue. 
    - **`SOMAXCONN`**: This constant defines the maximum number of pending connections the OS will queue. In practice, a smaller value might be used to avoid overloading the server.
- **Engineering Tip**: Adjust the queue size in production to balance performance and resource usage.

### **Select for Multi-Client Management**

```cpp
fd_set master;
FD_ZERO(&master);
FD_SET(listening, &master);
int fdmax = listening;
```

- **`fd_set`**: A set of file descriptors that the `select()` system call will monitor for activity.
    - **`FD_ZERO()`**: Initializes the set.
    - **`FD_SET()`**: Adds the listening socket to the set of monitored sockets.
- **`fdmax`**: Keeps track of the largest socket descriptor, which is needed for `select()` to efficiently monitor all file descriptors.
  
- **Why `select()`?**
    - Using multiple threads for each client is resource-intensive. Instead, `select()` allows us to monitor multiple sockets in a single thread, making it scalable.

### **Accepting New Client Connections**

```cpp
int clientSocket = accept(listening, (struct sockaddr*)&client, &clientSize);
```

- **`accept()`**: Accepts a new client connection and creates a new socket for that specific client.
- **Engineering Reasoning**: A new socket is created for each client to handle communication independently. The listening socket remains free to accept additional connections.

### **Getting Client Information**

```cpp
getnameinfo((struct sockaddr*)&client, clientSize, host, NI_MAXHOST, service, NI_MAXSERV, 0);
```

- **`getnameinfo()`**: Resolves the client's IP address and port into a human-readable format. This is useful for logging and debugging.
- **Fallback**: If `getnameinfo()` fails, you can use `inet_ntop()` for IP and `ntohs()` for the port.

### **Receiving and Echoing Messages**

```cpp
int bytesReceived = recv(i, buf, BUFFER_SIZE, 0);
int bytesSent = send(i, buf, bytesReceived, 0);
```

- **`recv()`**: Reads data sent by the client. 
    - If `recv()` returns `0`, the client has disconnected.
    - If it returns `-1`, it indicates a network error.
- **`send()`**: Sends the received data back to the client (echoing).
- **Edge Cases Handled**: The server handles client disconnections and network errors by checking return values of `recv()` and `send()`.

### **Removing Disconnected Clients**

```cpp
close(i);
FD_CLR(i, &master);
clients.erase(...);
```

- **`close()`**: Closes the client socket.
- **`FD_CLR()`**: Removes the client socket from the `select()` monitoring set.
- **`clients.erase()`**: Removes the client from the list of active connections.

- **Engineering Tip**: Always clean up after a client disconnects to prevent memory/resource leaks.

### **Shutdown and Cleanup**

```cpp
for (size_t i = 0; i < clients.size(); ++i)
    close(clients[i]);
close(listening);
```

- **`close()`**: Ensures all open sockets (both listening and client sockets) are properly closed to release system resources.
- **Engineering Mindset**: Always ensure proper cleanup on exit, even in the case of errors.

---

## 3️⃣ Diagram – Server Architecture

The following diagram represents the server architecture:

```
            +----------------+
            |  Listening     |
            |  Socket        |
            | (Port 54000)   |
            +----------------+
                     |
       -------------------------------
       |              |              |
   Accept()       Accept()       Accept()
   Socket 1       Socket 2       Socket 3
       |              |              |
   +---+---+      +---+---+      +---+---+
   |Client1|      |Client2|      |Client3|
   +-------+      +-------+      +-------+
       |              |              |
       |              |              |
   recv()/send()  recv()/send()  recv()/send()
       \______________|_______________/
                      |
                 select() loop
```

### **Explanation**:
- **Listening socket**: Waits for incoming connections.
- **Accept()**: Creates new sockets for each client.
- **`select()`**: Monitors the activity of all sockets.
- **`recv()`/`send()`**: Handles message reception and transmission.
- **Client disconnection**: Clients that disconnect are removed from the `select()` loop and cleaned up.

---

This detailed explanation gives insight into the engineering design choices behind a multi-client TCP server in C++. It covers core concepts like socket management, client handling, and multi-client scalability using `select()`.
