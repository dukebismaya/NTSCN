<div align="center">
  <img src="https://readme-typing-svg.demolab.com?font=Fira+Code&weight=600&size=30&pause=1000&color=00FF22&center=true&vCenter=true&width=600&lines=NTSCN+Network+Scanner;TCP+Connect+%26+UDP;Thread+Pool+Concurrency;Cross-Platform+High-Speed" alt="Typing SVG" />
</div>

<p align="center">
  <img src="https://img.shields.io/badge/Language-C++17-00599C?style=for-the-badge&logo=c%2B%2B" alt="C++17 Badge">
  <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey?style=for-the-badge" alt="Platform Badge">
  <img src="https://img.shields.io/badge/License-MIT-blue?style=for-the-badge" alt="License Badge">
</p>

---

## 🚀 Overview

**NTSCN (Network Scanner)** is a production-grade, highly concurrent, cross-platform port scanning utility engineered in modern C++. Designed for extreme speed, memory safety, and immediate feedback, NTSCN avoids the catastrophic overhead of spawning thousands of individual threads by utilizing a pre-managed thread pool, asynchronous kernel multiplexing, and non-blocking I/O operations.

Whether sweeping local subnets for exposed services or auditing external infrastructure, NTSCN scales dynamically to your hardware capabilities while remaining completely immune to standard POSIX file-descriptor limits.

---

## 🧠 System Architecture & Internal Mechanics

NTSCN is not a basic synchronous `connect()` script. It is built on high-level concurrent design patterns tailored for raw throughput.

### 1. Decoupled Thread Pool Concurrency
At the core of the engine is a highly efficient **`ThreadPool`** abstraction fed by a **`ThreadSafeQueue`** natively guarded via `std::mutex` and `std::condition_variable`.
* **Producer:** The main thread rapidly pipelines the requested target ranges directly into the task queue without waiting for network I/O.
* **Consumers:** User-configured worker threads continuously retrieve targets from the queue, execute the scan payload, and push results. This strict separation guarantees zero data races, zero buffer interleaving, and maximal CPU utilization.

### 2. POSIX `poll()` & Non-Blocking WSA Multiplexing
Naïve TCP scanners execute blocking socket calls, often stalling for up to 30 seconds waiting for the OS to timeout dropped packets. NTSCN entirely bypasses synchronous stalling:
* Sockets are forced into a **non-blocking** phase natively (using `fcntl` on POSIX and `ioctlsocket` on Windows).
* Network packets are injected, and the thread immediately detaches.
* The system utilizes the OS kernel's native multiplexers (`poll()` on POSIX, `select()` on Windows) to sleep for exactly 500 milliseconds waiting for hardware interrupts.
* **FD_SETSIZE Immunity:** By leveraging `poll()` over standard `select()` on POSIX environments, NTSCN is completely immune to the notorious buffer overflow crashes associated with exceeding 1024 concurrent file descriptors.

### 3. Graceful Signal Trapping
NTSCN handles execution interruptions elegantly. When catching `SIGINT` (Ctrl+C), the application instantly halts the task queue, gracefully aborts active worker threads, and dumps an immediate execution summary rather than freezing or crashing.

---

## ✨ Core Capabilities

* 🏎️ **Dynamic Thread Scaling:** Force multi-core aggression via CLI configurations, supporting massive concurrency pools up to 10,000 threads.
* 🛡️ **TCP & UDP Support:** Perform standard 3-way handshake TCP Connect scans or connectionless UDP sweeps.
* 🕒 **Sub-Second Execution:** Asynchronous multiplexing handles deep timeout backlogs effortlessly, completing wide-range scans in milliseconds.
* 🌐 **DNS Isolation:** Maps hostnames via `getaddrinfo()` once before entering the packet loop, completely isolating slow DNS lookups from network I/O.
* 📊 **Aggregated Output:** Emits a cleanly formatted, sorted summary alongside an execution timer at the conclusion of the scan.

---

## 🛠️ Getting Started

### Prerequisites
* A C++17 compatible compiler (GCC, Clang, or MSVC)
* CMake 3.10 or higher

### Build Instructions

```bash
# Clone the repository
git clone https://github.com/dukebismaya/NTSCN.git
cd NTSCN

# Generate build files and compile the executable
mkdir build && cd build
cmake ..
cmake --build .
```

### Command Line Usage

```bash
Usage: ./scanner <target_ip> [start_port] [end_port] [threads] [scan_type]
```

#### Parameter Breakdown:
* `target_ip`: The IPv4 address or resolvable hostname (e.g., `127.0.0.1`, `scanme.nmap.org`).
* `start_port`: The lower bound of the port range (Default: `1`).
* `end_port`: The upper bound of the port range (Default: `1024`).
* `threads`: Concurrent worker threads to deploy (Default: `100`, Max: `10000`).
* `scan_type`: Protocol to sweep (`tcp` or `udp`) (Default: `tcp`).

#### Execution Examples:

**Fast standard local scan (Default ports 1-1024, 100 threads, TCP):**
```bash
./scanner localhost
```

**Aggressive full-range sweep (All 65535 ports, 1500 threads, TCP):**
```bash
./scanner 192.168.1.1 1 65535 1500 tcp
```

**Targeted UDP service discovery:**
```bash
./scanner scanme.nmap.org 1 500 50 udp
```

---

## 🤝 Contributing
Contributions, patches, and feature requests are welcome. Please see `CONTRIBUTING.md` for guidelines. By participating in this project, you agree to abide by standard open-source conventions.

## 📄 License
This project is licensed under the MIT License - see the `LICENSE` file for details.

## ✍️ Author
**Bismaya Jyoti Dalei**

[![Website](https://img.shields.io/badge/Website-bismaya.xyz-4285F4?style=for-the-badge&logo=google-chrome&logoColor=white)](https://bismaya.xyz)
[![LinkedIn](https://img.shields.io/badge/LinkedIn-Profile-0A66C2?style=for-the-badge&logo=linkedin&logoColor=white)](https://www.linkedin.com/in/bismaya-jyoti-d-74692a328)
[![GitHub](https://img.shields.io/badge/GitHub-dukebismaya-181717?style=for-the-badge&logo=github&logoColor=white)](https://github.com/dukebismaya)