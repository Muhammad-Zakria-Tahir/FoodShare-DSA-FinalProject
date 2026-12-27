#pragma once

#include <condition_variable>
#include <mutex>

// Our own thread-safe Circular Queue (Checklist #3).
// Fixed capacity (default 1024). Uses head and tail modulo capacity so slots wrap around.
// Only this queue needs a lock; the single worker runs everything else one at a time.
template <typename T>
class CircularQueue {
public:
    explicit CircularQueue(int capacity = 1024) {
        if (capacity < 1) {
            capacity = 1024;
        }
        capacity_ = capacity;
        items_ = new T[capacity_];
        head_ = 0;
        tail_ = 0;
        count_ = 0;
        stopped_ = false;
    }

    ~CircularQueue() {
        delete[] items_;
    }

    // Prevent copying because std::mutex cannot be copied.
    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    // Adds one item to the back of the queue (O(1)).
    // Returns false immediately if the queue is full or stopped (so server sends 503).
    bool push(const T& item) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (stopped_ || count_ == capacity_) {
            return false;
        }

        items_[tail_] = item;
        tail_ = (tail_ + 1) % capacity_; // Wrap back to 0 at end of array
        count_++;

        not_empty_.notify_one(); // Wake up the worker thread
        return true;
    }

    // Removes the oldest item from the front of the queue (O(1)).
    // Sleeps while empty. Returns false only when stopped AND completely drained.
    bool pop(T& out_item) {
        std::unique_lock<std::mutex> lock(mutex_);
        while (count_ == 0 && !stopped_) {
            not_empty_.wait(lock); // Sleep until notified
        }

        if (count_ == 0 && stopped_) {
            return false;
        }

        out_item = items_[head_];
        items_[head_] = T{}; // Clear slot so finished objects/pointers free right away
        head_ = (head_ + 1) % capacity_; // Wrap back to 0 at end of array
        count_--;
        return true;
    }

    // Tells the worker to stop waiting once any already-queued items are finished.
    void stop() {
        std::lock_guard<std::mutex> lock(mutex_);
        stopped_ = true;
        not_empty_.notify_all();
    }

    int size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return count_;
    }

    int capacity() const {
        return capacity_;
    }

    bool is_full() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return count_ == capacity_;
    }

private:
    T* items_;
    int capacity_;
    int head_;    // Index of oldest item (next to pop)
    int tail_;    // Index where next item will be pushed
    int count_;   // How many items are currently waiting
    bool stopped_;

    mutable std::mutex mutex_;
    std::condition_variable not_empty_;
};
