// A thread that does one job after the other, so that the disk does not hold up the game
#pragma once
#include <condition_variable>
#include <deque>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
namespace base {
struct Writer {                                                    // make it with new and never take it down: the thread may outlive everything else
    std::mutex lock;
    std::condition_variable news;
    std::deque<std::function<void()>> jobs;
    bool started = false, busy = false;
    void Run() {
        std::unique_lock<std::mutex> l(lock);
        for (;;) {
            news.wait(l, [&] { return !jobs.empty(); });
            const std::function<void()> job = std::move(jobs.front());
            jobs.pop_front(); busy = true; l.unlock();
            job();
            l.lock(); busy = false; news.notify_all();
        }
    }
    void Add(std::function<void()> job) {
        const std::lock_guard<std::mutex> l(lock);
        if (!started) { started = true; std::thread([this] { Run(); }).detach(); }
        jobs.push_back(std::move(job)); news.notify_all();
    }
    void Wait() { std::unique_lock<std::mutex> l(lock); news.wait(l, [&] { return jobs.empty() && !busy; }); }
};
}
