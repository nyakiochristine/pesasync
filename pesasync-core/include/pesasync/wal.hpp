#pragma once

#include "pesasync/transaction.hpp"

#include <filesystem>
#include <vector>

namespace pesasync {

class WriteAheadLog {
public:
    explicit WriteAheadLog(std::filesystem::path path);

    bool append(const Transaction& transaction) const;
    bool read_all(std::vector<Transaction>& transactions) const;
    bool clear() const;

private:
    std::filesystem::path path_;
};

}  // namespace pesasync
