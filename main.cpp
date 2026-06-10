/**
 * @file main.cpp
 * @author Bismaya Jyoti Dalei (bismaya.xyz)
 * @brief High-Speed Network Port Scanner (NTSCN) entry point.
 * @version 0.2
 * @date 2026-06-10
 */

#include "PortScanner.hpp"
#include "ThreadPool.hpp"
#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <iostream>
#include <string>

ThreadPool *g_pool = nullptr;
PortScanner *g_scanner = nullptr;

void signal_handler(int signum) {
  std::cout << "\n[!] Caught signal " << signum
            << " (Ctrl+C). Aborting scan...\n";
  if (g_scanner)
    g_scanner->abort();
  if (g_pool)
    g_pool->abort();
}

void print_usage(const char *prog_name) {
  std::cout << "Usage: " << prog_name
            << " <target_ip> [start_port] [end_port] [threads] [scan_type]\n";
  std::cout << "  threads:   Default is 100. Maximum allowed is 10000 (adjust "
               "at your own risk).\n";
  std::cout << "  scan_type: tcp (default) or udp\n";
  std::cout << "Example: " << prog_name << " 127.0.0.1 1 1024 100 tcp\n";
}

int main(int argc, char *argv[]) {
  if (argc < 2 || std::string(argv[1]) == "-h" ||
      std::string(argv[1]) == "--help") {
    print_usage(argv[0]);
    return 0;
  }

  std::string target_ip = argv[1];
  int start_port = 1;
  int end_port = 1024;
  int num_threads = 100;
  std::string scan_type_str = "tcp";

  try {
    if (argc >= 3)
      start_port = std::stoi(argv[2]);
    if (argc >= 4)
      end_port = std::stoi(argv[3]);
    if (argc >= 5)
      num_threads = std::stoi(argv[4]);
    if (argc >= 6) {
      scan_type_str = argv[5];
      std::transform(scan_type_str.begin(), scan_type_str.end(),
                     scan_type_str.begin(), ::tolower);
    }
  } catch (const std::exception &e) {
    std::cerr << "[-] Invalid argument provided.\n";
    return 1;
  }

  if (start_port < 1 || end_port > 65535 || start_port > end_port) {
    std::cerr << "[-] Invalid port range.\n";
    return 1;
  }

  if (num_threads <= 0 || num_threads > 10000) {
    std::cerr << "[-] Thread count must be between 1 and 10000.\n";
    return 1;
  }

  ScanType scan_type = ScanType::TCP_CONNECT;
  if (scan_type_str == "udp") {
    scan_type = ScanType::UDP;
  } else if (scan_type_str != "tcp") {
    std::cerr << "[-] Unknown scan type: " << scan_type_str
              << ". Use 'tcp' or 'udp'.\n";
    return 1;
  }

  std::signal(SIGINT, signal_handler);

  ThreadPool pool(num_threads);
  PortScanner scanner(target_ip, scan_type);

  g_pool = &pool;
  g_scanner = &scanner;

  std::cout << "[*] Starting "
            << (scan_type == ScanType::TCP_CONNECT ? "TCP" : "UDP")
            << " scan on " << target_ip << " (Ports: " << start_port << "-"
            << end_port << ", Threads: " << num_threads << ")...\n";

  auto start_time = std::chrono::high_resolution_clock::now();

  if (!scanner.start_scan(start_port, end_port, pool)) {
    return 1; // NOTE: Host resolution failed
  }

  std::cout << "[*] Tasks dispatched. Waiting for completion (Press Ctrl+C to "
               "abort)...\n";

  // Shutdown pool (blocks until tasks finish or abort is called)
  pool.shutdown();

  auto end_time = std::chrono::high_resolution_clock::now();
  std::chrono::duration<double> duration = end_time - start_time;

  std::cout << "\n=== Scan Complete ===\n";
  auto open_ports = scanner.get_open_ports();
  if (open_ports.empty()) {
    std::cout << "No open ports found.\n";
  } else {
    std::cout << "Discovered " << open_ports.size() << " open ports:\n";
    for (uint16_t p : open_ports) {
      std::cout << "  - " << p << (scan_type == ScanType::UDP ? "/udp" : "/tcp")
                << " OPEN\n";
    }
  }
  std::cout << "Execution time: " << duration.count() << " seconds.\n";

  g_pool = nullptr;
  g_scanner = nullptr;

  return 0;
}