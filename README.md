<div align="center">
  <img src="https://readme-typing-svg.demolab.com?font=Fira+Code&weight=600&size=30&pause=1000&color=00FF22&center=true&vCenter=true&width=500&lines=HSNPS+Network+Scanner;Fast+Port+Discovery;C%2B%2B17+Multithreading;Cross-Platform+TCP+Connect" alt="Typing SVG" />
</div>

<p align="center">
  <img src="https://img.shields.io/badge/Language-C++17-00599C?style=for-the-badge&logo=c%2B%2B" alt="C++17 Badge">
  <img src="https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey?style=for-the-badge" alt="Platform Badge">
  <img src="https://img.shields.io/badge/License-MIT-blue?style=for-the-badge" alt="License Badge">
</p>

---

## 🚀 Overview

**High-Speed Network Port Scanner (HSNPS)** is a lightweight, cross-platform port scanning utility built in modern C++. Operating at the intersection of extreme speed and resource safety, HSNPS avoids the overhead of spawning thousands of threads by utilizing a pre-managed worker pool and asynchronous kernel multiplexing via non-blocking sockets.

## 🧠 How It Works Under The Hood

HSNPS isn't just a basic synchronous `connect()` loop. It incorporates high-level concurrent design patterns.

### 1. The Producer-Consumer Architecture
At the core of the engine is a **`ThreadSafeQueue`** built natively on `std::mutex` and `std::condition_variable`.
* **Producer (Main Thread):** Pipes your requested port range (e.g., 1 to 65535) into an allocation queue.
* **Consumers (Thread Pool):** User-configured worker threads continuously retrieve target ports from the queue. State overrides ensure there are zero data races during high-frequency scans.

### 2. Pre-Scan DNS Abstraction
Users can target raw IPv4 addresses or standard hostnames (like `localhost` or `scanme.nmap.org`). Under the hood, **`getaddrinfo()`** maps the DNS layer *once* during initialization, successfully isolating slow UDP lookups away from the core packet injection loops.

### 3. Non-Blocking OS Kernels (`select()`)
A naive TCP scanner creates a socket and waits (often up to 30+ seconds) for the operating system to time out a dropped packet. HSNPS bypasses standard synchronous stalling entirely:
1. It shifts the socket interface into a **non-blocking** phase natively (using `fcntl` on POSIX and `ioctlsocket` on Windows WSA).
2. It fires the initial **SYN** packet and immediately detaches.
3. It utilizes the OS kernel's **`select()`** multiplexer to sleep for exactly 500 milliseconds, waiting for a **SYN-ACK** hardware interrupt.
4. Connection viability is confirmed cleanly via `getsockopt` zero-error tracking.

### Workflow Architecture
![Workflow Architecture](./Port%20Scanning%20Workflow%20Model.svg)

## ✨ Core Features
* 🏎️ **Dynamic Scaling:** Control sweep aggression via the CLI `[threads]` heuristic limit.
* 🛡️ **Memory Safe:** Strict concurrency limits guard terminal outputs and aggregator buffers.
* 🌐 **Cross-Platform DNA:** Dynamically links runtime stacks (Windows `winsock2` vs Linux/POSIX `sys/socket.h`).
* 🔧 **Zero-Friction Build:** Managed entirely by CMake. 

---

## 🛠️ Getting Started

### Prerequisites
- C++17 compatible compiler (GCC, Clang, or MSVC)
- CMake 3.10+

### Building

```bash
# Clone the repository
git clone https://github.com/your-username/HSNPS.git
cd HSNPS

# Configure and Build
cmake -B build
cmake --build build
```

### Usage

```bash
./build/scanner <target_ip> [start_port] [end_port] [threads]
```

**Examples:**
- Read all standard well-known ports on localhost (defaults to 1-1024, 100 threads):
  `./build/scanner localhost`
- Scan an entire port range using 500 threads on a local network device:
  `./build/scanner 192.168.1.1 1 65535 500`
- Scan a public host over the internet (e.g., Nmap's educational scan target):
  `./build/scanner scanme.nmap.org 1 1000 50`

## 🤝 Contributing
Contributions are welcome! Please see [`CONTRIBUTING.md`](CONTRIBUTING.md) for details on how to get started. By participating in this project, you agree to abide by standard open-source conventions.

## 📄 License
This project is licensed under the MIT License - see the [`LICENSE`](LICENSE) file for details.

## ✍️ Author
**Bismaya Jyoti Dalei**

[![Website](https://img.shields.io/badge/Website-bismaya.xyz-4285F4?style=for-the-badge&logo=google-chrome&logoColor=white)](https://bismaya.xyz)
[![LinkedIn](https://img.shields.io/badge/LinkedIn-Profile-0A66C2?style=for-the-badge&logo=linkedin&logoColor=white)](https://www.linkedin.com/in/bismaya-jyoti-d-74692a328)
[![GitHub](https://img.shields.io/badge/GitHub-dukebismaya-181717?style=for-the-badge&logo=github&logoColor=white)](https://github.com/dukebismaya)