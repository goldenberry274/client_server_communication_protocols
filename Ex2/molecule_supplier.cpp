#include <iostream>
#include <string>
#include <cstring>
#include <sstream>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/select.h>

#define BUFFER_SIZE 1024
#define MAX_ATOMS 1000000000000000000LL

using namespace std;

struct AtomWarehouse {
    unsigned int carbon = 0;
    unsigned int oxygen = 0;
    unsigned int hydrogen = 0;
};

void send_tcp(int sock, const string& msg) {
    send(sock, msg.c_str(), msg.length(), 0);
}

void process_tcp_command(const string& command, int sock, AtomWarehouse& w) {
    stringstream ss(command);
    string cmd, type;
    unsigned int count;
    ss >> cmd >> type >> count;

    if (cmd != "ADD" || ss.fail() || count < 0) {
        send_tcp(sock, "ERROR: Invalid format\n");
        return;
    }

    if (type == "CARBON") {
        if (w.carbon + count > MAX_ATOMS)
            send_tcp(sock, "ERROR: Too many CARBON atoms\n");
        else {
            w.carbon += count;
            send_tcp(sock, "OK: CARBON = " + to_string(w.carbon) + "\n");
        }
    } else if (type == "OXYGEN") {
        if (w.oxygen + count > MAX_ATOMS)
            send_tcp(sock, "ERROR: Too many OXYGEN atoms\n");
        else {
            w.oxygen += count;
            send_tcp(sock, "OK: OXYGEN = " + to_string(w.oxygen) + "\n");
        }
    } else if (type == "HYDROGEN") {
        if (w.hydrogen + count > MAX_ATOMS)
            send_tcp(sock, "ERROR: Too many HYDROGEN atoms\n");
        else {
            w.hydrogen += count;
            send_tcp(sock, "OK: HYDROGEN = " + to_string(w.hydrogen) + "\n");
        }
    } else
        send_tcp(sock, "ERROR: Unknown atom type\n");

    cout << "[Warehouse] C=" << w.carbon << ", O=" << w.oxygen << ", H=" << w.hydrogen << endl;
}

void process_udp_command(const string& command, int udp_sock, sockaddr_in& client, socklen_t len, AtomWarehouse& w) {
    stringstream ss(command);
    string cmd, molecule;
    unsigned int count;
    string resp = "Request granted";
    ss >> cmd >> molecule >> count;
    if (cmd != "DELIVER" || ss.fail()) {
        resp = "ERROR: Unknown command\n";
        sendto(udp_sock, resp.c_str(), resp.size(), 0, (sockaddr*)&client, len);
        return;
    }
    if (molecule == "WATER") {
        if (w.hydrogen >= 2 * count && w.oxygen >= 1 * count) {
            w.hydrogen -= 2 * count;
            w.oxygen -= 1 * count;
            resp = "OK: WATER delivered\n";
        } else resp = "ERROR: Not enough atoms\n";
    } else if (molecule == "CARBON_DIOXIDE") {
        if (w.carbon >= 1 * count && w.oxygen >= 2 * count) {
            w.carbon -= 1 * count;
            w.oxygen -= 2 * count;
            resp = "OK: CARBON DIOXIDE delivered\n";
        } else resp = "ERROR: Not enough atoms\n";
    } else if (molecule == "ALCOHOL") {
        if (w.carbon >= 2 * count && w.hydrogen >= 6 * count && w.oxygen >= 1 * count) {
            w.carbon -= 2 * count; w.hydrogen -= 6 * count; w.oxygen -= 1 * count;
            resp = "OK: ALCOHOL delivered\n";
        } else resp = "ERROR: Not enough atoms\n";
    } else if (molecule == "GLUCOSE") {
        if (w.carbon >= 6 * count && w.hydrogen >= 12 * count && w.oxygen >= 6 * count) {
            w.carbon -= 6 * count; w.hydrogen -= 12 * count; w.oxygen -= 6 * count;
            resp = "OK: GLUCOSE delivered\n";
        } else resp = "ERROR: Not enough atoms\n";
    } else {
        resp = "ERROR: Unknown command\n";
    }

    sendto(udp_sock, resp.c_str(), resp.size(), 0, (sockaddr*)&client, len);
    cout << "[UDP] " << cmd << " → " << resp;
    cout << "[Warehouse] C=" << w.carbon << ", O=" << w.oxygen << ", H=" << w.hydrogen << endl;
}


int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <TCP_PORT> <UDP_PORT>\n";
        return 1;
    }

    int tcp_port = stoi(argv[1]);
    int udp_port = stoi(argv[2]);

    int tcp_sock = socket(AF_INET, SOCK_STREAM, 0);
    int udp_sock = socket(AF_INET, SOCK_DGRAM, 0);

    if (tcp_sock < 0 || udp_sock < 0) {
        perror("Socket creation failed");
        return 1;
    }

    sockaddr_in tcp_addr{}, udp_addr{};
    tcp_addr.sin_family = AF_INET;
    tcp_addr.sin_addr.s_addr = INADDR_ANY;
    tcp_addr.sin_port = htons(tcp_port);

    udp_addr.sin_family = AF_INET;
    udp_addr.sin_addr.s_addr = INADDR_ANY;
    udp_addr.sin_port = htons(udp_port);

    if (bind(tcp_sock, (sockaddr*)&tcp_addr, sizeof(tcp_addr)) < 0) {
        perror("TCP bind failed");
        return 1;
    }

    if (bind(udp_sock, (sockaddr*)&udp_addr, sizeof(udp_addr)) < 0) {
        perror("UDP bind failed");
        return 1;
    }

    listen(tcp_sock, 5);
    cout << "Server running - TCP on port " << tcp_port << ", UDP on port " << udp_port << endl;

    fd_set master, read_fds;
    FD_ZERO(&master);
    FD_SET(tcp_sock, &master);
    FD_SET(udp_sock, &master);
    int fdmax = max(tcp_sock, udp_sock);

    AtomWarehouse warehouse;

    while (true) {
        read_fds = master;
        if (select(fdmax + 1, &read_fds, nullptr, nullptr, nullptr) == -1) {
            perror("select");
            break;
        }

        for (int i = 0; i <= fdmax; ++i) {
            if (!FD_ISSET(i, &read_fds)) continue;

            if (i == tcp_sock) {
                int newfd = accept(tcp_sock, nullptr, nullptr);
                if (newfd >= 0) {
                    FD_SET(newfd, &master);
                    if (newfd > fdmax) fdmax = newfd;
                    cout << "[TCP] New connection accepted (fd=" << newfd << ")" << endl;
                }
            } else if (i == udp_sock) {
                sockaddr_in client{};
                socklen_t len = sizeof(client);
                char buf[BUFFER_SIZE] = {0};
                recvfrom(udp_sock, buf, sizeof(buf), 0, (sockaddr*)&client, &len);
                process_udp_command(string(buf), udp_sock, client, len, warehouse);
            } else {
                char buffer[BUFFER_SIZE] = {0};
                int nbytes = recv(i, buffer, sizeof(buffer), 0);
                if (nbytes <= 0) {
                    close(i);
                    FD_CLR(i, &master);
                    cout << "[TCP] Connection closed (fd=" << i << ")" << endl;
                } else {
                    process_tcp_command(string(buffer), i, warehouse);
                }
            }
        }
    }

    close(tcp_sock);
    close(udp_sock);
    return 0;
}

