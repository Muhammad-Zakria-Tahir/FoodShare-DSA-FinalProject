#pragma once
#include <vector>

template <typename T, typename Cmp>
void merge_ranges(std::vector<T>& arr, std::vector<T>& temp, int left, int mid, int right, Cmp cmp)
{
    int i = left;
    int j = mid + 1;
    int k = left;

    while (i <= mid && j <= right) {
        if (cmp(arr[j], arr[i])) {
            temp[k++] = arr[j++];
        } else {
            temp[k++] = arr[i++];
        }
    }

    while (i <= mid) {
        temp[k++] = arr[i++];
    }

    while (j <= right) {
        temp[k++] = arr[j++];
    }

    for (int idx = left; idx <= right; ++idx) {
        arr[idx] = temp[idx];
    }
}

template <typename T, typename Cmp>
void merge_sort_rec(std::vector<T>& arr, std::vector<T>& temp, int left, int right, Cmp cmp)
{
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    merge_sort_rec(arr, temp, left, mid, cmp);
    merge_sort_rec(arr, temp, mid + 1, right, cmp);
    merge_ranges(arr, temp, left, mid, right, cmp);
}

template <typename T, typename Cmp>
void merge_sort(std::vector<T>& arr, Cmp cmp)
{
    if (arr.size() <= 1) return;
    std::vector<T> temp(arr.size());
    merge_sort_rec(arr, temp, 0, (int)arr.size() - 1, cmp);
}