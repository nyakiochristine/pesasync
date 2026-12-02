#include "pesasync/ledger.hpp"
#include "pesasync/sync_client.hpp"
#include "pesasync/sync_worker.hpp"

#include <atomic>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {
std::uint64_t now_epoch_ms() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}

void run_demo(bool reset) {
    const std::filesystem::path wal_path = "data/offline_ledger.wal";
    if (reset) pesasync::WriteAheadLog(wal_path).clear();
    pesasync::Ledger ledger(wal_path);
    ledger.set_balance("0712345678", 1'000);
    if (!ledger.recover()) { std::cerr << "Could not recover WAL; it may be corrupt.\n"; return; }
    const pesasync::Transaction payment{"TX-001", "0712345678", "DUKA_04", 250, 1, now_epoch_ms()};
    std::cout << "Payment: " << pesasync::to_string(ledger.process(payment)) << '\n';
    std::cout << "Duplicate payment: " << pesasync::to_string(ledger.process(payment)) << '\n';
    std::cout << "Customer balance: KES " << ledger.balance_of("0712345678") << '\n';
    std::cout << "Merchant balance: KES " << ledger.balance_of("DUKA_04") << '\n';
}

void run_stress(std::size_t count) {
    const std::filesystem::path wal_path = "data/stress_ledger.wal";
    pesasync::WriteAheadLog(wal_path).clear();
    pesasync::Ledger ledger(wal_path);
    ledger.set_balance("STRESS_SENDER", static_cast<std::int64_t>(count) + 1);
    const unsigned int workers = std::max(1u, std::thread::hardware_concurrency());
    std::atomic<std::size_t> next_id{0};
    std::atomic<std::size_t> accepted{0};
    std::atomic<long long> total_latency_us{0};
    std::vector<std::thread> pool;
    const auto started = std::chrono::steady_clock::now();
    for (unsigned int worker = 0; worker < workers; ++worker) {
        pool.emplace_back([&] {
            while (true) {
                const std::size_t id = next_id.fetch_add(1);
                if (id >= count) return;
                const auto transaction_started = std::chrono::steady_clock::now();
                const pesasync::Transaction transaction{
                    "STRESS-" + std::to_string(id), "STRESS_SENDER", "STRESS_DUKA", 1, id, now_epoch_ms()};
                if (ledger.process(transaction) == pesasync::TransactionResult::Accepted) ++accepted;
                total_latency_us += std::chrono::duration_cast<std::chrono::microseconds>(
                    std::chrono::steady_clock::now() - transaction_started).count();
            }
        });
    }
    for (auto& worker : pool) worker.join();
    const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
    std::cout << "Stress test: " << count << " transactions, " << workers << " workers\n";
    std::cout << "Accepted: " << accepted << ", rejected: " << count - accepted << '\n';
    std::cout << "Throughput: " << static_cast<double>(accepted) / seconds << " durable TPS\n";
    std::cout << "Average transaction latency: " << static_cast<double>(total_latency_us) / count / 1'000.0 << " ms\n";
}
}  // namespace

int main(int argc, char* argv[]) {
    if (argc >= 2 && std::string(argv[1]) == "--background-sync") {
        const std::string url = argc == 3 ? argv[2] : "http://localhost:8080";
        pesasync::Ledger ledger("data/offline_ledger.wal");
        pesasync::SyncWorker worker(ledger, url, "data/sync_state");
        worker.start();
        std::cout << "Background sync is running for " << url << ". Press Ctrl+C to stop.\n";
        while (true) std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    if (argc >= 2 && std::string(argv[1]) == "--sync") {
        const std::string url = argc == 3 ? argv[2] : "http://localhost:8080";
        pesasync::Ledger ledger("data/offline_ledger.wal");
        std::vector<pesasync::Transaction> transactions;
        if (!ledger.read_all_transactions(transactions)) {
            std::cerr << "Could not read the offline WAL.\n";
            return 1;
        }
        if (transactions.empty()) {
            std::cout << "No offline transactions to sync.\n";
            return 0;
        }
        const auto result = pesasync::sync_to_server(transactions, url);
        std::cout << result.message << '\n';
        return result.success ? 0 : 1;
    }
    if (argc == 3 && std::string(argv[1]) == "--stress") {
        const auto count = static_cast<std::size_t>(std::strtoull(argv[2], nullptr, 10));
        if (count == 0) { std::cerr << "Usage: pesasync-core --stress <positive transaction count>\n"; return 1; }
        run_stress(count);
        return 0;
    }
    run_demo(argc > 1 && std::string(argv[1]) == "--fresh");
}
