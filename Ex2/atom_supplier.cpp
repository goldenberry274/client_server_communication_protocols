#include <iostream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>

#define BUFFER_SIZE 1024

using namespace std;

int connect_to_server(const string& hostname, int port) {
    int sockfd;
    struct addrinfo hints{}, *res, *p;
    string port_str = to_string(port);

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;       // Allow IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM;   // TCP

    int status = getaddrinfo(hostname.c_str(), port_str.c_str(), &hints, &res);
    if (status != 0) {
        cerr << "getaddrinfo error: " << gai_strerror(status) << endl;
        exit(1);
    }

    for (p = res; p != nullptr; p = p->ai_next) {
        sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (sockfd < 0) continue;

        if (connect(sockfd, p->ai_addr, p->ai_addrlen) == 0) {
            break;  // Success
        }

        close(sockfd);
    }

    if (p == nullptr) {
        cerr << "ERROR: Could not connect to server\n";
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

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <server_ip_or_hostname> <port>\n";
        return 1;
    }

    string hostname = argv[1];
    int port = stoi(argv[2]);

    int sockfd = connect_to_server(hostname, port);
    interact_with_server(sockfd);
    close(sockfd);

    return 0;
}
