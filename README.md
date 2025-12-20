### 1️⃣ **Core Concepts** – What You Need to Know First

#### **What is a Socket?**
Think of a **socket** like a "door" through which data can come in or go out. When you build a server, you create a socket so that clients (like web browsers or other computers) can send information to it, and the server can send information back.

#### **What is Bind, Listen, and Accept?**

- **Bind**: This is like assigning a **specific door** for your server. It tells the server, “I’m going to listen for clients on this door (specific IP address and port).”
  
- **Listen**: Once your server knows where the door is, it sets it to **“listening mode”**, so it’s ready to accept any incoming clients. It’s like a receptionist waiting for clients to walk up to the door.

- **Accept**: When a client comes to your door, the server opens it and **welcomes** them. It then gives the client their own special door (socket) to talk to the server independently. The main door (listening socket) is still open to accept more clients.

#### **Why Do We Need to Handle Multiple Clients?**
A server might have many clients talking to it at once. If each client gets their own “door,” the server can handle many people at the same time. However, we need a way to keep track of **who is talking** and **what they are saying** without opening a new thread for every client (which is resource-intensive).

---

### 2️⃣ **Key Engineering Decisions** – How We Solve the Problem

Here are some decisions we make while designing the server:

#### **Why Use a Single Thread?**
Instead of creating a new thread for every client (which can slow things down and use too many resources), we use a **single thread** to handle everything. This might sound strange, but it’s actually very efficient. We use something called **`select()`** to check if any of the clients want to talk to the server (without waiting for each one in turn). This is like having a receptionist who quickly checks who’s at the door and talks to the ones who are ready.

#### **Dynamic Client List**  
We don’t know how many clients will connect, so we use a **dynamic list** to keep track of the ones that are connected at any time. A **vector** in C++ is like a list that can grow as new clients come in.

#### **Monitoring Clients**  
We use **`select()`** to check all connected clients at once to see if they are sending or receiving data. This way, we don’t need separate threads for each client. We simply monitor the doors and open the ones that are active. 

---

### 3️⃣ **Detailed System Call Explanation** – Breaking Down the Code

Now let’s go through each step of the server setup and how it handles connections. I’ll walk through the code with simple examples.

#### **1. Creating the Socket**

```cpp
int listening = socket(AF_INET, SOCK_STREAM, 0);
```

- **What’s Happening?**: Here, we create a new socket. Think of this like opening a door to allow communication. 
  - **`AF_INET`**: This means we are using the **internet** (IPv4) for communication.
  - **`SOCK_STREAM`**: This means we're using **TCP**, which is reliable and ensures messages are received in order.

- **Why Do We Need This?**: If this fails, we can’t communicate. So we need to make sure it works before moving on.

#### **2. Allowing Address Reuse**

```cpp
setsockopt(listening, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
```

- **What’s Happening?**: This allows the server to **reuse** the same port if we restart it. Without this, the server might not be able to immediately restart because the operating system would still think it’s using the port.
- **Why Is This Useful?**: If you restart your server, you want it to quickly grab the same port again, without waiting.

#### **3. Binding the Socket to an IP and Port**

```cpp
struct sockaddr_in hint;
hint.sin_family = AF_INET;
hint.sin_port = htons(54000);
inet_pton(AF_INET, "0.0.0.0", &hint.sin_addr);
bind(listening, (struct sockaddr*)&hint, sizeof(hint));
```

- **What’s Happening?**: We are telling the server, "Listen for connections on port 54000, and on any available network interface (`0.0.0.0` means any IP address)." 
- **Why Is This Important?**: Without binding to a specific port and IP, the server wouldn’t know where to listen for incoming requests.

#### **4. Listening for Incoming Connections**

```cpp
listen(listening, SOMAXCONN);
```

- **What’s Happening?**: This tells the server, “Okay, I’m ready to listen for connections on the port I just bound to. Put incoming connection requests in a queue.”
  - **`SOMAXCONN`**: This is the maximum number of incoming connections the operating system should queue. It’s usually set to a high number.

- **Why Does This Matter?**: If too many clients try to connect at once, the server needs to have a way to handle that efficiently.

#### **5. Accepting New Client Connections**

```cpp
int clientSocket = accept(listening, (struct sockaddr*)&client, &clientSize);
```

- **What’s Happening?**: When a client shows up at the server’s door, **`accept()`** creates a **new door** for that specific client, so the server can talk to them individually.
- **Why Is This Useful?**: The server can still accept more clients at the main door (the listening socket), while handling the conversation with the new client at their own door.

#### **6. Receiving and Sending Data to Clients**

```cpp
int bytesReceived = recv(i, buf, BUFFER_SIZE, 0);
int bytesSent = send(i, buf, bytesReceived, 0);
```

- **What’s Happening?**: The server **receives** data from the client and **sends it back**. This is often done to **echo** messages back to the client, so it looks like a conversation.
- **Why Is This Important?**: If `recv()` returns 0, the client has disconnected. If it returns -1, there was an error.

#### **7. Cleaning Up After a Client Disconnects**

```cpp
close(i);
FD_CLR(i, &master);
clients.erase(...);
```

- **What’s Happening?**: When a client disconnects, we **close** their socket (the door) and remove them from our list of active clients.
- **Why Does This Matter?**: If we don’t clean up properly, the server can run out of resources (like file descriptors), causing crashes or performance issues.

#### **8. Shutting Down the Server**

```cpp
for (size_t i = 0; i < clients.size(); ++i)
    close(clients[i]);
close(listening);
```

- **What’s Happening?**: When the server shuts down, it closes all remaining client sockets and the listening socket.
- **Why Is This Necessary?**: This ensures that when the server exits, all resources are released properly, and the server can be restarted without problems.

---

### 4️⃣ **Server Architecture Overview**

Let’s visualize how this server works. Imagine a reception desk with multiple doors:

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

- **Listening Socket**: This is the main door that listens for new clients.
- **Accept()**: When clients arrive, new sockets are created for each one.
- **Select Loop**: The server constantly checks (using `select()`) which clients are ready to send or receive messages.
- **Client Disconnection**: If a client disconnects, their socket is cleaned up and removed from the server.

---

### Final Thoughts

This **multi-client TCP server** handles multiple clients in a single thread by efficiently monitoring all client connections using **`select()`**. The server creates a new socket for each client, allowing them to talk independently while the main listening socket remains free for new clients. By handling everything with a single thread, we save system
