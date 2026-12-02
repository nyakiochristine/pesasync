#pragma once

#include <cstdint>
#include <string>

namespace pesasync {
struct Transaction {
    std::string id;
    std::string sender_phone;
    std::string receiver_till;
    std::int64_t amount_kes;
    std::uint64_t nonce;
    // Unix time in milliseconds, captured when the offline payment is created.
    std::uint64_t created_at_epoch_ms{0};
};
}  // namespace pesasync
