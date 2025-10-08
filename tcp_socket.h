// tcp_socket.h
#ifndef TCP_SOCKET_H
#define TCP_SOCKET_H

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <memory>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

// TCP Socket class, encapsulating Windows Socket API
class TCPSocket {
private:
    SOCKET sock_fd;
    bool is_server;
    bool wsa_initialized;
    bool initialize_wsa();
    void cleanup_wsa();
public:
    // Client constructor
    TCPSocket();
    // Server constructor
    TCPSocket(int port, const string& host = "0.0.0.0");
    // Destructor
    ~TCPSocket();
    // Connect to server (client)
    bool connect(const string& host, int port);
    // Start listening (server)
    bool listen(int backlog = 5);
    // Accept client connection (server)
    unique_ptr<TCPSocket> accept();
    // Send data
    int send(const string& data);
    // Receive data
    string recv(int buffer_size = 1024);
    // Close connection
    void close();
    // Check if socket is valid
    bool is_valid() const;
    // Get last error message
    static string get_last_error();
private:
    // Private constructor for accept() to create connected socket
    TCPSocket(SOCKET connected_socket);
};

#endif // TCP_SOCKET_H