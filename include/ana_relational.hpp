#pragma once
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace ana::relational {

struct RelationFact {
    std::string id, subject, predicate, object, source_evidence_id;
    double event_time = 0.0;
    double observed_time = 0.0;
    std::optional<double> valid_until;
    std::optional<std::string> supersedes;
};

struct RelationSchema {
    std::map<std::string, std::string> inverses;
    std::map<std::pair<std::string, std::string>, std::string> compositions;
    std::vector<std::string> functional_predicates;
};

struct RetrievalQuery {
    std::optional<std::string> subject, predicate, object, source_evidence_id;
    std::optional<double> as_of;
};

enum class RetrievalStatus { NoResult, Unique, Ambiguous, Conflict };

struct RetrievalResult {
    RetrievalStatus status = RetrievalStatus::NoResult;
    std::vector<RelationFact> facts;
    std::vector<std::pair<std::string, std::string>> conflicts;
};

struct CompositionResult {
    std::string subject, predicate, object;
    std::string left_witness_id, right_witness_id;
};

struct LineageTrace {
    std::vector<std::string> ancestors;
    std::vector<std::string> descendants;
};

struct StoreSnapshot {
    RelationSchema schema;
    std::vector<RelationFact> facts;
    std::map<std::string, bool> activation;
};

struct StoreStats {
    std::size_t fact_count = 0;
    std::size_t active_count = 0;
    std::size_t entity_count = 0;
    std::size_t revision_count = 0;
};

class Store {
public:
    explicit Store(RelationSchema schema = {});
    void insert(const RelationFact& fact);
    bool Resolve(const std::string& entity_id) const;
    std::optional<CompositionResult> Compose(const std::string& left_id,
                                              const std::string& right_id) const;
    std::vector<RelationFact> Retrieve(const RetrievalQuery& query = {}) const;
    RetrievalResult Query(const RetrievalQuery& query = {}) const;
    std::vector<std::pair<std::string, std::string>> FindContradictions(double time) const;
    RelationFact Revise(const std::string& fact_id, const std::string& new_object,
                        double event_time, double observed_time,
                        const std::string& new_fact_id);
    LineageTrace Trace(const std::string& fact_id) const;
    void Activate(const std::string& fact_id, bool active);
    StoreStats Inspect() const;
    StoreSnapshot snapshot() const;
    void restore(const StoreSnapshot& snapshot);
    const std::vector<RelationFact>& facts() const noexcept { return facts_; }

private:
    bool valid_at(const RelationFact& fact, double time) const;
    const RelationFact& require_fact(const std::string& id) const;
    RelationSchema schema_;
    std::vector<RelationFact> facts_;
    std::map<std::string, std::size_t> index_;
    std::map<std::string, bool> activation_;
};

} // namespace ana::relational
