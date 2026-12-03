#pragma once
#include "ana_neural.hpp"
#include "ana_relational.hpp"
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ana::neural {

class SemanticRelationEncoder {
public:
    explicit SemanticRelationEncoder(std::size_t max_records = 256);
    SemanticRelationBatch encode(
        const relational::StoreSnapshot& snapshot,
        const std::vector<relational::RelationFact>& retrieved,
        const std::string& retrieval_status,
        const std::vector<std::pair<std::string, std::string>>& conflicts = {}) const;
private:
    std::size_t max_records_;
};

// Deterministic signed feature hashing of typed categorical relation content.
// The final ten coordinates carry bounded temporal/availability summaries.
class SemanticFeatureProjector {
public:
    static constexpr const char* Version = "ana-semantic-feature-hash-v1";
    static constexpr std::size_t SummaryDimensions = 10;
    explicit SemanticFeatureProjector(std::size_t dimension = 128, double time_scale = 1.0);
    SemanticProjection project(const SemanticRelationBatch& batch) const;
    std::size_t dimension() const noexcept { return dimension_; }
private:
    std::size_t dimension_;
    double time_scale_;
};

} // namespace ana::neural
