#include <iostream>
#include <string>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/un.h>

#define BUFFER_SIZE 1024

using namespace std;

int main(int argc, char* argv[]) {
    string ip_address;
    string uds_path;
    int udp_port = -1;

    int opt;
    while ((opt = getopt(argc, argv, "P:T:f:")) != -1) {
        switch (opt) {
            case 'P':
                ip_address = optarg;
                break;
            case 'T':
                udp_port = atoi(optarg);
                break;
            case 'f':
                uds_path = optarg;
                break;
            default:
                cerr << "Usage: " << argv[0] << " -P <ip_address> -T <port> | -f <uds_socket_path>\n";
                return 1;
        }
    }

    bool using_udp = (!ip_address.empty() && udp_port != -1);
    bool using_uds = !uds_path.empty();

    if ((using_udp && using_uds) || (!using_udp && !using_uds)) {
        cerr << "ERROR: Provide either both -P and -T for UDP or -f for UDS (not both).\n";
        return 1;
    }

    int sockfd;
    string input;
    char buffer[BUFFER_SIZE];

    if (using_udp) {
        // --- UDP INET with getaddrinfo ---
        sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sockfd < 0) {
            perror("socket");
            return 1;
        }

        addrinfo hints{}, *res;
        memset(&hints, 0, sizeof(hints));
        hints.ai_family = AF_INET;
        hints.ai_socktype = SOCK_DGRAM;

        string port_str = to_string(udp_port);
        int status = getaddrinfo(ip_address.c_str(), port_str.c_str(), &hints, &res);
        if (status != 0) {
            cerr << "getaddrinfo: " << gai_strerror(status) << endl;
            return 1;
        }

        cout << "Connected to server at " << ip_address << ":" << udp_port << " via UDP\n";
        cout << "Type 'exit' to quit.\n";

        while (true) {
            cout << "> ";
            getline(cin, input);
            if (input == "exit") break;

            if (sendto(sockfd, input.c_str(), input.size(), 0, res->ai_addr, res->ai_addrlen) < 0) {
                perror("sendto");
                continue;
            }

            memset(buffer, 0, BUFFER_SIZE);
            sockaddr_storage recv_addr;
            socklen_t recv_len = sizeof(recv_addr);
            int n = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                             (sockaddr*)&recv_addr, &recv_len);
            if (n < 0) {
                perror("recvfrom");
                continue;
            }

            cout << "[Server] " << buffer << endl;
        }

        freeaddrinfo(res);
        close(sockfd);

    } else {
        // --- UDS DATAGRAM ---
        string client_path = "/tmp/uds_client_" + to_string(getpid());

        cout << "UDS datagram client\n";
        sockfd = socket(AF_UNIX, SOCK_DGRAM, 0);
        if (sockfd < 0) {
            perror("socket");
            return 1;
        }

        sockaddr_un client_addr{};
        client_addr.sun_family = AF_UNIX;
        strncpy(client_addr.sun_path, client_path.c_str(), sizeof(client_addr.sun_path) - 1);
        unlink(client_path.c_str());
        if (bind(sockfd, (sockaddr*)&client_addr, sizeof(client_addr)) < 0) {
            perror("bind");
            return 1;
        }

        sockaddr_un server_addr{};
        server_addr.sun_family = AF_UNIX;
        strncpy(server_addr.sun_path, uds_path.c_str(), sizeof(server_addr.sun_path) - 1);

        cout << "Connected to server at: " << uds_path << "\n";
        cout << "Type 'exit' to quit.\n";

        while (true) {
            cout << "> ";
            getline(cin, input);
            if (input == "exit") break;

            if (sendto(sockfd, input.c_str(), input.size(), 0,
                       (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
                perror("sendto");
                continue;
            }

            memset(buffer, 0, BUFFER_SIZE);
            sockaddr_un sender_addr{};
            socklen_t addr_len = sizeof(sender_addr);
            int n = recvfrom(sockfd, buffer, BUFFER_SIZE - 1, 0,
                             (sockaddr*)&sender_addr, &addr_len);
            if (n < 0) {
                perror("recvfrom");
                continue;
            }

            cout << "[Server] " << buffer << endl;
        }

        close(sockfd);
        unlink(client_path.c_str());
    }

    return 0;
}
