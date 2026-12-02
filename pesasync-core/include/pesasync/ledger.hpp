#pragma once

#include "pesasync/transaction.hpp"
#include "pesasync/wal.hpp"

#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pesasync {
enum class TransactionResult { Accepted, Duplicate, InvalidAmount, InsufficientFunds, StorageFailure };

class Ledger {
public:
    explicit Ledger(std::filesystem::path wal_path);
    void set_balance(const std::string& phone, std::int64_t amount_kes);
    TransactionResult process(const Transaction& transaction);
    bool recover();
    bool read_all_transactions(std::vector<Transaction>& transactions) const;
    std::int64_t balance_of(const std::string& phone) const;

private:
    std::unordered_map<std::string, std::int64_t> balances_;
    std::unordered_set<std::string> processed_ids_;
    WriteAheadLog wal_;
    mutable std::mutex mutex_;
};

const char* to_string(TransactionResult result);
}  // namespace pesasync
