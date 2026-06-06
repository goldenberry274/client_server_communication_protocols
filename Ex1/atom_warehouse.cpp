#include <iostream>
#include <string>
#include <cstring>
#include <sstream>
#include <map>
#include <vector>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/select.h>

#define MAX_ATOMS 1000000000000000000LL
#define BUFFER_SIZE 1024

using namespace std;

struct AtomWarehouse {
    unsigned int carbon = 0;
    unsigned int oxygen = 0;
    unsigned int hydrogen = 0;
};

void send_message(int client_sock, const string& msg) {
    send(client_sock, msg.c_str(), msg.length(), 0);
}
void print_status(AtomWarehouse& warehouse){
    cout << "[Warehouse Status] "
     << "CARBON = " << warehouse.carbon << ", "
     << "OXYGEN = " << warehouse.oxygen << ", "
     << "HYDROGEN = " << warehouse.hydrogen << endl;
}
void process_command(const string& command, int client_sock, AtomWarehouse& warehouse) {
    stringstream ss(command);
    string cmd, atom;
    unsigned int amount;

    ss >> cmd >> atom >> amount;

    if (cmd != "ADD" || ss.fail()) {
        send_message(client_sock, "ERROR: Invalid command format\n");
        return;
    }

    if (atom == "CARBON") {
        if (warehouse.carbon + amount > MAX_ATOMS)
            send_message(client_sock, "ERROR: Too many CARBON atoms\n");
        else {
            warehouse.carbon += amount;
            send_message(client_sock, "OK: CARBON = " + to_string(warehouse.carbon) + "\n");
            print_status(warehouse);
        }
    } else if (atom == "OXYGEN") {
        if (warehouse.oxygen + amount > MAX_ATOMS)
            send_message(client_sock, "ERROR: Too many OXYGEN atoms\n");
        else {
            warehouse.oxygen += amount;
            send_message(client_sock, "OK: OXYGEN = " + to_string(warehouse.oxygen) + "\n");
            print_status(warehouse);
        }
    } else if (atom == "HYDROGEN") {
        if (warehouse.hydrogen + amount > MAX_ATOMS)
            send_message(client_sock, "ERROR: Too many HYDROGEN atoms\n");
        else {
            warehouse.hydrogen += amount;
            send_message(client_sock, "OK: HYDROGEN = " + to_string(warehouse.hydrogen) + "\n");
            print_status(warehouse);
        }
    } else {
        send_message(client_sock, "ERROR: Unknown atom type\n");
    }
}

int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " <port>" << endl;
        return 1;
    }

    int port = stoi(argv[1]);
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        return 1;
    }

    if (listen(server_sock, 5) < 0) {
        perror("Listen failed");
        return 1;
    }

    cout << "Server listening on port " << port << endl;

    fd_set master_set, read_fds;
    int fdmax = server_sock;
    FD_ZERO(&master_set);
    FD_SET(server_sock, &master_set);

    AtomWarehouse warehouse;

    while (true) {
        read_fds = master_set;

        if (select(fdmax + 1, &read_fds, nullptr, nullptr, nullptr) == -1) {
            perror("select");
            exit(4);
        }

        for (int i = 0; i <= fdmax; ++i) {
            if (FD_ISSET(i, &read_fds)) {
                if (i == server_sock) {
                    int newfd = accept(server_sock, nullptr, nullptr);
                    if (newfd == -1) {
                        perror("accept");
                    } else {
                        FD_SET(newfd, &master_set);
                        if (newfd > fdmax) fdmax = newfd;
                        cout << "New connection accepted (fd=" << newfd << ")" << endl;
                    }
                } else {
                    char buffer[BUFFER_SIZE];
                    memset(buffer, 0, BUFFER_SIZE);
                    int nbytes = recv(i, buffer, sizeof(buffer), 0);
                    if (nbytes <= 0) {
                        close(i);
                        FD_CLR(i, &master_set);
                        cout << "Connection closed (fd=" << i << ")" << endl;
                    } else {
                        string cmd(buffer);
                        process_command(cmd, i, warehouse);
                    }
                }
            }
        }
    }

    close(server_sock);
    return 0;
}
