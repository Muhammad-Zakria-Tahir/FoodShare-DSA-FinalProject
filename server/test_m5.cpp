#include <atomic>
#include <cassert>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "ds/circular_queue.h"
#include "ds/hash_table.h"
#include "engine/auth.h"
#include "engine/engine.h"
#include "engine/worker.h"

// Test tracking variables for our fake Engine::execute below.
static std::mutex g_log_mutex;
static std::vector<uint32_t> g_executed_users;
static std::thread::id g_worker_id;
static bool g_worker_id_set = false;
static bool g_single_thread_ok = true;
static std::atomic<int> g_sleep_ms{0};

// Test implementation of Engine::execute (so we don't link engine_stub.cpp here).
Result Engine::execute(const Request& req) {
    int pause = g_sleep_ms.load();
    if (pause > 0) {
        std::this_thread::sleep_for(std::chrono::milliseconds(pause));
    }

    {
        std::lock_guard<std::mutex> lock(g_log_mutex);
        if (!g_worker_id_set) {
            g_worker_id = std::this_thread::get_id();
            g_worker_id_set = true;
        } else if (std::this_thread::get_id() != g_worker_id) {
            g_single_thread_ok = false;
        }
        g_executed_users.push_back(req.user_id);
    }

    Result res;
    res.status_code = 200;
    res.message = "ok";
    res.payload = std::to_string(req.user_id);
    return res;
}

int main() {
    // --- 1. Auth tests (Task A5) ---
    {
        uint8_t salt1[16] = {};
        uint8_t salt2[16] = {};
        assert(generate_salt(salt1));
        assert(generate_salt(salt2));
        assert(std::memcmp(salt1, salt2, 16) != 0);

        uint8_t hash1[32] = {};
        uint8_t hash2[32] = {};
        assert(hash_password("biryani123", salt1, hash1));
        assert(hash_password("biryani123", salt2, hash2));

        // Same password with different salts must produce different hashes.
        assert(std::memcmp(hash1, hash2, 32) != 0);

        // Right password passes; wrong password fails.
        assert(verify_password("biryani123", salt1, hash1));
        assert(!verify_password("biryani124", salt1, hash1));
        assert(!verify_password("", salt1, hash1));

        // Token must be 32 lowercase hex chars and unique.
        std::string tok1 = generate_session_token();
        std::string tok2 = generate_session_token();
        assert(tok1.size() == 32 && tok2.size() == 32);
        assert(tok1 != tok2);
        for (char c : tok1) {
            bool is_hex = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
            assert(is_hex);
        }

        // Token lookup through our Module 4 HashTable.
        HashTable<uint32_t> sessions;
        sessions.insert(tok1, 7);
        uint32_t found_user = 0;
        assert(sessions.get(tok1, found_user) && found_user == 7);
        assert(!sessions.contains("00000000000000000000000000000000"));

        std::cout << "Auth OK | sample token=" << tok1 << "\n";
    }

    // --- 2. CircularQueue unit test (wrap-around, full, drain on stop) ---
    {
        CircularQueue<int> q(4);
        assert(q.push(10));
        assert(q.push(20));
        assert(q.push(30));
        assert(q.push(40));
        assert(q.is_full());
        assert(!q.push(50)); // Must reject when full

        int out = 0;
        assert(q.pop(out) && out == 10);
        assert(q.pop(out) && out == 20);

        // Push 2 more to force tail_ to wrap around to index 0 and 1.
        assert(q.push(50));
        assert(q.push(60));
        assert(q.is_full());

        q.stop();
        assert(!q.push(70)); // Rejects after stop

        // Already-queued items still come out in strict FIFO order.
        assert(q.pop(out) && out == 30);
        assert(q.pop(out) && out == 40);
        assert(q.pop(out) && out == 50);
        assert(q.pop(out) && out == 60);
        assert(!q.pop(out)); // Now empty and stopped

        std::cout << "CircularQueue wrap-around OK\n";
    }

    // --- 3. 30-thread CircularQueue producer/consumer test (no loss/corruption) ---
    {
        CircularQueue<int> q(1024);
        const int num_threads = 30;
        const int per_thread = 20;
        const int total_items = num_threads * per_thread;

        std::vector<int> seen(total_items, 0);
        std::thread consumer([&]() {
            int val = 0;
            while (q.pop(val)) {
                assert(val >= 0 && val < total_items);
                seen[val]++;
            }
        });

        std::vector<std::thread> producers;
        for (int t = 0; t < num_threads; t++) {
            producers.push_back(std::thread([&, t]() {
                for (int k = 0; k < per_thread; k++) {
                    int id = t * per_thread + k;
                    assert(q.push(id));
                }
            }));
        }
        for (std::thread& th : producers) {
            th.join();
        }
        q.stop();
        consumer.join();

        for (int i = 0; i < total_items; i++) {
            assert(seen[i] == 1); // Every item delivered exactly once
        }
        std::cout << "CircularQueue 30-thread OK | items=" << total_items << "\n";
    }

    // --- 4. Worker 30-thread test (1 worker thread, exact matching responses) ---
    {
        Engine engine;
        Worker worker(engine, 1024);
        worker.start();

        g_executed_users.clear();
        g_worker_id_set = false;
        g_single_thread_ok = true;
        g_sleep_ms = 0;

        const int num_clients = 30;
        std::vector<Result> results(num_clients);
        std::vector<std::thread> clients;

        for (int i = 0; i < num_clients; i++) {
            clients.push_back(std::thread([&, i]() {
                Request req;
                req.type = RequestType::GET_LISTINGS;
                req.user_id = (uint32_t)(i + 1);
                results[i] = worker.submit(req);
            }));
        }
        for (std::thread& th : clients) {
            th.join();
        }
        worker.stop();

        assert(g_single_thread_ok);
        assert((int)g_executed_users.size() == num_clients);
        for (int i = 0; i < num_clients; i++) {
            assert(results[i].status_code == 200);
            assert(results[i].payload == std::to_string(i + 1));
        }

        std::cout << "Worker 30-thread OK | single worker verified\n";
    }

    // --- 5. Full queue returns 503 "Server busy, try again" ---
    {
        Engine engine;
        Worker small_worker(engine, 2);
        small_worker.start();
        g_sleep_ms = 40; // Slow down worker so queue fills up

        const int flood_clients = 12;
        std::vector<Result> results(flood_clients);
        std::vector<std::thread> clients;

        for (int i = 0; i < flood_clients; i++) {
            clients.push_back(std::thread([&, i]() {
                Request req;
                req.user_id = (uint32_t)(i + 100);
                results[i] = small_worker.submit(req);
            }));
        }
        for (std::thread& th : clients) {
            th.join();
        }
        small_worker.stop();

        int ok_count = 0;
        int busy_count = 0;
        for (const Result& r : results) {
            if (r.status_code == 200) {
                ok_count++;
            } else if (r.status_code == 503 && r.message == "Server busy, try again") {
                busy_count++;
            } else {
                assert(false);
            }
        }
        assert(ok_count > 0 && busy_count > 0);
        std::cout << "Worker 503 overload test OK | ok=" << ok_count
                  << " | busy_503=" << busy_count << "\n";
    }

    std::cout << "ALL MODULE 5 TESTS PASSED!\n";
    return 0;
}
