/**
 * @file PortScanner.hpp
 * @author Bismaya Jyoti Dalei (bismaya.xyz)
 * @brief Multithreaded TCP connect and UDP scanner.
 * @version 0.2
 * @date 2026-06-10
 */

#pragma once

#include "ThreadPool.hpp"
#include <vector>
#include <string>
#include <mutex>
#include <cstdint>
#include <atomic>

enum class ScanType {
    TCP_CONNECT,
    UDP
};

class PortScanner {
private:
    std::string target_ip_;
    ScanType scan_type_;
    
    std::vector<uint16_t> open_ports_;
    std::mutex results_mutex_;
    std::mutex output_mutex_;

    std::atomic<bool> abort_flag_{false};

    /**
     * @brief Performs the actual socket connection attempt for TCP.
     * @param port The specific TCP port to poke.
     * @return True if connection succeeds (SYN-ACK received), otherwise False.
     */
    bool tcp_connect_scan(uint16_t port);

    /**
     * @brief Performs a basic UDP scan.
     * @param port The specific UDP port to poke.
     * @return True if port seems open/filtered.
     */
    bool udp_scan(uint16_t port);

    void scan_task(uint16_t port);

public:
    /**
     * @brief Initializes the scanner.
     * @param ip The target IPv4 address or hostname.
     * @param type Type of scan to perform.
     */
    PortScanner(const std::string& ip, ScanType type = ScanType::TCP_CONNECT);

    ~PortScanner();

    /**
     * @brief Resolves target IP and submits port tasks to the provided ThreadPool.
     * @param start_port First port to scan.
     * @param end_port Last port to scan.
     * @param pool The thread pool to use for dispatching tasks.
     * @return True if host resolution succeeded and tasks were queued.
     */
    bool start_scan(uint16_t start_port, uint16_t end_port, ThreadPool& pool);

    /**
     * @brief Fetches aggregated results post-scan.
     */
    std::vector<uint16_t> get_open_ports() const;

    /**
     * @brief Signals the scanner to abort pending scans.
     */
    void abort() { abort_flag_ = true; }
};