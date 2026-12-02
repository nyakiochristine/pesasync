#include "pesasync/sync_checkpoint.hpp"

#include <fstream>
#include <system_error>

#include <fcntl.h>
#include <unistd.h>

namespace {
bool sync_file(const std::filesystem::path& path) {
    const int descriptor = open(path.c_str(), O_RDONLY);
    if (descriptor == -1) return false;
    const bool success = fsync(descriptor) == 0;
    close(descriptor);
    return success;
}
}  // namespace

namespace pesasync {

SyncCheckpoint::SyncCheckpoint(std::filesystem::path path) : path_(std::move(path)) {}

bool SyncCheckpoint::load(std::size_t& synced_record_count) const {
    synced_record_count = 0;
    if (!std::filesystem::exists(path_)) return true;
    std::ifstream input(path_);
    unsigned long long stored_count = 0;
    input >> stored_count;
    if (!input) return false;
    synced_record_count = static_cast<std::size_t>(stored_count);
    return true;
}

bool SyncCheckpoint::save(const std::size_t synced_record_count) const {
    std::error_code error;
    std::filesystem::create_directories(path_.parent_path(), error);
    if (error) return false;

    const auto temporary_path = path_.string() + ".tmp";
    std::ofstream output(temporary_path, std::ios::trunc);
    if (!output) return false;
    output << synced_record_count << '\n';
    output.flush();
    output.close();
    if (!sync_file(temporary_path)) return false;
    std::filesystem::rename(temporary_path, path_, error);
    return !error;
}

}  // namespace pesasync
