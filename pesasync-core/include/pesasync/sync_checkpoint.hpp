#pragma once

#include <cstddef>
#include <filesystem>

namespace pesasync {

class SyncCheckpoint {
public:
    explicit SyncCheckpoint(std::filesystem::path path);

    bool load(std::size_t& synced_record_count) const;
    bool save(std::size_t synced_record_count) const;

private:
    std::filesystem::path path_;
};

}  // namespace pesasync
