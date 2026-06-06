#include <iostream>
#include <string>
#include <cstring>
#include <ctype.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <algorithm>

#define BUFFER_SIZE 1024

using namespace std;

int connect_to_server(const string& hostname, int port) {
    int sockfd;
    struct addrinfo hints{}, *res, *p;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;         // IPv4
    hints.ai_socktype = SOCK_STREAM;   // TCP

    string port_str = to_string(port);
    int status = getaddrinfo(hostname.c_str(), port_str.c_str(), &hints, &res);
    if (status != 0) {
        cerr << "getaddrinfo error: " << gai_strerror(status) << endl;
        exit(1);
    }

    // Loop through results and connect to the first we can
    for (p = res; p != nullptr; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd < 0) continue;

        if (connect(sockfd, p->ai_addr, p->ai_addrlen) == 0) {
            break;  // Successfully connected
        }

        close(sockfd);
    }

    if (p == nullptr) {
        cerr << "ERROR: Failed to connect to " << hostname << ":" << port << endl;
        freeaddrinfo(res);
        exit(1);
    }

    freeaddrinfo(res);
    return sockfd;
}

void interact_with_server(int sockfd) {
    string input;
    char buffer[BUFFER_SIZE];

    cout << "Connected to server. Type commands like:\n";
    cout << "ADD CARBON 2\nADD OXYGEN 1\nADD HYDROGEN 3\nType 'exit' to quit.\n\n";

    while (true) {
        cout << "> ";
        getline(cin, input);

        if (input == "exit") break;

        if (send(sockfd, input.c_str(), input.length(), 0) < 0) {
            perror("ERROR writing to socket");
            break;
        }

        memset(buffer, 0, BUFFER_SIZE);
        int n = recv(sockfd, buffer, BUFFER_SIZE - 1, 0);
        if (n <= 0) {
            cout << "Connection closed by server.\n";
            break;
        }

        cout << "[Server] " << buffer;
    }
}

int connect_to_uds(const string& uds_file_path) {
    int sockfd;
    struct sockaddr_un serv_addr;

    sockfd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("ERROR opening socket");
        exit(1);
    }

    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sun_family = AF_UNIX;

    if (uds_file_path.empty()) {
        cerr << "ERROR: Empty UDS file path\n";
        exit(1);
    }
    strncpy(serv_addr.sun_path, uds_file_path.c_str(), sizeof(serv_addr.sun_path) - 1);

    if (connect(sockfd, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        perror("ERROR connecting to UDS");
        close(sockfd);
        exit(1);
    }

    return sockfd;
}

bool is_number(const string& s) {
    return !s.empty() && all_of(s.begin(), s.end(), ::isdigit);
}

int main(int argc, char* argv[]) {
    string ip_address;
    string uds_path;
    int tcp_port = -1;

    int opt;
    while ((opt = getopt(argc, argv, "P:T:f:")) != -1) {
        switch (opt) {
            case 'P':
                ip_address = optarg;
                break;
            case 'T':
                tcp_port = atoi(optarg);
                break;
            case 'f':
                uds_path = optarg;
                break;
            default:
                cerr << "Usage: " << argv[0] << " -P <ip_address> -T <tcp_port> | -f <uds_socket_path>\n";
                return 1;
        }
    }

    // Validate mutually exclusive usage
    bool using_tcp = (!ip_address.empty() && tcp_port != -1);
    bool using_uds = !uds_path.empty();

    if ((using_tcp && using_uds) || (!using_tcp && !using_uds)) {
        cerr << "ERROR: You must provide either both -P and -T for TCP mode OR -f for UDS mode, but not both.\n";
        return 1;
    }

    int sockfd;
    if (using_tcp) {
        sockfd = connect_to_server(ip_address, tcp_port);
    } else {
        sockfd = connect_to_uds(uds_path);
    }

    if (sockfd < 0) {
        cerr << "ERROR: Failed to connect.\n";
        return 1;
    }

    interact_with_server(sockfd);
    close(sockfd);
    return 0;
}
