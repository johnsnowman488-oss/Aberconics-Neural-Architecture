#include "ana_semantic.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ana::neural {
namespace {
std::uint64_t fnv1a(const std::string& value) {
    std::uint64_t hash = 14695981039346656037ULL;
    for (unsigned char c : value) { hash ^= c; hash *= 1099511628211ULL; }
    return hash;
}
std::string field(const char* role, const std::string& value) {
    return std::string(role) + ":" + std::to_string(value.size()) + ":" + value;
}
std::string triple(const SemanticRelationRecord& r) {
    return field("S", r.subject) + "|" + field("P", r.predicate) + "|" + field("O", r.object);
}
std::string exact_number(double value) {
    if (!std::isfinite(value)) throw std::invalid_argument("semantic relation contains non-finite temporal metadata");
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return out.str();
}
double bounded_mean(long double sum, std::size_t count) {
    if (!count) return 0.0;
    return static_cast<double>(sum / static_cast<long double>(count));
}
}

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
    std::sort(batch.inverse_rules.begin(), batch.inverse_rules.end());
    std::sort(batch.composition_rules.begin(), batch.composition_rules.end(),
              [](const auto& a, const auto& b) {
                  if (a.left_predicate != b.left_predicate) return a.left_predicate < b.left_predicate;
                  if (a.right_predicate != b.right_predicate) return a.right_predicate < b.right_predicate;
                  return a.result_predicate < b.result_predicate;
              });
    std::sort(batch.conflicts.begin(), batch.conflicts.end());
    return batch;
}

SemanticFeatureProjector::SemanticFeatureProjector(std::size_t dimension, double time_scale)
    : dimension_(dimension), time_scale_(time_scale) {
    if (dimension_ <= SummaryDimensions)
        throw std::invalid_argument("semantic projection dimension must exceed summary dimension");
    if (!std::isfinite(time_scale_) || time_scale_ <= 0.0)
        throw std::invalid_argument("semantic projection time scale must be finite and positive");
}

SemanticProjection SemanticFeatureProjector::project(const SemanticRelationBatch& batch) const {
    SemanticProjection out;
    out.values.assign(dimension_, 0.0);
    out.version = Version;
    out.records_projected = batch.records.size();
    out.overflow_count = batch.overflow_count;
    const std::size_t hash_dimension = dimension_ - SummaryDimensions;
    std::vector<std::string> tokens;
    tokens.reserve(batch.records.size() * 8 + batch.inverse_rules.size() * 2 +
                   batch.composition_rules.size() * 3 + batch.functional_predicates.size() +
                   batch.conflicts.size() * 2 + 4);

    tokens.push_back("retrieval-status:" + batch.retrieval_status);
    tokens.push_back(std::string("overflow:") + (batch.overflow ? "true" : "false"));
    for (const auto& r : batch.records) {
        tokens.push_back(field("fact-id", r.fact_id));
        tokens.push_back(field("subject", r.subject));
        tokens.push_back(field("predicate", r.predicate));
        tokens.push_back(field("object", r.object));
        tokens.push_back(field("evidence", r.evidence_id));
        tokens.push_back("triple:" + triple(r));
        tokens.push_back(field("event-time", exact_number(r.event_time)));
        tokens.push_back(field("observed-time", exact_number(r.observed_time)));
        if (r.valid_until_available)
            tokens.push_back(field("valid-until", exact_number(r.valid_until)));
        tokens.push_back(std::string("active:") + (r.active ? "true" : "false"));
        tokens.push_back(std::string("valid-until-available:") + (r.valid_until_available ? "true" : "false"));
        tokens.push_back(std::string("supersedes-available:") + (r.supersedes_available ? "true" : "false"));
        tokens.push_back(std::string("context-available:") + (r.context_available ? "true" : "false"));
        if (r.supersedes_available) tokens.push_back(field("supersedes", r.supersedes));
    }
    for (const auto& rule : batch.inverse_rules)
        tokens.push_back("inverse:" + field("from", rule.first) + "|" + field("to", rule.second));
    for (const auto& rule : batch.composition_rules)
        tokens.push_back("composition:" + field("left", rule.left_predicate) + "|" +
                         field("right", rule.right_predicate) + "|" +
                         field("result", rule.result_predicate));
    for (const auto& predicate : batch.functional_predicates)
        tokens.push_back(field("functional", predicate));
    for (auto conflict : batch.conflicts) {
        if (conflict.second < conflict.first) std::swap(conflict.first, conflict.second);
        tokens.push_back("conflict:" + field("first", conflict.first) + "|" +
                         field("second", conflict.second));
    }
    std::sort(tokens.begin(), tokens.end());

    std::map<std::size_t, std::string> occupied;
    for (const auto& token : tokens) {
        const auto hash = fnv1a(token);
        const std::size_t bucket = static_cast<std::size_t>(hash % hash_dimension);
        const double sign = (hash & (1ULL << 63)) ? 1.0 : -1.0;
        out.values[bucket] += sign;
        const auto found = occupied.find(bucket);
        if (found == occupied.end()) occupied.emplace(bucket, token);
        else if (found->second != token) ++out.collision_count;
        ++out.token_count;
    }
    if (out.token_count) {
        const double scale = std::sqrt(static_cast<double>(out.token_count));
        for (std::size_t i = 0; i < hash_dimension; ++i) out.values[i] /= scale;
    }

    long double event_sum = 0.0L, observed_sum = 0.0L, valid_until_sum = 0.0L;
    long double active_count = 0.0L, valid_count = 0.0L, supersedes_count = 0.0L, context_count = 0.0L;
    std::vector<const SemanticRelationRecord*> canonical_records;
    canonical_records.reserve(batch.records.size());
    for (const auto& record : batch.records) canonical_records.push_back(&record);
    std::sort(canonical_records.begin(), canonical_records.end(),
              [](const auto* a, const auto* b) { return a->fact_id < b->fact_id; });
    for (const auto* record : canonical_records) {
        const auto& r = *record;
        if (!std::isfinite(r.event_time) || !std::isfinite(r.observed_time) ||
            (r.valid_until_available && !std::isfinite(r.valid_until)))
            throw std::invalid_argument("semantic relation contains non-finite temporal metadata");
        event_sum += std::tanh(r.event_time / time_scale_);
        observed_sum += std::tanh(r.observed_time / time_scale_);
        if (r.valid_until_available) {
            valid_until_sum += std::tanh(r.valid_until / time_scale_);
            valid_count += 1.0L;
        }
        if (r.active) active_count += 1.0L;
        if (r.supersedes_available) supersedes_count += 1.0L;
        if (r.context_available) context_count += 1.0L;
    }
    const double n = static_cast<double>(batch.records.size());
    const std::size_t s = hash_dimension;
    out.values[s + 0] = bounded_mean(event_sum, batch.records.size());
    out.values[s + 1] = bounded_mean(observed_sum, batch.records.size());
    out.values[s + 2] = bounded_mean(valid_until_sum, static_cast<std::size_t>(valid_count));
    out.values[s + 3] = n ? static_cast<double>(active_count / n) : 0.0;
    out.values[s + 4] = n ? static_cast<double>(valid_count / n) : 0.0;
    out.values[s + 5] = n ? static_cast<double>(supersedes_count / n) : 0.0;
    out.values[s + 6] = n ? static_cast<double>(context_count / n) : 0.0;
    out.values[s + 7] = batch.total_count
        ? static_cast<double>(batch.overflow_count) / static_cast<double>(batch.total_count) : 0.0;
    out.values[s + 8] = static_cast<double>(batch.conflicts.size()) /
                        static_cast<double>(batch.records.size() + batch.conflicts.size() + 1);
    out.values[s + 9] = static_cast<double>(batch.total_count) /
                        static_cast<double>(batch.total_count + 1);
    return out;
}

} // namespace ana::neural
