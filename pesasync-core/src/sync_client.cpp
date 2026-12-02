#include "pesasync/sync_client.hpp"

#include <chrono>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <sstream>

#include <httplib.h>
#include <nlohmann/json.hpp>

namespace {
std::string to_iso_timestamp(const std::uint64_t epoch_ms) {
    const std::time_t time = static_cast<std::time_t>(epoch_ms / 1'000);
    std::tm utc{};
    gmtime_r(&time, &utc);
    std::ostringstream output;
    output << std::put_time(&utc, "%Y-%m-%dT%H:%M:%SZ");
    return output.str();
}

std::uint64_t current_epoch_ms() {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count());
}
}  // namespace

namespace pesasync {

SyncResponse sync_to_server(const std::vector<Transaction>& transactions, const std::string& server_url) {
    nlohmann::json batch;
    batch["transactions"] = nlohmann::json::array();
    for (const auto& transaction : transactions) {
        batch["transactions"].push_back({
            {"txId", transaction.id},
            {"senderPhone", transaction.sender_phone},
            {"receiverTill", transaction.receiver_till},
            {"amountKes", transaction.amount_kes},
            {"nonce", transaction.nonce},
            {"timestamp", to_iso_timestamp(transaction.created_at_epoch_ms == 0 ? current_epoch_ms() : transaction.created_at_epoch_ms)},
        });
    }

    httplib::Client client(server_url);
    client.set_connection_timeout(5, 0);
    const char* username = std::getenv("PESASYNC_USERNAME");
    const char* password = std::getenv("PESASYNC_PASSWORD");
    client.set_basic_auth(username == nullptr ? "admin" : username,
                          password == nullptr ? "pesasync-local-only" : password);
    const auto response = client.Post("/api/v1/sync", batch.dump(), "application/json");
    if (!response) return {false, "Could not reach " + server_url};
    if (response->status < 200 || response->status >= 300) {
        return {false, "Server returned HTTP " + std::to_string(response->status) + ": " + response->body};
    }

    try {
        const auto result = nlohmann::json::parse(response->body);
        return {true, "Sync complete — accepted: " + std::to_string(result.value("accepted", 0)) +
                      ", duplicates: " + std::to_string(result.value("duplicates", 0)) +
                      ", flagged: " + std::to_string(result.value("flaggedFraud", 0))};
    } catch (const nlohmann::json::exception&) {
        return {false, "Server returned invalid JSON"};
    }
}

}  // namespace pesasync
