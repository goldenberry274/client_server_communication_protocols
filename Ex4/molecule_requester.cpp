#include <iostream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>

#define BUFFER_SIZE 1024

using namespace std;

int main(int argc, char* argv[]) {
    if (argc != 3) {
        cerr << "Usage: " << argv[0] << " <server_ip_or_hostname> <port>\n";
        return 1;
    }

    string hostname = argv[1];
    string port_str = argv[2];

    // יצירת סוקט UDP
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("ERROR opening socket");
        return 1;
    }

    // שימוש ב-getaddrinfo
    struct addrinfo hints{}, *res, *p;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;         // IPv4
    hints.ai_socktype = SOCK_DGRAM;    // UDP

    int status = getaddrinfo(hostname.c_str(), port_str.c_str(), &hints, &res);
    if (status != 0) {
        cerr << "getaddrinfo error: " << gai_strerror(status) << endl;
        return 1;
    }

    // ננסה את הכתובות עד שנמצא תקינה
    sockaddr_storage server_addr{};
    socklen_t server_len;
    for (p = res; p != nullptr; p = p->ai_next) {
        if (p->ai_family == AF_INET && p->ai_socktype == SOCK_DGRAM) {
            memcpy(&server_addr, p->ai_addr, p->ai_addrlen);
            server_len = p->ai_addrlen;
            break;
        }
    }

    if (p == nullptr) {
        cerr << "Failed to resolve server address\n";
        freeaddrinfo(res);
        return 1;
    }

    freeaddrinfo(res);

    cout << "Connected to server at " << hostname << ":" << port_str << " via UDP\n";
    cout << "Type molecule delivery commands (e.g., DELIVER WATER)\n";
    cout << "Type 'exit' to quit.\n\n";

    string input;
    char buffer[BUFFER_SIZE];

    while (true) {
        cout << "> ";
        getline(cin, input);
        if (input == "exit") break;

        // שליחת הבקשה
        if (sendto(sockfd, input.c_str(), input.length(), 0,
                   (struct sockaddr*)&server_addr, server_len) < 0) {
            perror("ERROR sending UDP packet");
            continue;
        }

        // קבלת תגובה מהשרת
        memset(buffer, 0, BUFFER_SIZE);
        int n = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                         (struct sockaddr*)&server_addr, &server_len);
        if (n < 0) {
            perror("ERROR receiving UDP response");
            continue;
        }

        cout << "[Server] " << buffer;
    }

    close(sockfd);
    return 0;
}
