/**
 * @file SafeQueue.hpp
 * @author Bismaya Jyoti Dalei (bismaya.xyz)
 * @brief Thread-safe queue suitable for producer-consumer models.
 * @version 0.1
 * @date 2026-05-20
 * Provides concurrency guards for enqueue/dequeue operations.
 * Essential for distributing port scanning workloads without triggering
 * race conditions across our worker threads.
 * @copyright Copyright (c) 2026 Bismaya Jyoti Dalei
 */

#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <optional>

template <typename T>
class ThreadSafeQueue {
private:
    std::queue<T> queue_;
    std::mutex mutex_;
    std::condition_variable cond_var_;
    bool stop_ = false;

public:
    /**
     * @brief Pushes a task onto the queue and signals a blocked thread.
     */
    void push(T item) {
        std::lock_guard<std::mutex> lock(mutex_);
        queue_.push(std::move(item));
        cond_var_.notify_one();
    }

    /**
     * @brief Retrieves next task. Blocks if queue is empty.
     * @return Item, or std::nullopt if the queue is drained and flagged for stop.
     */
    std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        
        cond_var_.wait(lock, [this]() { return !queue_.empty() || stop_; });

        if (stop_ && queue_.empty()) {
            return std::nullopt; 
        }

        T item = std::move(queue_.front());
        queue_.pop();
        return item;
    }

    /**
     * @brief Halts the queue, causing pending consumers to return std::nullopt
     * after exhausting the remaining elements.
     */
    void stop() {
        std::lock_guard<std::mutex> lock(mutex_);
        stop_ = true;
        cond_var_.notify_all();
    }

    /**
     * @brief Clears the queue contents. Useful for aborting scans.
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        std::queue<T> empty;
        std::swap(queue_, empty);
    }
};