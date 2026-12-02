#include "pesasync/sync_worker.hpp"

#include "pesasync/sync_client.hpp"

#include <algorithm>
#include <iostream>
#include <vector>

namespace pesasync {

SyncWorker::SyncWorker(Ledger& ledger, std::string server_url, std::filesystem::path checkpoint_path)
    : ledger_(ledger), server_url_(std::move(server_url)), checkpoint_(std::move(checkpoint_path)) {}

SyncWorker::~SyncWorker() { stop(); }

void SyncWorker::start() {
    if (running_.exchange(true)) return;
    thread_ = std::thread(&SyncWorker::run, this);
}

void SyncWorker::stop() {
    if (!running_.exchange(false)) return;
    wait_condition_.notify_all();
    if (thread_.joinable()) thread_.join();
}

bool SyncWorker::wait_or_stop(const std::chrono::seconds duration) {
    std::unique_lock<std::mutex> lock(wait_mutex_);
    return wait_condition_.wait_for(lock, duration, [this] { return !running_.load(); });
}

void SyncWorker::run() {
    constexpr std::chrono::seconds minimum_retry{2};
    constexpr std::chrono::seconds maximum_retry{30};
    auto retry_delay = minimum_retry;

    while (running_) {
        std::vector<Transaction> transactions;
        std::size_t synced_count = 0;
        if (!ledger_.read_all_transactions(transactions) || !checkpoint_.load(synced_count)) {
            std::cerr << "[sync] Could not read the WAL or sync checkpoint. Retrying in " << retry_delay.count() << "s.\n";
        } else {
            if (synced_count > transactions.size()) {
                synced_count = 0;
                if (!checkpoint_.save(0)) std::cerr << "[sync] Could not reset an out-of-date checkpoint.\n";
            }
            if (synced_count == transactions.size()) {
                retry_delay = minimum_retry;
                if (wait_or_stop(minimum_retry)) return;
                continue;
            }

            std::vector<Transaction> pending(transactions.begin() + static_cast<std::ptrdiff_t>(synced_count), transactions.end());
            const auto result = sync_to_server(pending, server_url_);
            if (result.success && checkpoint_.save(synced_count + pending.size())) {
                std::cout << "[sync] " << result.message << '\n';
                retry_delay = minimum_retry;
                if (wait_or_stop(minimum_retry)) return;
                continue;
            }
            std::cerr << "[sync] " << result.message << " Retrying in " << retry_delay.count() << "s.\n";
        }

        if (wait_or_stop(retry_delay)) return;
        retry_delay = std::min(retry_delay * 2, maximum_retry);
    }
}

}  // namespace pesasync
