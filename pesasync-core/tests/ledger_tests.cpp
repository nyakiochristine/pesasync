#include "pesasync/ledger.hpp"
#include "pesasync/sync_checkpoint.hpp"

#include <chrono>
#include <filesystem>
#include <iostream>
#include <string>

namespace {
int failures = 0;

void expect(const bool condition, const std::string& description) {
    if (!condition) {
        std::cerr << "FAIL: " << description << '\n';
        ++failures;
    }
}

std::filesystem::path temporary_wal(const std::string& name) {
    const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
    return std::filesystem::temp_directory_path() / ("pesasync-" + name + "-" + std::to_string(ticks) + ".wal");
}

pesasync::Transaction payment(const std::string& id, const std::int64_t amount) {
    return {id, "0712345678", "DUKA_04", amount, 1, 1'796'213'000'000};
}

void duplicate_payments_are_rejected() {
    const auto wal = temporary_wal("duplicate");
    pesasync::Ledger ledger(wal);
    ledger.set_balance("0712345678", 1'000);
    const auto transaction = payment("TX-DUPLICATE", 250);
    expect(ledger.process(transaction) == pesasync::TransactionResult::Accepted, "first payment is accepted");
    expect(ledger.process(transaction) == pesasync::TransactionResult::Duplicate, "same transaction ID is rejected");
    expect(ledger.balance_of("0712345678") == 750, "duplicate does not change sender balance");
    std::filesystem::remove(wal);
}

void insufficient_funds_are_rejected() {
    const auto wal = temporary_wal("funds");
    pesasync::Ledger ledger(wal);
    ledger.set_balance("0712345678", 100);
    expect(ledger.process(payment("TX-INSUFFICIENT", 250)) == pesasync::TransactionResult::InsufficientFunds,
           "overspending is rejected");
    expect(ledger.balance_of("0712345678") == 100, "rejected payment does not change balance");
    std::filesystem::remove(wal);
}

void wal_recovery_restores_balances_and_replay_protection() {
    const auto wal = temporary_wal("recovery");
    const auto transaction = payment("TX-RECOVER", 250);
    {
        pesasync::Ledger original(wal);
        original.set_balance("0712345678", 1'000);
        expect(original.process(transaction) == pesasync::TransactionResult::Accepted, "recovery fixture is persisted");
    }
    pesasync::Ledger recovered(wal);
    recovered.set_balance("0712345678", 1'000);
    expect(recovered.recover(), "WAL recovers successfully");
    expect(recovered.balance_of("0712345678") == 750, "recovered sender balance is correct");
    expect(recovered.balance_of("DUKA_04") == 250, "recovered merchant balance is correct");
    expect(recovered.process(transaction) == pesasync::TransactionResult::Duplicate, "recovered transaction ID remains protected");
    std::filesystem::remove(wal);
}

void sync_checkpoint_survives_restart() {
    const auto checkpoint_path = temporary_wal("checkpoint");
    pesasync::SyncCheckpoint checkpoint(checkpoint_path);
    expect(checkpoint.save(42), "sync checkpoint is written");
    std::size_t recovered_count = 0;
    pesasync::SyncCheckpoint restarted(checkpoint_path);
    expect(restarted.load(recovered_count), "sync checkpoint reloads successfully");
    expect(recovered_count == 42, "sync checkpoint keeps the acknowledged WAL position");
    std::filesystem::remove(checkpoint_path);
}
}  // namespace

int main() {
    duplicate_payments_are_rejected();
    insufficient_funds_are_rejected();
    wal_recovery_restores_balances_and_replay_protection();
    sync_checkpoint_survives_restart();
    if (failures == 0) std::cout << "All ledger tests passed.\n";
    return failures == 0 ? 0 : 1;
}
