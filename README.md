# 🔐 Encrypted Chat Application (C++)

This is a simple terminal-based encrypted chat app built using **C++**, **Boost.Asio**, and **OpenSSL**.

It allows users to:
- Register and login securely
- Send encrypted messages to everyone
- Send private encrypted files to specific users

---

## 📦 Files Included

- `chat_server.cpp` — Server code (handles clients, login, messaging)
- `chat_client.cpp` — Client code (login, send/receive messages & files)
- `crypto.hpp` — Contains AES encryption & decryption
- `utils.hpp` — SHA-256 hashing function
- `protocol.hpp` — Constants for future features
- `users.txt` — Stores registered usernames and hashed passwords
- `test.txt` — A sample file for file transfer testing
- `makefile` — Compile automation (optional)

---

## 🧰 Requirements (Ubuntu/Debian)

```bash
sudo apt update
sudo apt install libboost-all-dev libssl-dev
```

---

## 🛠️ Compile

```bash
g++ -std=c++14 chat_server.cpp -o chat_server -lboost_system -lboost_thread -pthread -lssl -lcrypto
g++ -std=c++14 chat_client.cpp -o chat_client -lboost_system -lboost_thread -pthread -lssl -lcrypto
```

---

## ▶️ Run

**Start server:**
```bash
./chat_server 1234
```

**Start client (in a new terminal):**
```bash
./chat_client 127.0.0.1 1234
```

---

## 💬 Commands

- `/exit` — Exit the chat
- `/sendfileto <username> <filename>` — Send a file privately to a user

---

## 🔐 Encryption Details

- AES-256 is used for message encryption
- SHA-256 is used to hash passwords before storing
- File transfers are also encrypted

---

## ⚠️ Note
This project is just for **educational/demo purposes**. It is not production ready.

For real-world secure communication, use:
- AES in CBC/GCM modes
- Random IVs
- Strong password hashing (bcrypt, argon2)
- TLS (SSL) sockets

---

Made with ❤️ for learning.

