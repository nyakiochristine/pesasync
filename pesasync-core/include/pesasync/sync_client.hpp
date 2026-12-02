#pragma once

#include "pesasync/transaction.hpp"

#include <string>
#include <vector>

namespace pesasync {

struct SyncResponse {
    bool success;
    std::string message;
};

SyncResponse sync_to_server(const std::vector<Transaction>& transactions, const std::string& server_url);

}  // namespace pesasync
