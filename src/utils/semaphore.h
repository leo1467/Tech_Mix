#ifndef TECH_MIX_UTILS_SEMAPHORE_H
#define TECH_MIX_UTILS_SEMAPHORE_H

#include <condition_variable>
#include <mutex>

class Semaphore
{
private:
    std::mutex mtx_;
    std::condition_variable cv_;
    int count_;

public:
    explicit Semaphore(int count = 1) : count_(count == 0 ? 1 : count) {}

    void notify()
    {
        std::unique_lock<std::mutex> lock(mtx_);
        count_++;
        cv_.notify_one();
    }

    void wait()
    {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_.wait(lock, [this]() { return count_ > 0; });
        count_--;
    }
};

#endif // TECH_MIX_UTILS_SEMAPHORE_H
