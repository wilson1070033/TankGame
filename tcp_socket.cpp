// tcp_socket.cpp
#include "tcp_socket.h"
#include <iostream>

using namespace std;

// Initialize WSA
bool TCPSocket::initialize_wsa() {
    WSADATA wsa_data;
    int result = WSAStartup(MAKEWORD(2, 2), &wsa_data);
    if (result != 0) {
        cerr << "WSAStartup failed, error code: " << result << endl;
        return false;
    }
    wsa_initialized = true;
    return true;
}

// Cleanup WSA
void TCPSocket::cleanup_wsa() {
    if (wsa_initialized) {
        WSACleanup();
        wsa_initialized = false;
    }
}

// Client constructor
TCPSocket::TCPSocket()
    : sock_fd(INVALID_SOCKET), is_server(false), wsa_initialized(false) {

    if (!initialize_wsa()) return;

    sock_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock_fd == INVALID_SOCKET) {
        cerr << "Failed to create socket: " << get_last_error() << endl;
        cleanup_wsa();
    }
}

// Server constructor
TCPSocket::TCPSocket(int port, const string& host)
    : sock_fd(INVALID_SOCKET), is_server(true), wsa_initialized(false) {

    if (!initialize_wsa()) return;

    sock_fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock_fd == INVALID_SOCKET) {
        cerr << "Failed to create socket: " << get_last_error() << endl;
        cleanup_wsa();
        return;
    }

    // Allow address reuse
    int reuse = 1;
    if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR,
                   (const char*)&reuse, sizeof(reuse)) == SOCKET_ERROR) {
        cerr << "Failed to set SO_REUSEADDR: " << get_last_error() << endl;
    }

    // Set server address
    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr) <= 0) {
        cerr << "Invalid IP address: " << host << endl;
        close();
        return;
    }

    // Bind socket
    if (::bind(sock_fd, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cerr << "Failed to bind: " << get_last_error() << endl;
        close();
        return;
    }
}

// Private constructor for accept()
TCPSocket::TCPSocket(SOCKET connected_socket)
    : sock_fd(connected_socket), is_server(false), wsa_initialized(false) {
}

// Destructor
TCPSocket::~TCPSocket() {
    close();
    cleanup_wsa();
}

// Connect to server
bool TCPSocket::connect(const string& host, int port) {
    if (!is_valid()) {
        cerr << "Invalid socket" << endl;
        return false;
    }

    sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    if (inet_pton(AF_INET, host.c_str(), &server_addr.sin_addr) <= 0) {
        cerr << "Invalid IP address: " << host << endl;
        return false;
    }

    if (::connect(sock_fd, (sockaddr*)&server_addr, sizeof(server_addr)) == SOCKET_ERROR) {
        cerr << "Connection failed: " << get_last_error() << endl;
        return false;
    }

    return true;
}

// Start listening
bool TCPSocket::listen(int backlog) {
    if (!is_valid() || !is_server) {
        cerr << "Invalid socket or not a server" << endl;
        return false;
    }

    if (::listen(sock_fd, backlog) == SOCKET_ERROR) {
        cerr << "Listen failed: " << get_last_error() << endl;
        return false;
    }

    return true;
}

// Accept client connection
unique_ptr<TCPSocket> TCPSocket::accept() {
    if (!is_valid() || !is_server) {
        cerr << "Invalid socket or not a server" << endl;
        return nullptr;
    }

    sockaddr_in client_addr;
    int client_len = sizeof(client_addr);
    SOCKET client_socket = ::accept(sock_fd, (sockaddr*)&client_addr, &client_len);

    if (client_socket == INVALID_SOCKET) {
        cerr << "Failed to accept connection: " << get_last_error() << endl;
        return nullptr;
    }

    return unique_ptr<TCPSocket>(new TCPSocket(client_socket));
}

// Send data
int TCPSocket::send(const string& data) {
    if (!is_valid()) {
        cerr << "Invalid socket" << endl;
        return -1;
    }

    int bytes_sent = ::send(sock_fd, data.c_str(), static_cast<int>(data.length()), 0);

    if (bytes_sent == SOCKET_ERROR) {
        cerr << "Send failed: " << get_last_error() << endl;
        return -1;
    }

    return bytes_sent;
}

// Receive data
string TCPSocket::recv(int buffer_size) {
    if (!is_valid()) {
        cerr << "Invalid socket" << endl;
        return "";
    }

    char* buffer = new char[buffer_size + 1];
    memset(buffer, 0, buffer_size + 1);

    int bytes_received = ::recv(sock_fd, buffer, buffer_size, 0);

    if (bytes_received == SOCKET_ERROR) {
        cerr << "Receive failed: " << get_last_error() << endl;
        delete[] buffer;
        return "";
    }

    if (bytes_received == 0) {
        delete[] buffer;
        return "";
    }

    string result(buffer, bytes_received);
    delete[] buffer;

    return result;
}

// Close socket
void TCPSocket::close() {
    if (sock_fd != INVALID_SOCKET) {
        closesocket(sock_fd);
        sock_fd = INVALID_SOCKET;
    }
}

// Check if socket is valid
bool TCPSocket::is_valid() const {
    return sock_fd != INVALID_SOCKET;
}

// Get error message
string TCPSocket::get_last_error() {
    int error_code = WSAGetLastError();

    char* message = nullptr;
    // Use LANG_ENGLISH to force English error messages
    FormatMessageA(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr,
        error_code,
        MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US),
        (LPSTR)&message,
        0,
        nullptr
    );

    string result = message ? message : "Unknown error";
    LocalFree(message);

    return result + " (Error code: " + to_string(error_code) + ")";
}