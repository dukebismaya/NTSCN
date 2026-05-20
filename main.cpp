/**
 * @file main.cpp
 * @author Bismaya Jyoti Dalei (bismaya.xyz)
 * @brief High-Speed Network Port Scanner (HSNPS) entry point.
 * @version 0.1
 * @date 2026-05-20
 * Orchestrates target configuration, defines optimal threading heuristics,
 * and tracks the state of active workers within the pool logic.
 * @copyright Copyright (c) 2026 Bismaya Jyoti Dalei
 */

#include "SafeQueue.hpp"
#include "PortScanner.hpp"
#include <iostream>
#include <string>
#include <cstdint>

int main(int argc, char* argv[]) {
    if (argc < 2 || std::string(argv[1]) == "-h" || std::string(argv[1]) == "--help") {
        std::cout << "Usage: " << argv[0] << " <target_ip> [start_port] [end_port] [threads]\n";
        std::cout << "Example: " << argv[0] << " 127.0.0.1 1 1024 100\n";
        return 0;
    }

    std::string target_ip = argv[1];
    int start_port = 1;
    int end_port = 1024;
    int num_threads = 100;

    try {
        if (argc >= 3) start_port = std::stoi(argv[2]);
        if (argc >= 4) end_port = std::stoi(argv[3]);
        if (argc >= 5) num_threads = std::stoi(argv[4]);
    } catch (const std::exception& e) {
        std::cerr << "[-] Invalid numeric argument provided.\n";
        return 1;
    }

    if (start_port < 1 || end_port > 65535 || start_port > end_port) {
        std::cerr << "[-] Invalid port range.\n";
        return 1;
    }

    if (num_threads <= 0) {
        std::cerr << "[-] Thread count must be at least 1.\n";
        return 1;
    }

    ThreadSafeQueue<uint16_t> queue;
    
    // Spawn scanner pool, listeners hook to data sink immediately
    PortScannerPool scanner(target_ip, num_threads, queue);

    std::cout << "[*] Scanning " << target_ip << " from port " << start_port 
              << " to " << end_port << " with " << num_threads << " threads...\n";

    // Standard fast-cycle Producer
    for (int port = start_port; port <= end_port; ++port) {
        queue.push(static_cast<uint16_t>(port));
    }

    // Flag system that all tasks are routed
    queue.stop();

    // PortScannerPool implicitly joins remaining threads during scope decay.
    std::cout << "[*] Dispatch phase complete. Awaiting scanners...\n";

    return 0;
}