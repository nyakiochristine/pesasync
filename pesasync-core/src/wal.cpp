#include "pesasync/wal.hpp"

#include <cstdint>
#include <fstream>
#include <string>
#include <system_error>

#include <fcntl.h>
#include <unistd.h>

namespace {
constexpr char kMagicV1[] = "PESAWAL1";
constexpr char kMagicV2[] = "PESAWAL2";
constexpr std::uint32_t kMaximumStringLength = 1'024;

template <typename T>
bool write_value(std::ostream& stream, const T& value) {
    stream.write(reinterpret_cast<const char*>(&value), sizeof(value));
    return static_cast<bool>(stream);
}

template <typename T>
bool read_value(std::istream& stream, T& value) {
    stream.read(reinterpret_cast<char*>(&value), sizeof(value));
    return static_cast<bool>(stream);
}

bool write_string(std::ostream& stream, const std::string& value) {
    const auto length = static_cast<std::uint32_t>(value.size());
    return value.size() <= kMaximumStringLength && write_value(stream, length) &&
           (stream.write(value.data(), length), static_cast<bool>(stream));
}

bool read_string(std::istream& stream, std::string& value) {
    std::uint32_t length = 0;
    if (!read_value(stream, length) || length > kMaximumStringLength) return false;
    value.resize(length);
    stream.read(value.data(), length);
    return static_cast<bool>(stream);
}

bool write_transaction(std::ostream& stream, const pesasync::Transaction& transaction, const bool include_timestamp) {
    const bool basic_record = write_string(stream, transaction.id) &&
                              write_string(stream, transaction.sender_phone) &&
                              write_string(stream, transaction.receiver_till) &&
                              write_value(stream, transaction.amount_kes) &&
                              write_value(stream, transaction.nonce);
    return basic_record && (!include_timestamp || write_value(stream, transaction.created_at_epoch_ms));
}

bool sync_file(const std::filesystem::path& path) {
    const int descriptor = open(path.c_str(), O_RDONLY);
    if (descriptor == -1) return false;
    const bool success = fsync(descriptor) == 0;
    close(descriptor);
    return success;
}
}  // namespace

namespace pesasync {

WriteAheadLog::WriteAheadLog(std::filesystem::path path) : path_(std::move(path)) {}

bool WriteAheadLog::append(const Transaction& transaction) const {
    std::error_code error;
    std::filesystem::create_directories(path_.parent_path(), error);
    if (error) return false;

    const bool new_file = !std::filesystem::exists(path_);
    if (!new_file) {
        std::ifstream existing(path_, std::ios::binary);
        char magic[sizeof(kMagicV1) - 1]{};
        existing.read(magic, sizeof(magic));
        if (!existing) return false;
        if (std::string(magic, sizeof(magic)) == kMagicV1) {
            std::vector<Transaction> existing_transactions;
            if (!read_all(existing_transactions)) return false;
            const auto temporary_path = path_.string() + ".migrating";
            std::ofstream migrated(temporary_path, std::ios::binary | std::ios::trunc);
            if (!migrated) return false;
            migrated.write(kMagicV2, sizeof(kMagicV2) - 1);
            for (const auto& existing_transaction : existing_transactions) {
                if (!write_transaction(migrated, existing_transaction, true)) return false;
            }
            migrated.flush();
            migrated.close();
            if (!sync_file(temporary_path)) return false;
            std::filesystem::rename(temporary_path, path_, error);
            if (error) return false;
        } else if (std::string(magic, sizeof(magic)) != kMagicV2) {
            return false;
        }
    }
    std::ofstream stream(path_, std::ios::binary | std::ios::app);
    if (!stream) return false;
    if (new_file) stream.write(kMagicV2, sizeof(kMagicV2) - 1);
    const bool written = write_transaction(stream, transaction, true);
    stream.flush();
    stream.close();
    return written && sync_file(path_);
}

bool WriteAheadLog::read_all(std::vector<Transaction>& transactions) const {
    transactions.clear();
    if (!std::filesystem::exists(path_)) return true;

    std::ifstream stream(path_, std::ios::binary);
    char magic[sizeof(kMagicV1) - 1]{};
    stream.read(magic, sizeof(magic));
    if (!stream) return false;
    const bool version_one = std::string(magic, sizeof(magic)) == kMagicV1;
    const bool version_two = std::string(magic, sizeof(magic)) == kMagicV2;
    if (!version_one && !version_two) return false;

    while (stream.peek() != std::char_traits<char>::eof()) {
        Transaction transaction;
        if (!read_string(stream, transaction.id) ||
            !read_string(stream, transaction.sender_phone) ||
            !read_string(stream, transaction.receiver_till) ||
            !read_value(stream, transaction.amount_kes) ||
            !read_value(stream, transaction.nonce) ||
            (version_two && !read_value(stream, transaction.created_at_epoch_ms))) {
            // An interrupted append can leave only the final record incomplete.
            // Earlier fsynced records remain safe and can still be replayed.
            return stream.eof();
        }
        transactions.push_back(std::move(transaction));
    }
    return true;
}

bool WriteAheadLog::clear() const {
    std::error_code error;
    std::filesystem::remove(path_, error);
    return !error;
}

}  // namespace pesasync
