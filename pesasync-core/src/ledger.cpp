#include "pesasync/ledger.hpp"

#include <utility>

namespace pesasync {
Ledger::Ledger(std::filesystem::path wal_path) : wal_(std::move(wal_path)) {}

void Ledger::set_balance(const std::string& phone, const std::int64_t amount_kes) {
    std::lock_guard<std::mutex> lock(mutex_);
    balances_[phone] = amount_kes;
}

TransactionResult Ledger::process(const Transaction& transaction) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (transaction.amount_kes <= 0) return TransactionResult::InvalidAmount;
    if (processed_ids_.find(transaction.id) != processed_ids_.end()) return TransactionResult::Duplicate;
    const auto sender = balances_.find(transaction.sender_phone);
    if (sender == balances_.end() || sender->second < transaction.amount_kes) return TransactionResult::InsufficientFunds;
    if (!wal_.append(transaction)) return TransactionResult::StorageFailure;
    balances_[transaction.sender_phone] -= transaction.amount_kes;
    balances_[transaction.receiver_till] += transaction.amount_kes;
    processed_ids_.insert(transaction.id);
    return TransactionResult::Accepted;
}

bool Ledger::recover() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::vector<Transaction> transactions;
    if (!wal_.read_all(transactions)) return false;

    for (const auto& transaction : transactions) {
        if (transaction.amount_kes <= 0 || processed_ids_.find(transaction.id) != processed_ids_.end() ||
            balances_.find(transaction.sender_phone) == balances_.end() ||
            balances_[transaction.sender_phone] < transaction.amount_kes) {
            return false;
        }
        balances_[transaction.sender_phone] -= transaction.amount_kes;
        balances_[transaction.receiver_till] += transaction.amount_kes;
        processed_ids_.insert(transaction.id);
    }
    return true;
}

bool Ledger::read_all_transactions(std::vector<Transaction>& transactions) const {
    std::lock_guard<std::mutex> lock(mutex_);
    return wal_.read_all(transactions);
}

std::int64_t Ledger::balance_of(const std::string& phone) const {
    std::lock_guard<std::mutex> lock(mutex_);
    const auto found = balances_.find(phone);
    return found == balances_.end() ? 0 : found->second;
}

const char* to_string(const TransactionResult result) {
    switch (result) {
        case TransactionResult::Accepted: return "ACCEPTED";
        case TransactionResult::Duplicate: return "DUPLICATE_REJECTED";
        case TransactionResult::InvalidAmount: return "INVALID_AMOUNT";
        case TransactionResult::InsufficientFunds: return "INSUFFICIENT_FUNDS";
        case TransactionResult::StorageFailure: return "STORAGE_FAILURE";
    }
    return "UNKNOWN";
}
}  // namespace pesasync
