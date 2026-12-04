#pragma once

#include "ana_temporal.hpp"

#include <cstdint>
#include <filesystem>
#include <string>

namespace ana::history {

enum class CapturePoint : std::uint8_t { BeforeCycle=1, AfterCycle=2 };

struct SnapshotIdentity {
    std::string snapshot_id;
    std::string stream_id;
    std::string experience_id;
    std::uint64_t encounter_sequence=0;
    std::string cycle_id;
    CapturePoint capture_point=CapturePoint::AfterCycle;
    std::string source_commit;
    std::string config_fingerprint;
    void validate() const;
};

struct SnapshotReference {
    std::uint32_t schema_version=1;
    std::string reference_kind="SOE_STATE_SNAPSHOT";
    std::string snapshot_id;
    std::string stream_id;
    std::string experience_id;
    std::uint64_t encounter_sequence=0;
    std::string cycle_id;
    CapturePoint capture_point=CapturePoint::AfterCycle;
    std::string source_commit;
    std::string config_fingerprint;
    std::string digest_sha256;
    std::uint64_t payload_bytes=0;
    void validate() const;
};

class SnapshotStore {
public:
    explicit SnapshotStore(std::filesystem::path root);
    SnapshotReference put(const SnapshotIdentity& identity,
                          const temporal::Snapshot& snapshot);
    temporal::Snapshot read(const SnapshotReference& reference) const;
    void verify(const SnapshotReference& reference) const;
    std::uint64_t stored_payload_bytes() const;
    const std::filesystem::path& root() const noexcept { return root_; }
private:
    std::filesystem::path object_path(const std::string& digest) const;
    std::filesystem::path identity_path(const std::string& stream_id,
                                        const std::string& snapshot_id) const;
    std::filesystem::path root_;
};

std::string capture_point_name(CapturePoint point);

} // namespace ana::history
