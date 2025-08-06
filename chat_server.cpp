// === chat_server.cpp ===

#include <iostream>
#include <boost/asio.hpp>
#include <thread>
#include <set>
#include <mutex>
#include <map>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <openssl/sha.h>
#include <openssl/aes.h>
#include "crypto.hpp"

using namespace std;
using namespace boost::asio;
using boost::asio::ip::tcp;

// Shared state: active clients
set<shared_ptr<tcp::socket>> clients;
mutex clients_mutex;

// Load users from file into a map
map<string, string> loadUsers() {
    ifstream file("users.txt");
    map<string, string> users;
    string user, pass;
    while (file >> user >> pass) {
        users[user] = pass;
    }
    return users;
}

// Append a new user to file
void saveUser(const string &user, const string &hash) {
    ofstream file("users.txt", ios::app);
    file << user << " " << hash << "\n";
}

// Send a message to a specific user
void send_to_user(const string &username, const string &encrypted_msg) {
    lock_guard<mutex> lock(clients_mutex);
    for (const auto &client : clients) {
        boost::asio::write(*client, boost::asio::buffer(encrypted_msg + "\n"));
    }
}

// Broadcast message to all clients except the sender
void broadcast(const string &message, shared_ptr<tcp::socket> sender) {
    lock_guard<mutex> lock(clients_mutex);
    for (const auto &client : clients) {
        if (client != sender) {
            boost::asio::write(*client, boost::asio::buffer(message + "\n"));
        }
    }
}

// Handle individual client session
void handleClient(shared_ptr<tcp::socket> socket) {
    string username;
    try {
        boost::asio::streambuf buf;
        istream is(&buf);

        // === Authentication ===
        boost::asio::read_until(*socket, buf, "\n");
        string auth_line;
        getline(is, auth_line);

        istringstream iss(auth_line);
        string cmd, hash;
        iss >> cmd >> username >> hash;

        auto users = loadUsers();

        if (cmd == "REGISTER") {
            if (users.count(username)) {
                boost::asio::write(*socket, boost::asio::buffer("Username exists\n"));
                return;
            }
            saveUser(username, hash);
            boost::asio::write(*socket, boost::asio::buffer("AUTH_SUCCESS\n"));
        } else if (cmd == "LOGIN") {
            if (users[username] == hash) {
                boost::asio::write(*socket, boost::asio::buffer("AUTH_SUCCESS\n"));
            } else {
                boost::asio::write(*socket, boost::asio::buffer("Invalid credentials\n"));
                return;
            }
        } else {
            boost::asio::write(*socket, boost::asio::buffer("Bad command\n"));
            return;
        }

        // === Register client ===
        {
            lock_guard<mutex> lock(clients_mutex);
            clients.insert(socket);
        }

        // === Handle messages ===
        while (true) {
            boost::asio::streambuf msgbuf;
            boost::asio::read_until(*socket, msgbuf, "\n");
            istream is(&msgbuf);
            string encrypted_message;
            getline(is, encrypted_message);

            string decrypted_message = aes_decrypt(encrypted_message);

            if (decrypted_message == "/exit") {
                break;
            }

            // Handle private file transfer (legacy tag - not currently active)
            if (decrypted_message.rfind("__FILE__:", 0) == 0) {
                size_t pos1 = decrypted_message.find(':', 9);
                size_t pos2 = decrypted_message.find(':', pos1 + 1);
                size_t pos3 = decrypted_message.find(':', pos2 + 1);

                if (pos1 != string::npos && pos2 != string::npos && pos3 != string::npos) {
                    string target_user = decrypted_message.substr(9, pos1 - 9);
                    string filename = decrypted_message.substr(pos1 + 1, pos2 - pos1 - 1);
                    string file_data = decrypted_message.substr(pos2 + 1);

                    string full_message = "__PRIVATE_FILE__:" + target_user + ":" + filename + ":" + file_data;
                    string encrypted = aes_encrypt(full_message);

                    send_to_user(target_user, encrypted);
                }
                continue;
            }

            // Normal message
            string re_encrypted = aes_encrypt(decrypted_message);
            broadcast(re_encrypted, socket);
        }
    } catch (...) {
        // Client disconnect or error
    }

    // === Cleanup ===
    {
        lock_guard<mutex> lock(clients_mutex);
        clients.erase(socket);
    }

    string bye = aes_encrypt(username + " has left the chat.");
    broadcast(bye, socket);
}

// === Server Entry Point ===
int main(int argc, char* argv[]) {
    if (argc != 2) {
        cout << "Usage: ./chat_server <port>\n";
        return 1;
    }

    int port = atoi(argv[1]);
    boost::asio::io_context io;
    tcp::acceptor acceptor(io, tcp::endpoint(tcp::v4(), port));

    cout << "[INFO] Server listening on port " << port << endl;

    while (true) {
        auto socket = make_shared<tcp::socket>(io);
        acceptor.accept(*socket);
        thread(handleClient, socket).detach();
    }

    return 0;
}

