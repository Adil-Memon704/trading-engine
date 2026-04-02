#pragma once
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <thread>

// ---------------------------------------------------------------------------
// CommandQueue — thread-safe producer-consumer queue.
//
// Usage:
//   CommandQueue cq;
//   cq.start();                  // launches consumer thread
//   cq.push([] { doWork(); });   // producer enqueues a command
//   cq.stop();                   // drain and join
// ---------------------------------------------------------------------------
class CommandQueue {
public:
    using Command = std::function<void()>;

    void start() {
        running_ = true;
        worker_  = std::thread([this] { consume(); });
    }

    void push(Command cmd) {
        {
            std::lock_guard<std::mutex> lock(mu_);
            queue_.push(std::move(cmd));
        }
        cv_.notify_one();
    }

    void stop() {
        {
            std::lock_guard<std::mutex> lock(mu_);
            running_ = false;
        }
        cv_.notify_all();
        if (worker_.joinable()) worker_.join();
    }

    ~CommandQueue() { stop(); }

private:
    void consume() {
        while (true) {
            Command cmd;
            {
                std::unique_lock<std::mutex> lock(mu_);
                cv_.wait(lock, [this] { return !queue_.empty() || !running_; });

                if (!running_ && queue_.empty()) return;

                cmd = std::move(queue_.front());
                queue_.pop();
            }
            cmd(); // execute outside the lock
        }
    }

    std::queue<Command>     queue_;
    std::mutex              mu_;
    std::condition_variable cv_;
    std::thread             worker_;
    bool                    running_ = false;
};
