#include <iostream>
#include <string>
#include <cstring>
#include <sstream>
#include <fstream>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <bits/stdc++.h>
#include <sys/un.h>
#include <sys/select.h>
#include <getopt.h>
#include <cstdlib>
#include <csignal>

#define BUFFER_SIZE 1024
#define MAX_ATOMS 1000000000000000000LL

using namespace std;






struct AtomWarehouse {
    unsigned int carbon = 0;
    unsigned int oxygen = 0;
    unsigned int hydrogen = 0;
};


int timeout_seconds = 0;

void alarm_handler(int) {
    cerr << "TIMEOUT: No client received input in time. Exiting.\n";
    exit(1);
}

void send_tcp(int sock, const string& msg) {
    send(sock, msg.c_str(), msg.length(), 0);
}

int write_to_save_file(string file_path, AtomWarehouse& w){
    ofstream file(file_path);
    if (file.is_open()){
    	file << "Carbon = " << w.carbon << "\n";
	file << "Oxygen = " << w.oxygen << "\n";
	file << "Hydrogen = " << w.hydrogen << "\n";
	return 0;
    }
    else
	cout << "Unable to open file" << endl;
    return 1;
}
void process_tcp_command(const string& command, int sock, AtomWarehouse& w) {
    stringstream ss(command);
    string cmd, type;
    long long count;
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

void process_uds_datagram_command(const string& command, int udp_sock, sockaddr_un client, socklen_t len, AtomWarehouse& w) {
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
int count_moluecule(const string& molecule, AtomWarehouse& w){
    int count = 0;
    int sub_carbon = 0;
    int sub_hydrogen = 0;
    int sub_oxygen = 0;
    int hydrogen = w.hydrogen;
    int oxygen = w.oxygen;
    int carbon = w.carbon;

    if (molecule == "Water"){
        sub_hydrogen = 2;
        sub_oxygen = 1;


        while (hydrogen > 0 && oxygen > 0){
            hydrogen -= sub_hydrogen;
            oxygen -= sub_oxygen;
           count++;
        }
    }
    else if (molecule == "Glucose"){
        sub_carbon = 6;
        sub_hydrogen = 12;
        sub_oxygen = 6;

        while (hydrogen > 0 && oxygen > 0 && carbon > 0){
            hydrogen -= sub_hydrogen;
            oxygen -= sub_oxygen;
            carbon -= sub_carbon;
            count++;
        }
    }
    else if (molecule == "Alcohol"){
        sub_carbon = 2;
        sub_hydrogen = 6;
        sub_oxygen = 1;
        while (hydrogen > 0 && oxygen > 0 && carbon > 0){
            hydrogen -= sub_hydrogen;
            oxygen -= sub_oxygen;
            carbon -= sub_carbon;
            count++;
        }
    }
    else if (molecule == "Carbon Dioxide"){
       sub_carbon = 1;
        sub_oxygen = 2;
        while (oxygen > 0 && carbon > 0){
            oxygen -= sub_oxygen;
            carbon -= sub_carbon;
            count++;
        }
    }
    else
        return -1;


    return count;
}

void proccess_keyboard_command(const string& cmd, AtomWarehouse& w){

    if (cmd == "GEN SOFT DRINK"){
        int drink_num = min({count_moluecule("Water",w), count_moluecule("Glucose",w),
                            count_moluecule("Carbon Dioxide", w)});
        cout << "You can create " << drink_num << " soft drinks" << endl;
    }
    else if (cmd == "GEN VODKA"){
        int drink_num = min({count_moluecule("Water",w), count_moluecule("Glucose",w),
                            count_moluecule("Alcohol", w)});
        cout << "You can create " << drink_num << " vodkas" << endl;
    }
    else if (cmd == "GEN CHAMPAGNE"){
        int drink_num = min({count_moluecule("Water",w), count_moluecule("Carbon Dioxide",w),
                            count_moluecule("Alcohol", w)});
        cout << "You can create " << drink_num << " champagnes" << endl;
    }
    else {
        cout << "Unknown drink recieved" << endl;
    }
}

int read_save_file(string filepath, AtomWarehouse& w){
    ifstream file(filepath);
    if (!file) {
        cerr << "Failed to open file.\n";
        return 1;
    }

    string name;
    char eq;
    long long value; 

    long long carbon = 0, oxygen = 0, hydrogen = 0;
    while (file >> name >> eq >> value) {
        if (name == "Carbon") {
            carbon = value;
        } else if (name == "Oxygen") {
            oxygen = value;
        } else if (name == "Hydrogen") {
            hydrogen = value;
        }
    }
    w.carbon = carbon;
    w.oxygen = oxygen;
    w.hydrogen = hydrogen;
    cout << "Carbon: " << w.carbon << endl;
    cout << "Oxygen: " << w.oxygen << endl;
    cout << "Hydrogen: " << w.hydrogen << endl;

    return 0;
}


int main(int argc, char* argv[]) {

    int tcp_port = -1, udp_port = -1;
    string uds_stream_path = "";
    string uds_datagram_path = "";
    string bar_state_file_path = "";
    AtomWarehouse warehouse;

    const struct option long_options[] = {
        {"tcp-port", required_argument, 0, 'T'},
        {"udp-port", required_argument, 0, 'U'},
        {"timeout",  required_argument, 0, 't'},
        {"oxygen",   required_argument, 0, 'o'},
        {"carbon",   required_argument, 0, 'c'},
        {"hydrogen", required_argument, 0, 'h'},
        {0, 0, 0, 0}
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "T:U:t:o:c:h:s:d:f:", long_options, NULL)) != -1) {
        switch (opt) {
            case 'T': tcp_port = atoi(optarg); break;
            case 'U': udp_port = atoi(optarg); break;
            case 't': timeout_seconds = atoi(optarg); break;
            case 'o': warehouse.oxygen = atoll(optarg); break;
            case 'c': warehouse.carbon = atoll(optarg); break;
            case 'h': warehouse.hydrogen = atoll(optarg); break;
            case 's': uds_stream_path = optarg; break;
	    case 'd': uds_datagram_path = optarg; break;
	    case 'f': bar_state_file_path = optarg; break;
            default:
                cerr << "Usage: ./molecule_supplier -T <tcp> -U <udp> [options] -s <UDS stream file path> -d <UDS datagram filepath> -f <file path>\n";
                return 1;
        }
    }

    if (tcp_port == -1 || udp_port == -1) {
        cerr << "ERROR: TCP and UDP ports are required!\n";
        return 1;
    }
    if (uds_stream_path.empty() || uds_datagram_path.empty()){
        cerr << "Empty path for unix stream or unix datagram" << endl;
        return 1;
    }
    if (!bar_state_file_path.empty()){
        read_save_file(bar_state_file_path, warehouse);
    }
    if (timeout_seconds > 0) {
        signal(SIGALRM, alarm_handler);
        alarm(timeout_seconds);
    }

    int tcp_sock = socket(AF_INET, SOCK_STREAM, 0);
    int udp_sock = socket(AF_INET, SOCK_DGRAM, 0);
    int stream_sock = socket(AF_UNIX, SOCK_STREAM, 0);
    int dgram_sock = socket(AF_UNIX, SOCK_DGRAM, 0);

    sockaddr_in tcp_addr{}, udp_addr{};
    tcp_addr.sin_family = AF_INET;
    tcp_addr.sin_addr.s_addr = INADDR_ANY;
    tcp_addr.sin_port = htons(tcp_port);

    udp_addr.sin_family = AF_INET;
    udp_addr.sin_addr.s_addr = INADDR_ANY;
    udp_addr.sin_port = htons(udp_port);

    sockaddr_un unix_stream_addr = {};
    unix_stream_addr.sun_family = AF_UNIX;
    strncpy(unix_stream_addr.sun_path, uds_stream_path.c_str(), sizeof(unix_stream_addr.sun_path) -1);
    unix_stream_addr.sun_path[sizeof(unix_stream_addr.sun_path) - 1] = '\0';

    sockaddr_un unix_datagram_addr = {};
    unix_datagram_addr.sun_family = AF_UNIX;
    cout << "Uds datagram path: " << uds_datagram_path.c_str() << endl;
    strncpy(unix_datagram_addr.sun_path, uds_datagram_path.c_str(), sizeof(unix_datagram_addr.sun_path) -1);
    unix_datagram_addr.sun_path[sizeof(unix_datagram_addr.sun_path) - 1] = '\0';

    bind(tcp_sock, (sockaddr*)&tcp_addr, sizeof(tcp_addr));
    bind(udp_sock, (sockaddr*)&udp_addr, sizeof(udp_addr));
    
    unlink(uds_stream_path.c_str());
    if(bind(stream_sock, (sockaddr*)&unix_stream_addr, sizeof(unix_stream_addr)) == -1){
       cerr << "Bind stream_sock" << endl;
       return 1;
    }
    if (listen(stream_sock, SOMAXCONN) == -1){
       cerr << "Listen stream_sock" << endl;
       return 1;
    }

    unlink(uds_datagram_path.c_str());
    if (bind(dgram_sock, (sockaddr*)&unix_datagram_addr, sizeof(unix_datagram_addr)) == -1){
       cerr << "Bind dgram_sock" << endl;
       return 1;
    }
    

    listen(tcp_sock, 5);
    
    cout << "Server running - TCP on " << tcp_port << ", UDP on " << udp_port << endl;
    cout << "UNIX socket - UDS steam on " << uds_stream_path << ", UDS datagram on " << uds_datagram_path << endl; 
    fd_set master, read_fds;
    FD_ZERO(&master);
    FD_SET(tcp_sock, &master);
    FD_SET(udp_sock, &master);
    FD_SET(STDIN_FILENO, &master);
    FD_SET(stream_sock, &master);
    FD_SET(dgram_sock, &master);
    int maxfd = max(max(max(tcp_sock, udp_sock), max(stream_sock, STDIN_FILENO)), dgram_sock);

while (true) {
    read_fds = master;
    if (select(maxfd + 1, &read_fds, nullptr, nullptr, nullptr) == -1) {
        perror("select");
        break;
    }

    for (int i = 0; i <= maxfd; ++i) {
        if (!FD_ISSET(i, &read_fds)) continue;

        if (i == tcp_sock) {
            int newfd = accept(tcp_sock, nullptr, nullptr);
            if (newfd >= 0) {
                FD_SET(newfd, &master);
                if (newfd > maxfd) maxfd = newfd;
                cout << "[TCP] New connection accepted (fd=" << newfd << ")" << endl;
            }
        } else if (i == udp_sock) {
            sockaddr_in client{};
            socklen_t len = sizeof(client);
            char buf[BUFFER_SIZE] = {0};
            recvfrom(udp_sock, buf, sizeof(buf), 0, (sockaddr*)&client, &len);
            process_udp_command(string(buf), udp_sock, client, len, warehouse);
            write_to_save_file(bar_state_file_path, warehouse);
        } else if (i == stream_sock) {
            int newfd = accept(stream_sock, nullptr, nullptr);
            if (newfd >= 0) {
                FD_SET(newfd, &master);
                if (newfd > maxfd) maxfd = newfd;
                cout << "[UDS-STREAM] New connection accepted (fd=" << newfd << ")" << endl;
            }
        } else if (i == dgram_sock) {
            sockaddr_un client{};
            socklen_t len = sizeof(client);
            char buf[BUFFER_SIZE] = {0};
            recvfrom(dgram_sock, buf, sizeof(buf), 0, (sockaddr*)&client, &len);
            process_uds_datagram_command(string(buf), dgram_sock, client, len, warehouse);
            write_to_save_file(bar_state_file_path, warehouse);
        } else if (i == STDIN_FILENO) {
            char buf[BUFFER_SIZE] = {0};
            if (fgets(buf, sizeof(buf), stdin) != NULL) {
                buf[strcspn(buf, "\n")] = '\0'; // remove newline
                proccess_keyboard_command(buf, warehouse);
            }
        } else {
            // Handles TCP and UDS-STREAM active connections
            char buffer[BUFFER_SIZE] = {0};
            int nbytes = recv(i, buffer, sizeof(buffer), 0);
            if (nbytes <= 0) {
                close(i);
                FD_CLR(i, &master);
                cout << "[TCP/UDS-STREAM] Connection closed (fd=" << i << ")" << endl;
            } else {
                process_tcp_command(string(buffer), i, warehouse);  // You could route this based on fd origin
                write_to_save_file(bar_state_file_path, warehouse);
            }
        }
    }
}
    close(tcp_sock);
    close(udp_sock);
    return 0;


}
