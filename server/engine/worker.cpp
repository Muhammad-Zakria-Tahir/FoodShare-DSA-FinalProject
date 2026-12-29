#include "engine/worker.h"

Worker::Worker(Engine& engine, int queue_capacity)
    : engine_(engine),
      queue_(queue_capacity),
      started_(false) {
}

Worker::~Worker() {
    stop();
}

void Worker::start() {
    if (started_) {
        return;
    }
    started_ = true;
    worker_thread_ = std::thread(&Worker::run_loop, this);
}

void Worker::stop() {
    if (!started_) {
        return;
    }
    started_ = false;
    queue_.stop();
    if (worker_thread_.joinable()) {
        worker_thread_.join();
    }
}

Result Worker::submit(const Request& req) {
    if (!started_) {
        return Result{503, "Server busy, try again", ""};
    }

    std::shared_ptr<PendingJob> job = std::make_shared<PendingJob>();
    job->request = req;

    // Try to put the request into the queue. Reject cleanly if all slots are full.
    if (!queue_.push(job)) {
        return Result{503, "Server busy, try again", ""};
    }

    // Wait until the single worker thread finishes this job.
    std::unique_lock<std::mutex> lock(job->job_mutex);
    while (!job->done) {
        job->job_cv.wait(lock);
    }

    return job->result;
}

void Worker::run_loop() {
    std::shared_ptr<PendingJob> job;

    // Pop and process one request at a time in strict FIFO order.
    while (queue_.pop(job)) {
        Result res = engine_.execute(job->request);

        {
            std::lock_guard<std::mutex> lock(job->job_mutex);
            job->result = res;
            job->done = true;
        }
        job->job_cv.notify_one();
    }
}
