// Server-side implementation in C++ for a chat server with private messages and group messaging

#include <iostream>
#include <string>
#include <thread>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <sstream>
#include <cstring>
#include <cstdlib>
#include <fstream>
#include <unistd.h>
#include <arpa/inet.h>

#define BUFFER_SIZE 1024
#define PORT 12345

// Define limits
#define MAX_CLIENTS 2500
#define MAX_GROUPS 2500
#define MAX_GROUP_MEMBERS 2500
#define MAX_MESSAGE_SIZE 1024
// #define MAX_CLIENTS 3
// #define MAX_GROUPS 1
// #define MAX_GROUP_MEMBERS 2
// #define MAX_MESSAGE_SIZE 20

// Shared resources
std::unordered_map<int, std::string> clients;          // Socket -> Username
std::unordered_map<std::string, std::string> users;    // Username -> Password
std::unordered_map<std::string, std::unordered_set<int>> groups; // Group -> Sockets
std::unordered_map<int, std::unordered_set<std::string>> user_groups; // Socket -> Groups
std::mutex mtx;

// Utility function to send messages
void send_message(int client_socket, const std::string &message){
    send(client_socket, message.c_str(), message.size(), 0);
}

// Broadcast a message to all connected clients
void broadcast_message(int sender_socket, const std::string &message){
    std::lock_guard<std::mutex> lock(mtx);
    auto it = clients.find(sender_socket);
    std::string sender_username = (it != clients.end()) ? it->second : "Unknown";
    for(const auto &[socket, username] : clients){
        if(socket != sender_socket){  //Skip the sender
            send_message(socket, "[Broadcast from " + sender_username + "]: " + message);
        }
    }
}

// Send a private message to a specific user
void private_message(int sender_socket, const std::string &recipient, const std::string &message){
    std::lock_guard<std::mutex> lock(mtx);
    for(const auto &[socket, username] : clients){
        if(username == recipient){
            send_message(socket, "[" + clients[sender_socket] + "]: " + message);
            return;
        }
    }
    send_message(sender_socket, "User " + recipient + " not found.");
}

// Handle group messaging
void group_message(int sender_socket, const std::string &group_name, const std::string &message){
    std::lock_guard<std::mutex> lock(mtx);
    if(groups.find(group_name) == groups.end()){
        send_message(sender_socket, "Error: Group " + group_name + " does not exist.");
        return;
    }
    if(groups[group_name].find(sender_socket) == groups[group_name].end()){
        send_message(sender_socket, "Error: You are not a member of group " + group_name + ".");
        return;
    }

    auto it = clients.find(sender_socket);
    std::string sender_username = (it != clients.end()) ? it->second : "Unknown";
    for(int member_socket : groups[group_name]){
        if(member_socket != sender_socket){
            send_message(member_socket, "[Group " + group_name + " " + sender_username + "]: " + message);
        }
    }
}

// Command processing
void handle_command(int client_socket, const std::string &message){
    if(message.size() > MAX_MESSAGE_SIZE){
        send_message(client_socket, "Error: Message size exceeds the limit of " + std::to_string(MAX_MESSAGE_SIZE) + " characters.");
        return;
    }

    std::istringstream ss(message);
    std::string command;
    ss >> command;

    if(command == "/broadcast"){
        std::string broadcast_msg;
        std::getline(ss, broadcast_msg);
        if(broadcast_msg.empty() || broadcast_msg.find_first_not_of(" \t") == std::string::npos){
            send_message(client_socket, "Error: Empty messages are not allowed.");
            return;
        }
        broadcast_message(client_socket, broadcast_msg);
    }else if(command == "/msg"){
        std::string recipient, private_msg;
        ss >> recipient;
        std::getline(ss, private_msg);
        if(private_msg.empty() || private_msg.find_first_not_of(" \t") == std::string::npos){
            send_message(client_socket, "Error: Empty messages are not allowed.");
            return;
        }
        private_message(client_socket, recipient, private_msg);
    }else if(command == "/create_group"){
        std::string group_name;
        ss >> group_name;
        if(group_name.empty()){
            send_message(client_socket, "Error: Group name cannot be empty.");
            return;
        }
        std::lock_guard<std::mutex> lock(mtx);
        if(groups.size() >= MAX_GROUPS){
            send_message(client_socket, "Error: Maximum group limit reached.");
            return;
        }
        groups[group_name] = {};
        groups[group_name].insert(client_socket);
        user_groups[client_socket].insert(group_name);
        send_message(client_socket, "Group " + group_name + " created.");
    }else if(command == "/join_group"){
        std::string group_name;
        ss >> group_name;
        std::lock_guard<std::mutex> lock(mtx);
        if(groups.find(group_name) == groups.end()){
            send_message(client_socket, "Error: Group " + group_name + " does not exist.");
        }else if(groups[group_name].size() >= MAX_GROUP_MEMBERS){
            send_message(client_socket, "Error: Group " + group_name + " has reached the maximum number of members.");
        }else{
            groups[group_name].insert(client_socket);
            send_message(client_socket, "You joined the group " + group_name + ".");
        }
    }else if(command == "/group_msg"){
        std::string group_name, group_msg;
        ss >> group_name;
        std::getline(ss, group_msg);
        if(group_msg.empty() || group_msg.find_first_not_of(" \t") == std::string::npos){
            send_message(client_socket, "Error: Empty messages are not allowed.");
            return;
        }
        group_message(client_socket, group_name, group_msg);
    }else if(command == "/leave_group"){
        std::string group_name;
        ss >> group_name;
        std::lock_guard<std::mutex> lock(mtx);
        if(groups.find(group_name) == groups.end()){
            send_message(client_socket, "Error: Group " + group_name + " does not exist.");
        }else if(groups[group_name].find(client_socket) == groups[group_name].end()){
            send_message(client_socket, "Error: You are not part of group " + group_name + ".");
        }else{
            groups[group_name].erase(client_socket);
            send_message(client_socket, "You left the group " + group_name + ".");
        }
    }else if(command == "/exit"){
        std::lock_guard<std::mutex> lock(mtx);
        clients.erase(client_socket);
        for(auto &[group, members] : groups){
            members.erase(client_socket);
        }
        auto user_groups_it = user_groups.find(client_socket);
        if(user_groups_it != user_groups.end()){
            user_groups.erase(client_socket);
        }
        close(client_socket);
    }else{
        send_message(client_socket, "Error: Unknown command.");
    }
}

// Handle client communication
void handle_client(int client_socket){
    if(clients.size() >= MAX_CLIENTS){
        send_message(client_socket, "Error: Maximum client limit reached.");
        close(client_socket);
        return;
    }

    char buffer[BUFFER_SIZE];
    std::string username;

    // Authentication
    send_message(client_socket, "Enter username: ");
    memset(buffer, 0, BUFFER_SIZE);
    recv(client_socket, buffer, BUFFER_SIZE, 0);
    username = buffer;

    send_message(client_socket, "Enter password: ");
    memset(buffer, 0, BUFFER_SIZE);
    recv(client_socket, buffer, BUFFER_SIZE, 0);
    std::string password = buffer;

    {
        std::lock_guard<std::mutex> lock(mtx);

        // Check if the username is already connected
        for(const auto &[socket, active_user] : clients){
            if(active_user == username){
                send_message(client_socket, "User " + username + " is already logged in.");
                close(client_socket);
                return;
            }
        }

        // Authenticate user
        if(users.find(username) == users.end() || users[username] != password){
            send_message(client_socket, "Authentication failed.");
            close(client_socket);
            return;
        }

        // Add client to the active clients map
        clients[client_socket] = username;
    }

    send_message(client_socket, "Welcome to the chat server!");

    // Notify others
    {
        std::lock_guard<std::mutex> lock(mtx);
        for(const auto &[socket, _] : clients){
            if(socket != client_socket){
                send_message(socket, username + " has joined the chat.");
            }
        }
    }

    // Receive messages
    while(true){
        memset(buffer, 0, BUFFER_SIZE);
        int bytes_received = recv(client_socket, buffer, BUFFER_SIZE, 0);
        if(bytes_received <= 0){
            std::lock_guard<std::mutex> lock(mtx);
            clients.erase(client_socket);
            for(auto &[group, members] : groups){
                members.erase(client_socket);
            }
            for(const auto &[socket, _] : clients){
                send_message(socket, username + " has disconnected.");
            }
            close(client_socket);
            return;
        }
        handle_command(client_socket, buffer);
    }
}

// Load users from users.txt
void load_users(const std::string &filename){
    std::ifstream file(filename);
    if(!file.is_open()){
        std::cerr << "Error opening users file." << std::endl;
        exit(1);
    }
    std::string line;
    while(std::getline(file, line)){
        std::istringstream ss(line);
        std::string username, password;
        std::getline(ss, username, ':');
        std::getline(ss, password);
        users[username] = password;
    }
    file.close();
}

int main(){
    load_users("users.txt");

    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if(server_socket < 0){
        std::cerr << "Error creating socket." << std::endl;
        return 1;
    }

    // Set the socket option to reuse the address
    int opt = 1;
    if(setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0){
        std::cerr << "Error setting socket options." << std::endl;
        return 1;
    }

    sockaddr_in server_address{}; 
    server_address.sin_family = AF_INET;
    server_address.sin_port = htons(PORT);
    server_address.sin_addr.s_addr = INADDR_ANY;

    if(bind(server_socket, (sockaddr*)&server_address, sizeof(server_address)) < 0){
        std::cerr << "Error binding socket." << std::endl;
        return 1;
    }

    if(listen(server_socket, 10) < 0){
        std::cerr << "Error listening on socket." << std::endl;
        return 1;
    }

    std::cout << "Server started, listening on port " << PORT << "..." << std::endl;

    while(true){
        sockaddr_in client_address{};
        socklen_t client_len = sizeof(client_address);
        int client_socket = accept(server_socket, (sockaddr*)&client_address, &client_len);
        if(client_socket < 0){
            std::cerr << "Error accepting client connection." << std::endl;
            continue;
        }
        std::thread(handle_client, client_socket).detach();
    }

    close(server_socket);
    return 0;
}