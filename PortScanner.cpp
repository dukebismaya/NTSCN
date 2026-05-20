/**
 * @file PortScanner.cpp
 * @author Bismaya Jyoti Dalei (bismaya.xyz)
 * @brief Implementation of the threaded TCP connect scanner.
 * @version 0.1
 * @date 2026-05-20
 * Incorporates cross-platform (Windows & POSIX) socket handlers to launch
 * SYN packets and interpret the corresponding stack replies safely.
 * @copyright Copyright (c) 2026 Bismaya Jyoti Dalei
 */

#include "PortScanner.hpp"
#include <iostream>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
    #include <fcntl.h>
    #include <sys/time.h>
    #include <errno.h>
#endif

PortScannerPool::PortScannerPool(std::string ip, int num_threads, ThreadSafeQueue<uint16_t>& q) 
    : target_ip_(std::move(ip)), queue_(q) {
    
    // Windows requires WSA API initialization
#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "[-] WSAStartup failed.\n";
        return;
    }
#endif

    // Resolve hostname to IPv4 string once before starting threads
    struct addrinfo hints, *res;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    
    if (getaddrinfo(ip.c_str(), nullptr, &hints, &res) == 0) {
        struct sockaddr_in *ipv4 = (struct sockaddr_in *)res->ai_addr;
        char ipstr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(ipv4->sin_addr), ipstr, INET_ADDRSTRLEN);
        target_ip_ = ipstr;
        freeaddrinfo(res);
    } else {
        std::cerr << "[-] Failed to resolve hostname: " << ip << "\n";
        target_ip_ = ""; // Nullify target
    }

    if (!target_ip_.empty()) {
        for (int i = 0; i < num_threads; ++i) {
            workers_.emplace_back(&PortScannerPool::worker_loop, this);
        }
    }
}

PortScannerPool::~PortScannerPool() {
    for (auto& worker : workers_) {
        if (worker.joinable()) {
            worker.join();
        }
    }

    // Windows socket stack tear down
#ifdef _WIN32
    WSACleanup();
#endif
}

void PortScannerPool::worker_loop() {
    while (true) {
        auto port_opt = queue_.pop();
        
        // Bail out safely if signaled to stop and queue is barren
        if (!port_opt.has_value()) {
            break; 
        }

        uint16_t port = port_opt.value();
        if (tcp_connect_scan(port)) {
            // Mitigate race conditions by engaging standard locks when flushing state
            std::lock_guard<std::mutex> lock(results_mutex_);
            open_ports_.push_back(port);
            
            std::cout << "[+] Port " << port << " is OPEN\n";
        }
    }
}

bool PortScannerPool::tcp_connect_scan(uint16_t port) {
#ifdef _WIN32
    SOCKET sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (sock == INVALID_SOCKET) {
        return false;
    }

    // Put socket in non-blocking mode
    u_long mode = 1;
    ioctlsocket(sock, FIONBIO, &mode);
#else
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        return false;
    }

    // Put socket in non-blocking mode
    int flags = fcntl(sock, F_GETFL, 0);
    fcntl(sock, F_SETFL, flags | O_NONBLOCK);
#endif

    sockaddr_in target;
    target.sin_family = AF_INET;
    target.sin_port = htons(port);
    inet_pton(AF_INET, target_ip_.c_str(), &target.sin_addr);

    // Attempt connection
    int result = connect(sock, (struct sockaddr*)&target, sizeof(target));
    bool is_open = false;

#ifdef _WIN32
    if (result == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK) {
#else
    if (result < 0 && errno == EINPROGRESS) {
#endif
        fd_set fdwrite;
        FD_ZERO(&fdwrite);
        FD_SET(sock, &fdwrite);

        timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 500000; // 500 ms timeout

        if (select(sock + 1, NULL, &fdwrite, NULL, &tv) > 0) {
            int so_error = 0;
            socklen_t len = sizeof(so_error);
#ifdef _WIN32
            getsockopt(sock, SOL_SOCKET, SO_ERROR, (char*)&so_error, &len);
#else
            getsockopt(sock, SOL_SOCKET, SO_ERROR, &so_error, &len);
#endif
            if (so_error == 0) {
                is_open = true;
            }
        }
    } else if (result == 0) {
        is_open = true; // Connected immediately (e.g., localhost)
    }

    // Cleanup
#ifdef _WIN32
    closesocket(sock);
#else
    close(sock);
#endif

    return is_open;
}