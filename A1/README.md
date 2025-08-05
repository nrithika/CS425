# Chat Server

## Features Implemented
- **Client-Server Communication:** Implemented a server that accepts multiple client connections using socket programming.
- **Client-to-Client Direct Messaging:** The system supports group messaging but does not allow direct messaging between clients.
- **Message Broadcasting:** Clients can send messages to all members of a group.
- **Group Management:** Clients can create, join, and leave groups.
- **Client Disconnection Handling:** When a client disconnects, they are removed from all groups they were previously part of.
- **Synchronization:** Proper synchronization was implemented to handle concurrent access to shared resources (e.g., group membership).

## Features Not Implemented
- **Advanced Security Measures:** No encryption or authentication of messages was implemented.

## Design Decisions

- **Thread vs Process for Each Connection:** 
  We chose to use threads for handling each client connection rather than processes. The reasoning for this choice is as follows:
  - Threads are lightweight compared to processes, making them more efficient for handling multiple clients.
  - Each client connection is independent and can be handled concurrently using threads.
  - Creating new processes for each client would introduce significant overhead in terms of system resources and memory usage.
  
- **Managing Groups and Client Disconnections:**
  - When a client disconnects, they are **removed from all groups** they were previously part of. This prevents stale group memberships, maintaining the integrity of the group data. Also, it avoids sending messages to non-existent members in a group.
  - There was no restriction implemented on creating a group with the same name again or joining a group with the same name again because the new group created with the same name might serve different functionaties and have different set of users.

- **Synchronization:**
  Synchronization was essential due to shared resources accessed concurrently. The main resources requiring synchronization are:
  - clients map: Stores active client sockets and usernames. It is updated when a client connects or disconnects.
  - groups map: Stores groups and their member sockets. It is modified when users join/leave a group and when messages are sent.
  A mutex is used to protect these shared resources from race conditions, ensuring safe access in a multithreaded environment.

## Implementation

### Global Definitions & Shared Resources:

- **Constants**:
  - **MAX_CLIENTS**: The maximum number of simultaneous client connections (set to 1000).
  - **MAX_GROUPS**: The maximum number of groups that can be created (set to 300).
  - **MAX_GROUP_MEMBERS**: The maximum number of members per group (set to 500).
  - **MAX_MESSAGE_SIZE**: The maximum size for each message (set to 1024 characters).

- **Shared Resources**:
  - **clients**: A mapping from client sockets to usernames. It stores the usernames of clients that are currently connected to the server.
  - **users**: A mapping from usernames to passwords for user authentication. This stores the user credentials loaded from the `users.txt` file.
  - **groups**: A mapping from group names to sets of socket connections, representing which clients belong to which groups.
  - **user_groups**: A mapping from client sockets to sets of group names they are part of, helping to track which groups a user has joined.
  - **Mutex mtx**: Protects access to shared resources, ensuring thread safety when multiple clients interact with the server concurrently.

### Utility Functions:

- **send_message(int client_socket, const std::string &message)**: A helper function to send a message to a specified client. This is a simple send call using the client's socket.

### Message Handling:

- **broadcast_message(int sender_socket, const std::string &message)**:
  - Broadcasts a message to all connected clients except the sender.
  - Uses a lock to ensure thread safety while accessing the shared clients map. It sends the message prefixed by the sender's username.

- **private_message(int sender_socket, const std::string &recipient, const std::string &message)**:
  - Sends a private message to a specific user (identified by their username).
  - If the recipient is not found, it sends an error message back to the sender.

- **group_message(int sender_socket, const std::string &group_name, const std::string &message)**:
  - Sends a message to all members of a group.
  - Checks if the sender is part of the group and sends the message to all other members.
  - If the group doesn't exist or the sender isn't part of the group, it sends an error message.

### Command Handling:
The server recognizes several commands that clients can send:

- **/broadcast <message>**: Sends a message to all clients in the server. This is a public message broadcast.
- **/msg <recipient> <message>**: Sends a private message to the user specified by the recipient.
- **/create_group <group_name>**: Creates a new group with the specified name. The client who creates the group is automatically added to it.
- **/join_group <group_name>**: Allows a client to join an existing group. If the group exists and isn't full, the client is added to the group.
- **/group_msg <group_name> <message>**: Sends a message to all members of the specified group.
- **/leave_group <group_name>**: Allows a client to leave a group they are a part of. If they aren't a member, an error is returned.
- **/exit**: Logs the user out and removes them from all groups. The connection is then closed.

### Client Handling (Main Thread Functionality):

- **handle_client(int client_socket)**:
  - Manages the communication with a connected client.
  - First authenticates the client based on the username and password.
  - If authentication is successful, it adds the client to the list of active clients.
  - The server enters a loop to continuously listen for commands from the client. When a message is received, it is passed to the handle_command function for processing.
  - The client can send messages, join groups, or exit the session.
  - When the client disconnects, it removes the client from the server's active list and all groups they were part of.

### User Authentication:

- **load_users(const std::string &filename)**:
  - Loads user credentials from a file (`users.txt`) where each line contains a username:password pair.
  - The server checks this list for valid credentials during client login.
  - If a user is not found or the password is incorrect, the client is disconnected.

### Server Initialization:

- **main()**:
  - The server starts by loading the user credentials from `users.txt`.
  - It creates a socket, binds it to the specified port (12345), and starts listening for incoming client connections.
  - For each client that connects, a new thread is spawned to handle communication with that client.
  - The server supports concurrent connections using `std::thread` for each client.

### Reusing Socket Address (`SO_REUSEADDR`):
The `SO_REUSEADDR` option allows the server to bind to a port even if the previous connection is in the `TIME_WAIT` state, enabling quicker restarts and avoiding binding errors. It ensures the server can immediately reuse the port without waiting for the socket to fully close.

### Thread Safety:
  - The **mtx** mutex ensures that the server handles multiple client connections and modifies shared resources like clients, groups, and user_groups in a thread-safe manner.
  - When a client connects or performs any action (e.g., creating a group, sending a message), the appropriate resource is locked and updated safely.

## Restrictions in the Server

- **Maximum Clients:** The server can handle up to **100 clients** at a time.
- **Maximum Groups:** The server can support **up to 30 groups** at once.
- **Maximum Members per Group:** Each group can have **up to 50 members**.
- **Message Size:** The server supports messages up to **1,000 characters** in one transmission. Length includes command length as well. 

## How to run the code

### Requirements:
- C++17 or higher.
- POSIX-compliant system (e.g., Linux).

### Compilation:

- Ensure you are in the directory containing the `server.cpp` file and the `Makefile`.
- Run the following command to compile the server:
    ```bash
    make
    ```

   This will generate an executable named `server_grp`.

### Running the Server

- To start the server, run the following command:
    ```bash
    ./server_grp
    ```
    The server will begin listening on port `12345`.

### Authentication
- The server uses a `users.txt` file to authenticate users. The file should be in the following format:
    ```bash
    username1:password1
    username2:password2
    ```
    Each user must provide a valid username and password to connect to the server.

    **Note:** Ensure that the `users.txt` file is located in the same directory as the server executable.

### Command Handling
- The server will handle only valid commands.
- Any unrecognized command will result in the message: `Unknown command`.

## Error Handling:
- **Socket Creation Error Handling**: Checks if the server socket was created successfully. If not, it logs an error and terminates the program.
- **Socket Option Error Handling**: Checks if setting the socket option (SO_REUSEADDR) is successful. If not, it logs an error and terminates the program.
- **Binding Socket Error Handling**: Checks if binding the socket to the specified address and port is successful. If not, it logs an error and terminates the program.
- **Listening on Socket Error Handling**: Checks if the server socket starts listening successfully. If not, it logs an error and terminates the program.
- **User Authentication Error Handling**: Handles invalid login attempts by checking if the user credentials match. If authentication fails, it sends an error message and closes the connection.
- **Max Clients Limit Error Handling**: Checks if the maximum client limit is reached. If the server has too many clients, it sends an error message to the client and closes the connection.
- **Max Group Limit Error Handling**: If the number of groups exceeds the maximum limit, it sends an error message to the client and prevents group creation.
- **Group Not Found Error Handling**: When a client tries to send a message to a non-existent group, it sends an error message indicating that the group doesn't exist.
- **Group Membership Error Handling**: Checks if a client is part of a group before allowing them to send messages. If not, it sends an error message and prevents sending messages to the group.
- **Message Size Exceeds Limit Error Handling**: If a message exceeds the defined size limit, it sends an error message to the client (message size includes the command size as well).
- **Socket Closure and Client Removal**: Ensures that when a client disconnects, the associated resources (like their socket and group memberships) are cleaned up, and an appropriate notification is sent to other clients.
- **Unknown Command Error Handling**: If the client sends an unknown command, the server replies with an error message indicating the command is unrecognized.
- **Empty Messages Error Handling**: If the client send an empty message either as a broadcast or privately or in group, the server replies with an error message indicating the message is empty.

## Code Flow

- **Connecting clients:**
![Project Diagram](pics/users_connected.png)

- **Broadcast message:**
![Project Diagram](pics/broadcast.png)

- **Private message:**
![Project Diagram](pics/msg.png)

- **Create group:**
![Project Diagram](pics/create_group.png)

- **Join group:**
![Project Diagram](pics/join_group.png)

- **Group message:**
![Project Diagram](pics/group_msg.png)

- **Functioning of a group:**
![Project Diagram](pics/group_functioning.png)

- **Multiple groups by single client:**
![Project Diagram](pics/multiple_grps_single_client.png)

- **Multiple groups:**
![Project Diagram](pics/multiple_grps.png)

- **Leave group:**
![Project Diagram](pics/leave_group.png)

- **Client exit:**
![Project Diagram](pics/exit.png)

- **Disconnect server:**
![Project Diagram](pics/disconnect_server.png)

- **Error handling:**
![Project Diagram](pics/error_handling.png)

- **Checking of restricted limits:**
The following was checked for a reduced case: MAX_CLIENTS 3, MAX_GROUPS 1, MAX_GROUP_MEMBERS2, MAX_MESSAGE_SIZE 20
![Project Diagram](pics/restricted_limits_tests.png)

## Testing
- We have employed correctness testing to validate the functionality of group management and message broadcasting. This includes a wide range of test cases, such as scenarios with multiple clients joining and leaving groups, ensuring that all operations execute as expected. Additionally, the tests thoroughly check that the system accurately handles error messages, providing a reliable and seamless experience for users.
- To validate the effectiveness of the system's restrictions, we implemented reduced limits by setting:  
  `#define MAX_CLIENTS 3`,  
  `#define MAX_GROUPS 1`,  
  `#define MAX_GROUP_MEMBERS 2`,  
  `#define MAX_MESSAGE_SIZE 20`.  
  This allowed us to test the system's behavior under constrained conditions, ensuring that the restrictions on clients, groups, members, and message sizes are enforced correctly.

## Challenges

- **Concurrency Bugs:** Handling concurrent client disconnections and ensuring that clients are properly removed from groups proved challenging, especially when multiple clients were interacting with the server at the same time. We solved this by implementing appropriate synchronization mechanisms around shared data structures.
- **Error Handling:** Ensuring error handling and thoroughly verifying it through repeated testing posed a significant challenge. We focused on making sure that the system responds appropriately to various error scenarios, providing clear and accurate feedback to users.

## Declaration

We hereby declare that this assignment is our original work and we did not indulge in plagiarism. All sources, references, and contributions from others have been appropriately acknowledged.

## Sources Referred

- YouTube tutorials for understanding key concepts and implementation techniques.
- Stack Overflow for troubleshooting and resolving specific coding issues.

## Contributors

- **Nimmala Rithika Reddy (220716)**: 50% contribution
  - Contributed to design, implemented command handling, client handling, did testing and contributedto implementation and testing sections in README.
- **Sanapala Jaswanth (220955)**: 50% contribution
  - Contributed to design, implemented messages, user authentication, did testing and contributed to features implemented, design decisions, challenges faced sections in README.

On the overall, the contributions from both are nearly equal.