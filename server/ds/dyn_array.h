#pragma once

#include <stdexcept>

// Our own Dynamic Array (Checklist #1).
// Used in FoodShare as the in-memory store for all food listings.
template <typename T>
class DynArray {
public:
    // Constructor: allocate a small starting array.
    DynArray(int start_capacity = 8) {
        if (start_capacity < 1) {
            start_capacity = 8;
        }
        current_capacity_ = start_capacity;
        current_size_ = 0;
        data_ = new T[current_capacity_];
    }

    // Destructor: free the memory we allocated with "new[]".
    ~DynArray() {
        delete[] data_;
    }

    // Copy constructor: make a separate copy so two arrays never share/double-delete memory.
    DynArray(const DynArray& other) {
        current_capacity_ = other.current_capacity_;
        current_size_ = other.current_size_;
        data_ = new T[current_capacity_];
        for (int i = 0; i < current_size_; i++) {
            data_[i] = other.data_[i];
        }
    }

    // Copy assignment operator (e.g., arrA = arrB;).
    DynArray& operator=(const DynArray& other) {
        if (this == &other) {
            return *this;
        }
        T* new_data = new T[other.current_capacity_];
        for (int i = 0; i < other.current_size_; i++) {
            new_data[i] = other.data_[i];
        }
        delete[] data_;
        data_ = new_data;
        current_capacity_ = other.current_capacity_;
        current_size_ = other.current_size_;
        return *this;
    }

    // Add a new item at the end. Doubles capacity when full (amortized O(1)).
    void push_back(const T& item) {
        if (current_size_ == current_capacity_) {
            grow();
        }
        data_[current_size_] = item;
        current_size_++;
    }

    // Access item at index with a safety check (O(1)).
    T& at(int index) {
        if (index < 0 || index >= current_size_) {
            throw std::out_of_range("DynArray index out of range");
        }
        return data_[index];
    }

    const T& at(int index) const {
        if (index < 0 || index >= current_size_) {
            throw std::out_of_range("DynArray index out of range");
        }
        return data_[index];
    }

    // Remove item at index and shift remaining items left to keep order (O(n)).
    bool remove_at(int index) {
        if (index < 0 || index >= current_size_) {
            return false;
        }
        for (int i = index; i < current_size_ - 1; i++) {
            data_[i] = data_[i + 1];
        }
        current_size_--;
        return true;
    }

    // Empty the array without freeing its allocated capacity.
    void clear() {
        current_size_ = 0;
    }

    int size() const { return current_size_; }
    int capacity() const { return current_capacity_; }
    bool empty() const { return current_size_ == 0; }

private:
    T* data_;
    int current_size_;
    int current_capacity_;

    // Allocate a new array twice as big, copy old items over, delete old array.
    void grow() {
        int new_capacity = current_capacity_ * 2;
        T* bigger_array = new T[new_capacity];

        for (int i = 0; i < current_size_; i++) {
            bigger_array[i] = data_[i];
        }

        delete[] data_;
        data_ = bigger_array;
        current_capacity_ = new_capacity;
    }
};
