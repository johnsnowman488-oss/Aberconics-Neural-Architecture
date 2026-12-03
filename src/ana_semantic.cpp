#include "ana_semantic.hpp"
#include <algorithm>
#include <stdexcept>

namespace ana::neural {

SemanticRelationEncoder::SemanticRelationEncoder(std::size_t max_records)
    : max_records_(max_records) {
    if (max_records_ == 0) throw std::invalid_argument("semantic relation capacity must be positive");
}

SemanticRelationBatch SemanticRelationEncoder::encode(
    const relational::StoreSnapshot& snapshot,
    const std::vector<relational::RelationFact>& retrieved,
    const std::string& retrieval_status,
    const std::vector<std::pair<std::string, std::string>>& conflicts) const {
    SemanticRelationBatch batch;
    batch.retrieval_status = retrieval_status;
    batch.conflicts = conflicts;
    batch.total_count = retrieved.size();

    std::vector<relational::RelationFact> canonical = retrieved;
    std::sort(canonical.begin(), canonical.end(),
              [](const auto& a, const auto& b) { return a.id < b.id; });
    for (std::size_t i = 1; i < canonical.size(); ++i) {
        if (canonical[i - 1].id == canonical[i].id)
            throw std::invalid_argument("semantic relation batch contains duplicate fact IDs");
    }

    batch.overflow_count = canonical.size() > max_records_
        ? canonical.size() - max_records_ : 0;
    batch.overflow = batch.overflow_count != 0;
    const auto count = std::min(canonical.size(), max_records_);
    batch.records.reserve(count);
    for (std::size_t i = 0; i < count; ++i) {
        const auto& fact = canonical[i];
        const auto active = snapshot.activation.find(fact.id);
        if (active == snapshot.activation.end())
            throw std::invalid_argument("semantic encoding snapshot lacks activation state for fact " + fact.id);
        SemanticRelationRecord record;
        record.fact_id = fact.id;
        record.subject = fact.subject;
        record.predicate = fact.predicate;
        record.object = fact.object;
        record.evidence_id = fact.source_evidence_id;
        record.event_time = fact.event_time;
        record.observed_time = fact.observed_time;
        record.valid_until_available = fact.valid_until.has_value();
        if (fact.valid_until) record.valid_until = *fact.valid_until;
        record.supersedes_available = fact.supersedes.has_value();
        if (fact.supersedes) record.supersedes = *fact.supersedes;
        record.active = active->second;
        // Context is deliberately unavailable: RelationFact has no context field.
        record.context_available = false;
        batch.records.push_back(std::move(record));
    }

    for (const auto& entry : snapshot.schema.inverses)
        batch.inverse_rules.push_back(entry);
    for (const auto& entry : snapshot.schema.compositions)
        batch.composition_rules.push_back(
            {entry.first.first, entry.first.second, entry.second});
    batch.functional_predicates = snapshot.schema.functional_predicates;
    std::sort(batch.functional_predicates.begin(), batch.functional_predicates.end());
    return batch;
}

} // namespace ana::neural
