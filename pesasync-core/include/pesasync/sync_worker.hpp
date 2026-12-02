#pragma once

#include "pesasync/ledger.hpp"
#include "pesasync/sync_checkpoint.hpp"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>

namespace pesasync {

class SyncWorker {
public:
    SyncWorker(Ledger& ledger, std::string server_url, std::filesystem::path checkpoint_path);
    ~SyncWorker();

    void start();
    void stop();

private:
    void run();
    bool wait_or_stop(std::chrono::seconds duration);

    Ledger& ledger_;
    std::string server_url_;
    SyncCheckpoint checkpoint_;
    std::atomic<bool> running_{false};
    std::thread thread_;
    std::mutex wait_mutex_;
    std::condition_variable wait_condition_;
};

}  // namespace pesasync
