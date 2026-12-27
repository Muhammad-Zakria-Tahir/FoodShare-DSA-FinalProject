#pragma once

#include "ds/circular_queue.h"
#include "engine/engine.h"

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>

// An envelope holding one incoming request and space for the worker's answer.
struct PendingJob {
    Request request;
    Result result;
    bool done = false;
    std::mutex job_mutex;
    std::condition_variable job_cv;
};

// Owns the CircularQueue (default 1024) and the ONE background worker thread.
class Worker {
public:
    explicit Worker(Engine& engine, int queue_capacity = 1024);
    ~Worker();

    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;

    // Starts the single worker thread.
    void start();

    // Finishes any queued requests and stops the worker thread cleanly.
    void stop();

    // Called by HTTP threads (or tests). Enqueues request and waits for its Result.
    // Returns 503 immediately if the queue is full or the worker is not running.
    Result submit(const Request& req);

    int queue_size() const { return queue_.size(); }
    int queue_capacity() const { return queue_.capacity(); }

private:
    Engine& engine_;
    CircularQueue<std::shared_ptr<PendingJob>> queue_;
    std::thread worker_thread_;
    std::atomic<bool> started_;

    void run_loop();
};
