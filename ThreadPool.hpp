/**
 * @file ThreadPool.hpp
 * @author Bismaya Jyoti Dalei (bismaya.xyz)
 * @brief Generic Thread Pool for executing tasks concurrently.
 * @version 0.1
 * @date 2026-06-10
 */

#pragma once

#include "SafeQueue.hpp"
#include <atomic>
#include <functional>
#include <thread>
#include <vector>

class ThreadPool {
private:
  std::vector<std::thread> workers_;
  ThreadSafeQueue<std::function<void()>> task_queue_;
  std::atomic<bool> force_stop_{false};

  void worker_loop() {
    while (true) {
      auto task_opt = task_queue_.pop();
      if (!task_opt.has_value()) {
        break;
      }
      if (force_stop_) {
        continue;
      }

      task_opt.value()();
    }
  }

public:
  ThreadPool(size_t num_threads) {
    for (size_t i = 0; i < num_threads; ++i) {
      workers_.emplace_back(&ThreadPool::worker_loop, this);
    }
  }

  ~ThreadPool() {
    task_queue_.stop();
    for (auto &worker : workers_) {
      if (worker.joinable()) {
        worker.join();
      }
    }
  }

  void submit(std::function<void()> task) { task_queue_.push(std::move(task)); }

  void shutdown() { task_queue_.stop(); }

  void abort() {
    force_stop_ = true;
    task_queue_.clear();
    task_queue_.stop();
  }
};
