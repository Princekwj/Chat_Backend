# === Makefile for Encrypted Chat Application ===

CXX = g++
CXXFLAGS = -std=c++14 -Wall -pthread
LIBS = -lboost_system -lboost_thread -lssl -lcrypto

# Targets
all: chat_server chat_client

chat_server: chat_server.cpp
	$(CXX) $(CXXFLAGS) chat_server.cpp -o chat_server $(LIBS)

chat_client: chat_client.cpp
	$(CXX) $(CXXFLAGS) chat_client.cpp -o chat_client $(LIBS)

clean:
	rm -f chat_server chat_client

