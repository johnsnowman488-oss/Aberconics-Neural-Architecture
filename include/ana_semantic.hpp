#pragma once
#include "ana_neural.hpp"
#include "ana_relational.hpp"
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ana::neural {

struct SemanticCompositionRule {
    std::string left_predicate, right_predicate, result_predicate;
};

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

} // namespace ana::neural
