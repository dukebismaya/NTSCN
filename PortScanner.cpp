/**
 * @file PortScanner.cpp
 * @author Bismaya Jyoti Dalei (bismaya.xyz)
 * @brief Implementation of the port scanner.
 * @version 0.2
 * @date 2026-06-10
 */

#include "PortScanner.hpp"
#include <iostream>
#include <algorithm>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <poll.h>
    #include <errno.h>
    #include <cstring>
#endif

PortScanner::PortScanner(const std::string& ip, ScanType type) 
    : target_ip_(ip), scan_type_(type) {
    
    // Windows requires WSA API initialization
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "[-] WSAStartup failed.\n";
    }
#endif
}

PortScanner::~PortScanner() {
#ifdef _WIN32
    WSACleanup();
#endif
}

bool PortScanner::start_scan(uint16_t start_port, uint16_t end_port, ThreadPool& pool) {
    // Resolve hostname to IPv4 string
    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = (scan_type_ == ScanType::TCP_CONNECT) ? SOCK_STREAM : SOCK_DGRAM;
    
    if (getaddrinfo(target_ip_.c_str(), nullptr, &hints, &res) == 0) {
        struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;
        char ipstr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(ipv4->sin_addr), ipstr, INET_ADDRSTRLEN);
        target_ip_ = ipstr;
        freeaddrinfo(res);
    } else {
        std::cerr << "[-] Failed to resolve hostname: " << target_ip_ << "\n";
        return false;
    }

    for (uint32_t p = start_port; p <= end_port; ++p) {
        pool.submit([this, p]() {
            this->scan_task(static_cast<uint16_t>(p));
        });
    }

    return true;
}

std::vector<uint16_t> PortScanner::get_open_ports() const {
    std::vector<uint16_t> sorted_ports = open_ports_;
    std::sort(sorted_ports.begin(), sorted_ports.end());
    return sorted_ports;
}

void PortScanner::scan_task(uint16_t port) {
    if (abort_flag_) return;

    bool is_open = false;
    if (scan_type_ == ScanType::TCP_CONNECT) {
        is_open = tcp_connect_scan(port);
    } else if (scan_type_ == ScanType::UDP) {
        is_open = udp_scan(port);
    }

    if (is_open) {
        {
            std::lock_guard<std::mutex> lock(results_mutex_);
            open_ports_.push_back(port);
        }
        {
            std::lock_guard<std::mutex> lock(output_mutex_);
            std::cout << "[+] Port " << port << (scan_type_ == ScanType::UDP ? "/udp" : "/tcp") << " is OPEN\n";
        }
    }
}

bool PortScanner::tcp_connect_scan(uint16_t port) {
#ifdef _WIN32
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) return false;
    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);
#else
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return false;
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);
#endif

    sockaddr_in target;
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    inet_pton(AF_INET, target_ip_.c_str(), &target.sin_addr);

    int result = connect(sock, (struct sockaddr*)&target, sizeof(target));
    bool is_open = false;

#ifdef _WIN32
    if (result == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK) {
        fd_set fdwrite;
        FD_ZERO(&fdwrite);
        FD_SET(sock, &fdwrite);
        timeval tv = {0, 500000}; // 500 ms

        if (select(0, NULL, &fdwrite, NULL, &tv) > 0) {
            int so_error = 0;
            int len = sizeof(so_error);
            getsockopt(sock, SOL_SOCKET, SO_ERROR, (char*)&so_error, &len);
            if (so_error == 0) is_open = true;
        }
    } else if (result == 0) {
        is_open = true;
    }
    closesocket(sock);
#else
    if (result < 0 && errno == EINPROGRESS) {
        struct pollfd pfd;
        pfd.fd = sock;
        pfd.events = POLLOUT;
        
        if (poll(&pfd, 1, 500) > 0) { // 500 ms timeout
            int so_error = 0;
            socklen_t len = sizeof(so_error);
            getsockopt(sock, SOL_SOCKET, SO_ERROR, &so_error, &len);
            if (so_error == 0) is_open = true;
        }
    } else if (result == 0) {
        is_open = true;
    }
    close(sock);
#endif

    return is_open;
}

bool PortScanner::udp_scan(uint16_t port) {
#ifdef _WIN32
    SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock == INVALID_SOCKET) return false;
    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);
#else
    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock < 0) return false;
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);
#endif

    sockaddr_in target;
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    inet_pton(AF_INET, target_ip_.c_str(), &target.sin_addr);

    // Send empty payload
    const char payload[] = "";
    sendto(sock, payload, 0, 0, (struct sockaddr*)&target, sizeof(target));

    bool is_open = false;

#ifdef _WIN32
    fd_set fdread;
    FD_ZERO(&fdread);
    FD_SET(sock, &fdread);
    timeval tv = {0, 500000}; // 500 ms

    int ret = select(0, &fdread, NULL, NULL, &tv);
    if (ret == 0) {
        // Timeout means port is likely open|filtered
        is_open = true;
    }
    closesocket(sock);
#else
    struct pollfd pfd;
    pfd.fd = sock;
    pfd.events = POLLIN;
    
    int ret = poll(&pfd, 1, 500); // 500 ms timeout
    if (ret == 0) {
        // Timeout means port is likely open|filtered
        is_open = true;
    }
    close(sock);
#endif

    return is_open;
}