// === chat_client.cpp ===

#include <iostream>
#include <fstream>
#include <boost/asio.hpp>
#include <thread>
#include <string>
#include <iomanip>
#include <sstream>
#include <openssl/sha.h>
#include "crypto.hpp"
#include "utils.hpp"

using namespace std;
using boost::asio::ip::tcp;

// Prompt for registration or login, return formatted message
string promptLogin() {
    int choice;
    string username, password;

    cout << "1. Register\n2. Login\n> ";
    cin >> choice;
    cin.ignore();

    cout << "Username: ";
    getline(cin, username);
    cout << "Password: ";
    getline(cin, password);

    string hashed = sha256(password);
    return (choice == 1) ? ("REGISTER " + username + " " + hashed) : ("LOGIN " + username + " " + hashed);
}

// Read contents of a file into a string
string readFileContent(const string& filename) {
    ifstream file(filename);
    if (!file) return "";

    stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

// === Client Entry Point ===
int main(int argc, char* argv[]) {
    if (argc != 3) {
        cout << "Usage: ./chat_client <host> <port>\n";
        return 1;
    }

    string host = argv[1];
    int port = atoi(argv[2]);

    try {
        boost::asio::io_context io_context;
        tcp::socket socket(io_context);
        socket.connect(tcp::endpoint(boost::asio::ip::make_address(host), port));

        // === Authentication ===
        string authMessage = promptLogin();
        istringstream iss(authMessage);
        string command, username, password;
        iss >> command >> username >> password;

        boost::asio::write(socket, boost::asio::buffer(authMessage + "\n"));

        boost::asio::streambuf buf;
        boost::asio::read_until(socket, buf, "\n");
        istream is(&buf);
        string reply;
        getline(is, reply);

        if (reply != "AUTH_SUCCESS") {
            cout << "Auth failed: " << reply << endl;
            return 1;
        }

        cout << "Logged in successfully as " << username << endl;

        // === Reader Thread ===
        thread reader([&]() {
            while (true) {
                boost::asio::streambuf rbuf;
                boost::system::error_code ec;
                boost::asio::read_until(socket, rbuf, "\n", ec);
                if (ec) break;

                istream is(&rbuf);
                string encrypted_msg;
                getline(is, encrypted_msg);

                string decrypted_msg = aes_decrypt(encrypted_msg);

                // Handle private file reception
                if (decrypted_msg.rfind("__PRIVATE_FILE__:", 0) == 0) {
                    size_t pos1 = decrypted_msg.find(':', 17);
                    size_t pos2 = decrypted_msg.find(':', pos1 + 1);
                    if (pos1 != string::npos && pos2 != string::npos) {
                        string target_user = decrypted_msg.substr(17, pos1 - 17);
                        string filename = decrypted_msg.substr(pos1 + 1, pos2 - pos1 - 1);
                        string file_data = decrypted_msg.substr(pos2 + 1);

                        ofstream outfile("received_" + filename, ios::binary);
                        outfile.write(file_data.c_str(), file_data.size());
                        outfile.close();

                        cout << "[Private File] Received file from " << target_user
                             << ". Saved as: received_" << filename << endl;
                    }
                } else {
                    // Normal chat message
                    cout << decrypted_msg << endl;
                }
            }
        });

        // === Sender Loop ===
        while (true) {
            string msg;
            getline(cin, msg);

            if (msg == "/exit") {
                string plaintext = username + " has left the chat.";
                string encrypted = aes_encrypt(plaintext);
                boost::asio::write(socket, boost::asio::buffer(encrypted + "\n"));

                this_thread::sleep_for(chrono::milliseconds(200));
                cout << "You left the chat.\n";
                break;
            }

            // Send private file to user: /sendfileto <user> <filename>
            if (msg.rfind("/sendfileto ", 0) == 0) {
                istringstream ss(msg);
                string cmd, target_user, filename;
                ss >> cmd >> target_user >> filename;

                ifstream file(filename, ios::binary);
                if (!file) {
                    cout << "Failed to open file: " << filename << endl;
                    continue;
                }

                stringstream buffer;
                buffer << file.rdbuf();
                string file_data = buffer.str();

                string file_msg = "__PRIVATE_FILE__:" + username + ":" + target_user + ":" + filename + ":" + file_data;
                string encrypted = aes_encrypt(file_msg);
                boost::asio::write(socket, boost::asio::buffer(encrypted + "\n"));

                cout << "File sent to " << target_user << endl;
                continue;
            }

            // Send normal message
            string plaintext = username + ": " + msg;
            string encrypted = aes_encrypt(plaintext);
            boost::asio::write(socket, boost::asio::buffer(encrypted + "\n"));
        }

        socket.close();
        reader.join();

    } catch (exception &e) {
        cerr << "Error: " << e.what() << endl;
    }

    return 0;
}

