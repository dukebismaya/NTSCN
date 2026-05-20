/**
 * @file PortScanner.hpp
 * @author Bismaya Jyoti Dalei (bismaya.xyz)
 * @brief Multithreaded TCP connect scanner interface.
 * @version 0.1
 * @date 2026-05-20
 * Manages a pool of worker threads that perform fundamental TCP 3-way 
 * handshakes to determine port states on a target host.
 * @copyright Copyright (c) 2026 Bismaya Jyoti Dalei
 */

#pragma once

#include "SafeQueue.hpp"
#include <vector>
#include <thread>
#include <string>
#include <mutex>
#include <cstdint>

class PortScannerPool {
private:
    std::vector<std::thread> workers_;
    ThreadSafeQueue<uint16_t>& queue_;
    std::string target_ip_;
    
    std::vector<uint16_t> open_ports_;
    std::mutex results_mutex_;

    /**
     * @brief Core scanning loop mapped to individual threads.
     */
    void worker_loop();

    /**
     * @brief Performs the actual socket connection attempt.
     * @param port The specific TCP port to poke.
     * @return True if connection succeeds (SYN-ACK received), otherwise False.
     */
    bool tcp_connect_scan(uint16_t port);

public:
    /**
     * @brief Initializes the thread pool and kicks off workers.
     * @param ip The target IPv4 address.
     * @param num_threads Pool constraints.
     * @param q Reference to the synced task queue.
     */
    PortScannerPool(std::string ip, int num_threads, ThreadSafeQueue<uint16_t>& q);

    /**
     * @brief Blocks until all scanners finish out the queue and join.
     */
    ~PortScannerPool();

    /**
     * @brief Fetches aggregated results post-scan.
     */
    std::vector<uint16_t> get_open_ports() const;
};