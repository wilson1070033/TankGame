#include "tcp_socket.h"
#include "game_engine.h"
#include "protocol.h"
#include <thread>
#include <vector>
#include <iostream>
#include <atomic>
#include <chrono>

using namespace std;

// Client connection info
struct ClientConnection {
    unique_ptr<TCPSocket> socket;
    int player_id;
    thread handler_thread;
};

// Global variables
GameEngine game_engine;
vector<unique_ptr<ClientConnection>> clients;
mutex clients_mutex;
atomic<bool> server_running(true);

// Handle single client
void handle_client(ClientConnection* client) {
    cout << "Player " << client->player_id << " connected" << endl;

    while (server_running && client->socket->is_valid()) {
        string msg = client->socket->recv();
        if (msg.empty()) {
            cout << "Player " << client->player_id << " disconnected" << endl;
            break;
        }

        int player_id;
        string action;
        if (Protocol::parse_action_message(msg, player_id, action)) {
            game_engine.process_action(player_id, action);
        }
    }

    // Remove player
    game_engine.remove_player(client->player_id);
}

// Broadcast game state to all clients
void broadcast_state() {
    while (server_running) {
        GameState state = game_engine.get_state();
        string state_msg = Protocol::create_state_message(state);

        {
            lock_guard<mutex> lock(clients_mutex);
            for (auto& client : clients) {
                if (client->socket->is_valid()) {
                    client->socket->send(state_msg);
                }
            }
        }

        // Update every 100ms
        this_thread::sleep_for(chrono::milliseconds(100));
    }
}

// Game logic update thread
void game_update_loop() {
    while (server_running) {
        game_engine.update();

        if (game_engine.is_game_over()) {
            cout << "Game Over!" << endl;
            this_thread::sleep_for(chrono::seconds(3));
            server_running = false;
        }

        this_thread::sleep_for(chrono::milliseconds(50));
    }
}

int main() {
    const int PORT = 8888;

    TCPSocket server(PORT);
    if (!server.is_valid()) {
        cerr << "Failed to create server" << endl;
        return 1;
    }

    if (!server.listen()) {
        cerr << "Failed to start listening" << endl;
        return 1;
    }

    cout << "Server started, listening on port " << PORT << endl;

    // Start game logic update thread
    thread update_thread(game_update_loop);

    // Start state broadcast thread
    thread broadcast_thread(broadcast_state);

    // Accept client connections
    while (server_running) {
        auto client_socket = server.accept();
        if (client_socket) {
            int player_id = game_engine.add_player();

            if (player_id == -1) {
                cout << "Server is full, rejecting connection" << endl;
                client_socket->send("SERVER_FULL");
                continue;
            }

            // Send player ID and map seed
            client_socket->send(Protocol::create_id_assignment_message(player_id, game_engine.get_map_seed()));

            // Create client connection object
            auto client = make_unique<ClientConnection>();
            client->socket = move(client_socket);
            client->player_id = player_id;

            // Start client handler thread
            client->handler_thread = thread(handle_client, client.get());
            client->handler_thread.detach();

            {
                lock_guard<mutex> lock(clients_mutex);
                clients.push_back(move(client));
            }
        }
    }

    // Wait for threads to finish
    update_thread.join();
    broadcast_thread.join();

    cout << "Server closed" << endl;
    return 0;
}
