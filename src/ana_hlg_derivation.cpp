#include "ana_hlg_derivation.hpp"

#include <algorithm>
#include <limits>
#include <cstdint>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace ana::hlg {
namespace {

void require_text(const std::string& value, const char* field) {
    if (value.empty()) throw std::invalid_argument(std::string(field) + " must not be empty");
}

template <typename T>
void sort_unique(T& values) {
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
}

std::uint64_t assertion_bytes(const AssertionRef& ref) {
    return static_cast<std::uint64_t>(ref.record_id.size() + ref.subject_id.size() +
        ref.semantic_key.size() + ref.value_signature.size() +
        ref.evidence.evidence_id.size() + ref.evidence.content_digest.size() +
        ref.evidence.access_class.size());
}

std::uint64_t revision_bytes(const RevisionRef& ref) {
    return static_cast<std::uint64_t>(ref.revision_id.size() + ref.target_id.size() +
        ref.replacement_id.size() + ref.evidence.evidence_id.size() +
        ref.evidence.content_digest.size() + ref.evidence.access_class.size());
}

bool contains(const std::vector<std::string>& values, const std::string& value) {
    return std::find(values.begin(), values.end(), value) != values.end();
}

std::string join_ids(const std::vector<std::string>& values, const char* prefix) {
    std::ostringstream out;
    for (const auto& value : values) out << prefix << value.size() << ':' << value << ';';
    return out.str();
}

} // namespace

const char* context_decision_name(ContextDecisionKind decision) noexcept {
    switch (decision) {
    case ContextDecisionKind::Accept: return "ACCEPT";
    case ContextDecisionKind::Abstain: return "ABSTAIN";
    case ContextDecisionKind::Novel: return "NOVEL";
    case ContextDecisionKind::Ambiguous: return "AMBIGUOUS";
    case ContextDecisionKind::Conflict: return "CONFLICT";
    case ContextDecisionKind::CapacityExceeded: return "CAPACITY_EXCEEDED";
    }
    return "ABSTAIN";
}

std::string ContextLedger::digest_text(const std::string& value) {
    // Deterministic reproducibility digest only; not a cryptographic integrity hash.
    std::uint64_t hash = 14695981039346656037ull;
    for (const unsigned char byte : value) {
        hash ^= byte;
        hash *= 1099511628211ull;
    }
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << hash;
    return out.str();
}

const AssertionRef* ContextLedger::find_assertion(const std::string& id) const {
    const auto& refs = graph_.assertion_refs();
    const auto found = std::lower_bound(refs.begin(), refs.end(), id,
        [](const AssertionRef& ref, const std::string& key) { return ref.record_id < key; });
    return found != refs.end() && found->record_id == id ? &*found : nullptr;
}

const RevisionRef* ContextLedger::find_revision(const std::string& id) const {
    const auto& refs = graph_.revision_refs();
    const auto found = std::lower_bound(refs.begin(), refs.end(), id,
        [](const RevisionRef& ref, const std::string& key) { return ref.revision_id < key; });
    return found != refs.end() && found->revision_id == id ? &*found : nullptr;
}

ContextRecord ContextLedger::assemble(const ContextRequest& request) {
    require_text(request.request_id, "context request id");
    require_text(request.query_id, "context query id");
    require_text(request.stream_id, "context stream id");
    require_text(request.schema_id, "context schema id");
    require_text(request.derivation_policy_id, "context derivation policy id");
    require_text(request.policy_version, "context policy version");
    require_text(request.producer_id, "context producer id");
    require_text(request.source_revision, "context source revision");
    require_text(request.hlg_source_pin, "context HLG source pin");

    ContextRecord result;
    result.world = graph_.identity();
    result.request_id = request.request_id;
    result.query_id = request.query_id;
    result.stream_id = request.stream_id;
    result.schema_id = request.schema_id;
    result.derivation_policy_id = request.derivation_policy_id;
    result.policy_version = request.policy_version;
    result.producer_id = request.producer_id;
    result.source_revision = request.source_revision;
    result.hlg_source_pin = request.hlg_source_pin;
    result.as_of_sequence = request.as_of_sequence;
    result.world_time = request.world_time;
    result.decision.policy_id = request.derivation_policy_id;
    result.decision.policy_version = request.policy_version;

    std::vector<std::string> candidate_ids = request.candidate_assertion_ids;
    if (candidate_ids.empty()) {
        for (const auto& ref : graph_.assertion_refs()) candidate_ids.push_back(ref.record_id);
    }
    const auto original_candidate_count = candidate_ids.size();
    sort_unique(candidate_ids);
    if (candidate_ids.size() != original_candidate_count)
        throw std::invalid_argument("context candidate assertion IDs must be unique");

    std::vector<std::string> revision_ids = request.candidate_revision_ids;
    const auto original_revision_count = revision_ids.size();
    sort_unique(revision_ids);
    if (revision_ids.size() != original_revision_count)
        throw std::invalid_argument("context candidate revision IDs must be unique");

    result.candidate_set_digest = digest_text(join_ids(candidate_ids, "A:") +
                                               join_ids(revision_ids, "R:"));
    for (const auto& id : candidate_ids) result.decision.candidate_refs.push_back("assertion:" + id);
    for (const auto& id : revision_ids) result.decision.candidate_refs.push_back("revision:" + id);

    if (request.limits.candidate_limit == 0 || request.limits.byte_limit == 0 ||
        request.limits.work_limit == 0) {
        result.decision.kind = ContextDecisionKind::CapacityExceeded;
        result.decision.reason = "one or more required resource limits are zero";
        result.decision.diagnostics.push_back("invalid_resource_limits");
        for (const auto& id : candidate_ids) result.excluded.push_back({id, "invalid_resource_limits"});
        for (const auto& id : revision_ids) result.excluded.push_back({id, "invalid_resource_limits"});
    } else if (request.allowed_access_classes.empty() || request.allowed_kinds.empty()) {
        result.decision.kind = ContextDecisionKind::Abstain;
        result.decision.reason = "no permitted access class or record kind was declared";
        result.decision.diagnostics.push_back("missing_allowlist");
        for (const auto& id : candidate_ids) result.excluded.push_back({id, "missing_allowlist"});
        for (const auto& id : revision_ids) result.excluded.push_back({id, "missing_allowlist"});
    } else {
        std::map<std::string, AssertionRef> visible_assertions;
        for (const auto& ref : graph_.select({request.as_of_sequence, request.world_time}))
            visible_assertions.emplace(ref.record_id, ref);
        std::map<std::string, RevisionRef> visible_revisions;
        for (const auto& ref : graph_.revisions_as_of(request.as_of_sequence))
            visible_revisions.emplace(ref.revision_id, ref);

        bool capacity_exceeded = false;
        bool any_permitted_candidate = false;
        bool lineage_access_denied = false;
        bool conflict = false;
        bool ambiguous = false;
        std::set<std::string> matched_predicates;
        std::map<std::string, std::set<std::string>> values_by_functional_key;
        std::map<std::string, std::set<std::string>> values_by_singular_key;
        const auto total_candidates = candidate_ids.size() + revision_ids.size();

        const auto mark_remaining_assertions = [&](std::size_t from) {
            for (std::size_t i = from; i < candidate_ids.size(); ++i)
                result.excluded.push_back({candidate_ids[i], "candidate_capacity_exceeded"});
        };

        for (std::size_t i = 0; i < candidate_ids.size(); ++i) {
            const auto& id = candidate_ids[i];
            if (result.candidates_examined >= request.limits.candidate_limit ||
                result.work_units >= request.limits.work_limit) {
                capacity_exceeded = true;
                result.excluded.push_back({id, "candidate_or_work_budget_exceeded"});
                mark_remaining_assertions(i + 1);
                break;
            }
            ++result.candidates_examined;
            ++result.work_units;
            const auto found = visible_assertions.find(id);
            if (found == visible_assertions.end()) {
                if (!find_assertion(id))
                    throw std::invalid_argument("unknown context assertion candidate: " + id);
                result.excluded.push_back({id, "not_visible_at_requested_as_of"});
                continue;
            }
            const auto& ref = found->second;
            if (!contains(request.allowed_access_classes, ref.evidence.access_class)) {
                result.excluded.push_back({id, "access_class_not_allowed"});
                continue;
            }
            if (std::find(request.allowed_kinds.begin(), request.allowed_kinds.end(), ref.kind) ==
                request.allowed_kinds.end()) {
                result.excluded.push_back({id, "record_kind_not_allowed"});
                continue;
            }
            any_permitted_candidate = true;
            if (!request.required_predicates.empty() &&
                (ref.kind != AssertionKind::Fact ||
                 !contains(request.required_predicates, ref.semantic_key))) {
                result.excluded.push_back({id, "predicate_not_requested"});
                continue;
            }
            const auto bytes = assertion_bytes(ref);
            if (bytes > request.limits.byte_limit -
                        std::min(result.bytes_accounted, request.limits.byte_limit)) {
                capacity_exceeded = true;
                result.excluded.push_back({id, "byte_budget_exceeded"});
                mark_remaining_assertions(i + 1);
                break;
            }
            result.bytes_accounted += bytes;
            result.assertions.push_back(ref);
            if (ref.kind == AssertionKind::Fact) {
                matched_predicates.insert(ref.semantic_key);
                const auto key = ref.subject_id + "|" + ref.semantic_key;
                if (contains(request.functional_predicates, ref.semantic_key))
                    values_by_functional_key[key].insert(ref.value_signature);
                if (contains(request.singular_predicates, ref.semantic_key))
                    values_by_singular_key[key].insert(ref.value_signature);
            }
        }

        for (std::size_t i = 0; i < revision_ids.size(); ++i) {
            const auto& id = revision_ids[i];
            if (result.candidates_examined >= request.limits.candidate_limit ||
                result.work_units >= request.limits.work_limit) {
                capacity_exceeded = true;
                result.excluded.push_back({id, "candidate_or_work_budget_exceeded"});
                for (std::size_t j = i + 1; j < revision_ids.size(); ++j)
                    result.excluded.push_back({revision_ids[j], "candidate_capacity_exceeded"});
                break;
            }
            ++result.candidates_examined;
            ++result.work_units;
            const auto found = visible_revisions.find(id);
            if (found == visible_revisions.end()) {
                if (!find_revision(id))
                    throw std::invalid_argument("unknown context revision candidate: " + id);
                result.excluded.push_back({id, "revision_not_visible_at_requested_as_of"});
                continue;
            }
            const auto& ref = found->second;
            if (!contains(request.allowed_access_classes, ref.evidence.access_class)) {
                result.excluded.push_back({id, "access_class_not_allowed"});
                continue;
            }
            if (std::find(request.allowed_kinds.begin(), request.allowed_kinds.end(), ref.target_kind) ==
                request.allowed_kinds.end()) {
                result.excluded.push_back({id, "revision_target_kind_not_allowed"});
                continue;
            }
            const auto bytes = revision_bytes(ref);
            if (bytes > request.limits.byte_limit -
                        std::min(result.bytes_accounted, request.limits.byte_limit)) {
                capacity_exceeded = true;
                result.excluded.push_back({id, "byte_budget_exceeded"});
                for (std::size_t j = i + 1; j < revision_ids.size(); ++j)
                    result.excluded.push_back({revision_ids[j], "candidate_capacity_exceeded"});
                break;
            }
            result.bytes_accounted += bytes;
            result.revisions.push_back(ref);
        }

        if (total_candidates > request.limits.candidate_limit)
            capacity_exceeded = true;

        for (const auto& group : values_by_functional_key)
            if (group.second.size() > 1) conflict = true;
        for (const auto& group : values_by_singular_key)
            if (group.second.size() > 1) ambiguous = true;

        if (capacity_exceeded) {
            result.decision.kind = ContextDecisionKind::CapacityExceeded;
            result.decision.reason = "caller-supplied candidate, byte or work budget prevented complete evaluation";
            result.decision.diagnostics.push_back("bounded_evaluation_incomplete");
        } else if (conflict) {
            result.decision.kind = ContextDecisionKind::Conflict;
            result.decision.reason = "distinct values remain for a predicate declared functional by the request policy";
            result.decision.diagnostics.push_back("functional_predicate_conflict");
        } else if (ambiguous) {
            result.decision.kind = ContextDecisionKind::Ambiguous;
            result.decision.reason = "multiple distinct candidates remain for a predicate declared singular by the request policy";
            result.decision.diagnostics.push_back("singular_predicate_ambiguity");
        } else if (!request.required_predicates.empty() && !any_permitted_candidate) {
            result.decision.kind = ContextDecisionKind::Abstain;
            result.decision.reason = "no permitted candidate remains after access, kind and temporal filtering";
            result.decision.diagnostics.push_back("no_permitted_candidate");
        } else if (!request.required_predicates.empty() &&
                   std::none_of(request.required_predicates.begin(), request.required_predicates.end(),
                       [&](const auto& predicate) { return matched_predicates.count(predicate) != 0; })) {
            if (!request.novelty_policy_id.empty()) {
                result.decision.kind = ContextDecisionKind::Novel;
                result.decision.reason = "no eligible candidate satisfies the declared required-predicate compatibility policy";
                result.decision.diagnostics.push_back("novelty_candidate_only");
            } else {
                result.decision.kind = ContextDecisionKind::Abstain;
                result.decision.reason = "no eligible candidate satisfies the required predicates";
                result.decision.diagnostics.push_back("required_evidence_missing");
            }
        } else if (result.assertions.empty()) {
            result.decision.kind = ContextDecisionKind::Abstain;
            result.decision.reason = "no permitted, temporally eligible evidence remains";
            result.decision.diagnostics.push_back("empty_context");
        } else {
            result.decision.kind = ContextDecisionKind::Accept;
            result.decision.reason = "all selected references satisfy the declared context policy and resource bounds";
        }

        // Preserve transitive source lineage without leaking evidence that the request
        // did not permit or records that were not observable at this encounter.
        std::map<std::string, AssertionRef> lineage_assertions;
        std::map<std::string, RevisionRef> lineage_revisions;
        for (const auto& ref : result.assertions) {
            lineage_assertions.emplace(ref.record_id, ref);
            for (const auto& node : graph_.reverse_lineage(ref.record_id)) {
                if (node.revision) {
                    const auto* revision = find_revision(node.id);
                    if (revision && revision->observation_sequence <= request.as_of_sequence) {
                        if (contains(request.allowed_access_classes, revision->evidence.access_class)) {
                            if (!lineage_revisions.count(node.id)) {
                                const auto bytes = revision_bytes(*revision);
                                if (result.bytes_accounted > request.limits.byte_limit ||
                                    bytes > request.limits.byte_limit - result.bytes_accounted ||
                                    result.work_units >= request.limits.work_limit) {
                                    capacity_exceeded = true;
                                    result.excluded.push_back({node.id, "transitive_lineage_capacity_exceeded"});
                                    result.decision.diagnostics.push_back("transitive_lineage_capacity_exceeded");
                                } else {
                                    result.bytes_accounted += bytes;
                                    ++result.work_units;
                                    lineage_revisions.emplace(node.id, *revision);
                                }
                            }
                        }
                        else {
                            lineage_access_denied = true;
                            result.excluded.push_back({node.id, "lineage_access_class_denied"});
                            result.decision.diagnostics.push_back("lineage_access_class_denied:" + node.id);
                        }
                    }
                } else {
                    const auto* ancestor = find_assertion(node.id);
                    if (ancestor && ancestor->observation_sequence > request.as_of_sequence) {
                        lineage_access_denied = true;
                        result.excluded.push_back({node.id, "lineage_not_visible_at_requested_as_of"});
                        result.decision.diagnostics.push_back("lineage_not_visible_at_requested_as_of:" + node.id);
                    } else if (ancestor && ancestor->observation_sequence <= request.as_of_sequence) {
                        if (contains(request.allowed_access_classes, ancestor->evidence.access_class)) {
                            if (!lineage_assertions.count(node.id)) {
                                const auto bytes = assertion_bytes(*ancestor);
                                if (result.bytes_accounted > request.limits.byte_limit ||
                                    bytes > request.limits.byte_limit - result.bytes_accounted ||
                                    result.work_units >= request.limits.work_limit) {
                                    capacity_exceeded = true;
                                    result.excluded.push_back({node.id, "transitive_lineage_capacity_exceeded"});
                                    result.decision.diagnostics.push_back("transitive_lineage_capacity_exceeded");
                                } else {
                                    result.bytes_accounted += bytes;
                                    ++result.work_units;
                                    lineage_assertions.emplace(node.id, *ancestor);
                                }
                            }
                        }
                        else {
                            lineage_access_denied = true;
                            result.excluded.push_back({node.id, "lineage_access_class_denied"});
                            result.decision.diagnostics.push_back("lineage_access_class_denied:" + node.id);
                        }
                    }
                }
            }
        }
        for (const auto& ref : result.revisions) lineage_revisions.emplace(ref.revision_id, ref);
        for (const auto& item : lineage_assertions) {
            result.lineage_assertion_ids.push_back(item.first);
            result.lineage_assertions.push_back(item.second);
            result.source_evidence.push_back(item.second.evidence);
        }
        for (const auto& item : lineage_revisions) {
            result.lineage_revision_ids.push_back(item.first);
            result.source_evidence.push_back(item.second.evidence);
        }
        std::sort(result.source_evidence.begin(), result.source_evidence.end(),
            [](const auto& a, const auto& b) { return a.evidence_id < b.evidence_id; });
        result.source_evidence.erase(std::unique(result.source_evidence.begin(), result.source_evidence.end(),
            [](const auto& a, const auto& b) { return a.evidence_id == b.evidence_id; }), result.source_evidence.end());
        result.revisions.clear();
        for (const auto& item : lineage_revisions) result.revisions.push_back(item.second);
        if (capacity_exceeded) {
            result.decision.kind = ContextDecisionKind::CapacityExceeded;
            result.decision.reason = "transitive lineage exceeded the caller-supplied byte or work budget";
        } else if (lineage_access_denied) {
            result.decision.kind = ContextDecisionKind::Abstain;
            result.decision.reason = "transitive lineage is incomplete under the requested as-of and access policy";
        }
    }

    std::sort(result.excluded.begin(), result.excluded.end(),
        [](const auto& a, const auto& b) {
            return a.record_id == b.record_id ? a.reason < b.reason : a.record_id < b.record_id;
        });
    std::ostringstream canonical;
    canonical << result.world.world_id << '|' << result.world.schema_version << '|'
              << result.world.fingerprint << '|' << result.request_id << '|' << result.query_id << '|'
              << result.stream_id << '|' << result.schema_id << '|' << result.derivation_policy_id << '|'
              << result.policy_version << '|' << result.producer_id << '|' << result.source_revision << '|'
              << result.hlg_source_pin << '|' << result.as_of_sequence << '|' << result.world_time << '|'
              << result.candidate_set_digest << '|' << context_decision_name(result.decision.kind) << '|'
              << result.decision.reason << '|' << result.candidates_examined << '|'
              << result.bytes_accounted << '|' << result.work_units << '|';
    for (const auto& ref : result.assertions) canonical << "A:" << ref.record_id << ':' << ref.content_digest << ';';
    for (const auto& ref : result.revisions) canonical << "R:" << ref.revision_id << ':' << ref.content_digest << ';';
    for (const auto& ref : result.lineage_assertions) canonical << "LAR:" << ref.record_id << ':' << ref.content_digest << ';';
    for (const auto& id : result.lineage_assertion_ids) canonical << "LA:" << id << ';';
    for (const auto& id : result.lineage_revision_ids) canonical << "LR:" << id << ';';
    for (const auto& item : result.source_evidence) canonical << "EV:" << item.evidence_id << ':' << item.content_digest << ':' << item.access_class << ';';
    for (const auto& item : result.excluded) canonical << "X:" << item.record_id << ':' << item.reason << ';';
    for (const auto& diagnostic : result.decision.diagnostics) canonical << "D:" << diagnostic << ';';
    for (const auto& item : result.excluded) canonical << "X:" << item.record_id << ':' << item.reason << ';';
    result.content_digest = digest_text(canonical.str());
    result.id = "ctx-" + result.content_digest;

    if (std::any_of(contexts_.begin(), contexts_.end(),
        [&](const auto& existing) { return existing.id == result.id; }))
        throw std::invalid_argument("duplicate immutable context record ID");
    contexts_.push_back(result);
    return result;
}

TrajectoryRecord ContextLedger::derive_trajectory(const TrajectoryRequest& request) {
    require_text(request.request_id, "trajectory request id");
    require_text(request.context_id, "trajectory context id");
    require_text(request.derivation_policy_id, "trajectory derivation policy id");
    require_text(request.policy_version, "trajectory policy version");
    require_text(request.producer_id, "trajectory producer id");
    require_text(request.source_revision, "trajectory source revision");
    require_text(request.hlg_source_pin, "trajectory HLG source pin");

    const auto context_it = std::find_if(contexts_.begin(), contexts_.end(),
        [&](const auto& context) { return context.id == request.context_id; });
    if (context_it == contexts_.end())
        throw std::invalid_argument("trajectory references an unknown context record");

    TrajectoryRecord result;
    result.world = context_it->world;
    result.request_id = request.request_id;
    result.context_id = context_it->id;
    result.stream_id = context_it->stream_id;
    result.schema_id = context_it->schema_id;
    result.derivation_policy_id = request.derivation_policy_id;
    result.policy_version = request.policy_version;
    result.producer_id = request.producer_id;
    result.source_revision = request.source_revision;
    result.hlg_source_pin = request.hlg_source_pin;
    result.as_of_sequence = context_it->as_of_sequence;
    result.world_time = context_it->world_time;
    result.decision.policy_id = request.derivation_policy_id;
    result.decision.policy_version = request.policy_version;

    if (context_it->decision.kind != ContextDecisionKind::Accept) {
        result.decision.kind = ContextDecisionKind::Abstain;
        result.decision.reason = "trajectory derivation requires an accepted immutable context";
        result.decision.diagnostics.push_back("context_not_accepted");
        for (const auto& path : request.paths)
            result.excluded.push_back({path.path_id, "context_not_accepted"});
    } else if (request.limits.candidate_limit == 0 || request.limits.byte_limit == 0 ||
               request.limits.work_limit == 0) {
        result.decision.kind = ContextDecisionKind::CapacityExceeded;
        result.decision.reason = "one or more required trajectory resource limits are zero";
        result.decision.diagnostics.push_back("invalid_resource_limits");
        for (const auto& path : request.paths)
            result.excluded.push_back({path.path_id, "invalid_resource_limits"});
    } else {
        std::set<std::string> path_ids;
        std::set<std::string> source_ids;
        std::set<std::string> source_revision_ids;
        std::map<std::string, SourceEvidenceRef> source_evidence;
        std::set<std::string> context_lineage(context_it->lineage_assertion_ids.begin(),
                                               context_it->lineage_assertion_ids.end());
        bool capacity_exceeded = false;
        for (std::size_t i = 0; i < request.paths.size(); ++i) {
            const auto& input = request.paths[i];
            require_text(input.path_id, "trajectory path id");
            if (!path_ids.insert(input.path_id).second)
                throw std::invalid_argument("trajectory path IDs must be unique");
            if (result.candidates_examined >= request.limits.candidate_limit ||
                result.work_units >= request.limits.work_limit) {
                capacity_exceeded = true;
                result.excluded.push_back({input.path_id, "trajectory_path_or_work_budget_exceeded"});
                for (std::size_t j = i + 1; j < request.paths.size(); ++j)
                    result.excluded.push_back({request.paths[j].path_id, "trajectory_candidate_capacity_exceeded"});
                result.decision.diagnostics.push_back("path_or_work_budget_exceeded");
                break;
            }
            ++result.candidates_examined;
            ++result.work_units;
            result.decision.candidate_refs.push_back("path:" + input.path_id);
            if (input.assertion_ids.empty() ||
                input.edge_labels.size() != input.assertion_ids.size() - 1)
                throw std::invalid_argument("trajectory path requires nodes and exactly one label per edge");

            TrajectoryPath path;
            path.path_id = input.path_id;
            path.edge_labels = input.edge_labels;
            for (const auto& label : path.edge_labels) require_text(label, "trajectory edge label");
            for (std::size_t n = 0; n < input.assertion_ids.size(); ++n) {
                const auto& id = input.assertion_ids[n];
                if (!context_lineage.count(id))
                    throw std::invalid_argument("trajectory path assertion is outside its context lineage: " + id);
                const auto* ref = find_assertion(id);
                if (!ref || ref->observation_sequence > context_it->as_of_sequence)
                    throw std::invalid_argument("trajectory path contains an unavailable assertion: " + id);
                const auto bytes = assertion_bytes(*ref) + (n < input.edge_labels.size()
                    ? static_cast<std::uint64_t>(input.edge_labels[n].size()) : 0u);
                if (result.bytes_accounted > request.limits.byte_limit ||
                    bytes > request.limits.byte_limit - result.bytes_accounted ||
                    result.work_units >= request.limits.work_limit) {
                    capacity_exceeded = true;
                    result.excluded.push_back({id, "trajectory_byte_or_work_budget_exceeded"});
                    result.decision.diagnostics.push_back("byte_or_work_budget_exceeded");
                    break;
                }
                result.bytes_accounted += bytes;
                ++result.work_units;
                source_ids.insert(id);
                path.assertions.push_back(*ref);
                source_evidence.emplace(ref->evidence.evidence_id, ref->evidence);
            }
            if (capacity_exceeded) break;
            for (const auto& ref : path.assertions) {
                for (const auto& node : graph_.reverse_lineage(ref.record_id)) {
                    if (node.revision) {
                        const auto* revision = find_revision(node.id);
                        if (revision && revision->observation_sequence <= context_it->as_of_sequence &&
                            contains(context_it->lineage_revision_ids, node.id)) {
                            if (!source_revision_ids.count(node.id)) {
                                const auto bytes = revision_bytes(*revision);
                                if (result.bytes_accounted > request.limits.byte_limit ||
                                    bytes > request.limits.byte_limit - result.bytes_accounted ||
                                    result.work_units >= request.limits.work_limit) {
                                    capacity_exceeded = true;
                                    result.excluded.push_back({node.id, "trajectory_lineage_capacity_exceeded"});
                                    result.decision.diagnostics.push_back("trajectory_lineage_capacity_exceeded:" + node.id);
                                    break;
                                }
                                result.bytes_accounted += bytes;
                                ++result.work_units;
                                source_revision_ids.insert(node.id);
                            }
                            source_evidence.emplace(revision->evidence.evidence_id, revision->evidence);
                            path.source_evidence.push_back(revision->evidence);
                        }
                    } else if (context_lineage.count(node.id) && !source_ids.count(node.id)) {
                        const auto* ancestor = find_assertion(node.id);
                        if (ancestor) {
                            const auto bytes = assertion_bytes(*ancestor);
                            if (result.bytes_accounted > request.limits.byte_limit ||
                                bytes > request.limits.byte_limit - result.bytes_accounted ||
                                result.work_units >= request.limits.work_limit) {
                                capacity_exceeded = true;
                                result.excluded.push_back({node.id, "trajectory_lineage_capacity_exceeded"});
                                result.decision.diagnostics.push_back("trajectory_lineage_capacity_exceeded:" + node.id);
                                break;
                            }
                            result.bytes_accounted += bytes;
                            ++result.work_units;
                            source_ids.insert(node.id);
                            source_evidence.emplace(ancestor->evidence.evidence_id, ancestor->evidence);
                            path.source_evidence.push_back(ancestor->evidence);
                        }
                    }
                }
                if (capacity_exceeded) break;
            }
            if (capacity_exceeded) break;
            result.paths.push_back(std::move(path));
        }

        if (capacity_exceeded) {
            result.decision.kind = ContextDecisionKind::CapacityExceeded;
            result.decision.reason = "caller-supplied trajectory candidate, byte or work budget prevented complete path assembly";
        } else if (result.paths.empty()) {
            result.decision.kind = ContextDecisionKind::Abstain;
            result.decision.reason = "no trajectory witness paths were supplied";
        } else {
            result.decision.kind = ContextDecisionKind::Accept;
            result.decision.reason = "all supplied witness paths were preserved with exact assertion references";
        }
        result.lineage_assertion_ids.assign(source_ids.begin(), source_ids.end());
        for (const auto& id : result.lineage_assertion_ids) {
            const auto* ref = find_assertion(id);
            if (ref) result.lineage_assertions.push_back(*ref);
        }
        result.lineage_revision_ids.assign(source_revision_ids.begin(), source_revision_ids.end());
        for (const auto& id : result.lineage_revision_ids) {
            const auto* ref = find_revision(id);
            if (ref) result.lineage_revisions.push_back(*ref);
        }
        for (const auto& item : source_evidence) result.source_evidence.push_back(item.second);
        for (auto& path : result.paths) {
            for (const auto& ref : path.assertions)
                path.source_evidence.push_back(ref.evidence);
            std::sort(path.source_evidence.begin(), path.source_evidence.end(),
                [](const auto& a, const auto& b) { return a.evidence_id < b.evidence_id; });
            path.source_evidence.erase(std::unique(path.source_evidence.begin(), path.source_evidence.end(),
                [](const auto& a, const auto& b) { return a.evidence_id == b.evidence_id; }),
                path.source_evidence.end());
        }
    }

    std::sort(result.excluded.begin(), result.excluded.end(),
        [](const auto& a, const auto& b) {
            return a.record_id == b.record_id ? a.reason < b.reason : a.record_id < b.record_id;
        });
    std::ostringstream canonical;
    canonical << result.world.world_id << '|' << result.world.schema_version << '|'
              << result.world.fingerprint << '|' << result.context_id << '|' << result.request_id << '|'
              << result.schema_id << '|' << result.derivation_policy_id << '|' << result.policy_version << '|'
              << result.producer_id << '|' << result.source_revision << '|' << result.hlg_source_pin << '|'
              << result.as_of_sequence << '|' << result.world_time << '|' << result.stream_id << '|'
              << context_decision_name(result.decision.kind) << '|' << result.decision.reason << '|'
              << result.candidates_examined << '|' << result.bytes_accounted << '|' << result.work_units << '|';
    for (const auto& path : result.paths) {
        canonical << "P:" << path.path_id << '|';
        for (const auto& ref : path.assertions) canonical << ref.record_id << ',';
        for (const auto& edge : path.edge_labels) canonical << "E:" << edge << ',';
    }
    for (const auto& ref : result.lineage_assertions) canonical << "LA:" << ref.record_id << ':' << ref.content_digest << ';';
    for (const auto& ref : result.lineage_revisions) canonical << "LR:" << ref.revision_id << ':' << ref.content_digest << ';';
    for (const auto& item : result.source_evidence) canonical << "EV:" << item.evidence_id << ':' << item.content_digest << ':' << item.access_class << ';';
    for (const auto& diagnostic : result.decision.diagnostics) canonical << "D:" << diagnostic << ';';
    result.content_digest = digest_text(canonical.str());
    result.id = "traj-" + result.content_digest;
    if (std::any_of(trajectories_.begin(), trajectories_.end(),
        [&](const auto& existing) { return existing.id == result.id; }))
        throw std::invalid_argument("duplicate immutable trajectory record ID");
    trajectories_.push_back(result);
    return result;
}

std::vector<DerivedInvalidation> ContextLedger::invalidate_dependents(
    const std::string& affected_assertion_id,
    const std::string& revision_id,
    std::uint64_t observation_sequence,
    const std::string& reason) {
    require_text(affected_assertion_id, "invalidation affected assertion id");
    require_text(revision_id, "invalidation revision id");
    require_text(reason, "invalidation reason");
    const auto* assertion = find_assertion(affected_assertion_id);
    const auto* revision = find_revision(revision_id);
    if (!assertion || !revision || revision->target_id != affected_assertion_id)
        throw std::invalid_argument("invalidation must reference an existing target assertion and its revision");
    if (revision->observation_sequence > observation_sequence)
        throw std::invalid_argument("invalidation sequence precedes the source revision observation");

    std::vector<DerivedInvalidation> created;
    const auto append = [&](DerivedRecordKind kind, const std::string& id) {
        std::ostringstream canonical;
        canonical << static_cast<int>(kind) << '|' << id << '|' << affected_assertion_id << '|'
                  << revision_id << '|' << observation_sequence << '|' << reason;
        DerivedInvalidation event;
        event.id = "inv-" + digest_text(canonical.str());
        event.target_kind = kind;
        event.derived_record_id = id;
        event.affected_assertion_id = affected_assertion_id;
        event.revision_id = revision_id;
        event.observation_sequence = observation_sequence;
        event.reason = reason;
        event.content_digest = digest_text(canonical.str());
        if (std::none_of(invalidations_.begin(), invalidations_.end(),
            [&](const auto& existing) { return existing.id == event.id; })) {
            invalidations_.push_back(event);
            created.push_back(event);
        }
    };

    for (const auto& context : contexts_)
        if (contains(context.lineage_assertion_ids, affected_assertion_id))
            append(DerivedRecordKind::Context, context.id);
    for (const auto& trajectory : trajectories_)
        if (contains(trajectory.lineage_assertion_ids, affected_assertion_id))
            append(DerivedRecordKind::Trajectory, trajectory.id);
    return created;
}

bool ContextLedger::is_invalidated(const std::string& derived_record_id,
                                   std::uint64_t as_of_sequence) const {
    return std::any_of(invalidations_.begin(), invalidations_.end(),
        [&](const auto& event) {
            return event.derived_record_id == derived_record_id &&
                   event.observation_sequence <= as_of_sequence;
        });
}

namespace {
class HlgBinaryWriter {
public:
 void u8(std::uint8_t v){bytes_.push_back(static_cast<char>(v));}
 void u32(std::uint32_t v){for(unsigned i=0;i<4;++i)u8(static_cast<std::uint8_t>((v>>(i*8))&0xff));}
 void u64(std::uint64_t v){for(unsigned i=0;i<8;++i)u8(static_cast<std::uint8_t>((v>>(i*8))&0xff));}
 void i64(std::int64_t v){u64(static_cast<std::uint64_t>(v));}
 void str(const std::string& v){u64(static_cast<std::uint64_t>(v.size()));bytes_.append(v);}
 template<class T,class F> void vec(const std::vector<T>& values,F write){u64(values.size());for(const auto& value:values)write(value);}
 std::string take()&&{return std::move(bytes_);}
private:std::string bytes_;
};
class HlgBinaryReader {
public:
 explicit HlgBinaryReader(const std::string& bytes):bytes_(bytes){}
 std::uint8_t u8(){need(1);return static_cast<std::uint8_t>(bytes_[pos_++]);}
 std::uint32_t u32(){std::uint32_t v=0;for(unsigned i=0;i<4;++i)v|=static_cast<std::uint32_t>(u8())<<(i*8);return v;}
 std::uint64_t u64(){std::uint64_t v=0;for(unsigned i=0;i<8;++i)v|=static_cast<std::uint64_t>(u8())<<(i*8);return v;}
 std::int64_t i64(){return static_cast<std::int64_t>(u64());}
 std::string str(){const auto n=u64();if(n>64u*1024u*1024u||n>bytes_.size()-pos_)throw std::invalid_argument("HLG checkpoint string length invalid");auto v=bytes_.substr(pos_,static_cast<std::size_t>(n));pos_+=static_cast<std::size_t>(n);return v;}
 std::size_t count(){const auto n=u64();if(n>1000000u||n>std::numeric_limits<std::size_t>::max())throw std::invalid_argument("HLG checkpoint collection count invalid");return static_cast<std::size_t>(n);}
 void magic(const std::string& expected){if(str()!=expected)throw std::invalid_argument("HLG checkpoint payload magic/version mismatch");}
 void finish()const{if(pos_!=bytes_.size())throw std::invalid_argument("HLG checkpoint payload has trailing bytes");}
private:
 void need(std::size_t n){if(n>bytes_.size()-pos_)throw std::invalid_argument("truncated HLG checkpoint payload");}
 const std::string& bytes_;std::size_t pos_=0;
};
void write_world(HlgBinaryWriter& w,const WorldIdentity& v){w.str(v.world_id);w.u32(v.schema_version);w.str(v.fingerprint);}
WorldIdentity read_world(HlgBinaryReader& r){WorldIdentity v;v.world_id=r.str();v.schema_version=r.u32();v.fingerprint=r.str();return v;}
void write_evidence(HlgBinaryWriter& w,const SourceEvidenceRef& v){write_world(w,v.world);w.str(v.evidence_id);w.str(v.content_digest);w.str(v.availability_policy_id);w.str(v.access_class);}
SourceEvidenceRef read_evidence(HlgBinaryReader& r){SourceEvidenceRef v;v.world=read_world(r);v.evidence_id=r.str();v.content_digest=r.str();v.availability_policy_id=r.str();v.access_class=r.str();return v;}
void write_assertion(HlgBinaryWriter& w,const AssertionRef& v){write_world(w,v.world);w.u32(static_cast<std::uint32_t>(v.kind));w.str(v.record_id);w.str(v.subject_id);w.str(v.semantic_key);w.str(v.value_signature);write_evidence(w,v.evidence);w.str(v.content_digest);w.i64(v.event_time);w.i64(v.observed_time);w.u64(v.observation_sequence);}
AssertionRef read_assertion(HlgBinaryReader& r){AssertionRef v;v.world=read_world(r);auto k=r.u32();if(k>1)throw std::invalid_argument("invalid HLG assertion kind");v.kind=static_cast<AssertionKind>(k);v.record_id=r.str();v.subject_id=r.str();v.semantic_key=r.str();v.value_signature=r.str();v.evidence=read_evidence(r);v.content_digest=r.str();v.event_time=r.i64();v.observed_time=r.i64();v.observation_sequence=r.u64();return v;}
void write_revision(HlgBinaryWriter& w,const RevisionRef& v){write_world(w,v.world);w.str(v.revision_id);w.u32(static_cast<std::uint32_t>(v.target_kind));w.str(v.target_id);w.u32(static_cast<std::uint32_t>(v.operation));write_evidence(w,v.evidence);w.i64(v.observed_time);w.i64(v.effective_time);w.str(v.replacement_id);w.str(v.content_digest);w.u64(v.observation_sequence);}
RevisionRef read_revision(HlgBinaryReader& r){RevisionRef v;v.world=read_world(r);v.revision_id=r.str();auto k=r.u32();if(k>1)throw std::invalid_argument("invalid HLG revision target kind");v.target_kind=static_cast<AssertionKind>(k);v.target_id=r.str();auto op=r.u32();if(op>3)throw std::invalid_argument("invalid HLG revision operation");v.operation=static_cast<ana::world::RevisionOperation>(op);v.evidence=read_evidence(r);v.observed_time=r.i64();v.effective_time=r.i64();v.replacement_id=r.str();v.content_digest=r.str();v.observation_sequence=r.u64();return v;}
void write_strings(HlgBinaryWriter& w,const std::vector<std::string>& v){w.vec<std::string>(v,[&](const auto& x){w.str(x);});}
std::vector<std::string> read_strings(HlgBinaryReader& r){std::vector<std::string> v;const auto n=r.count();v.reserve(n);for(std::size_t i=0;i<n;++i)v.push_back(r.str());return v;}
void write_assertions(HlgBinaryWriter& w,const std::vector<AssertionRef>& v){w.vec<AssertionRef>(v,[&](const auto& x){write_assertion(w,x);});}
std::vector<AssertionRef> read_assertions(HlgBinaryReader& r){std::vector<AssertionRef> v;const auto n=r.count();v.reserve(n);for(std::size_t i=0;i<n;++i)v.push_back(read_assertion(r));return v;}
void write_revisions(HlgBinaryWriter& w,const std::vector<RevisionRef>& v){w.vec<RevisionRef>(v,[&](const auto& x){write_revision(w,x);});}
std::vector<RevisionRef> read_revisions(HlgBinaryReader& r){std::vector<RevisionRef> v;const auto n=r.count();v.reserve(n);for(std::size_t i=0;i<n;++i)v.push_back(read_revision(r));return v;}
void write_evidences(HlgBinaryWriter& w,const std::vector<SourceEvidenceRef>& v){w.vec<SourceEvidenceRef>(v,[&](const auto& x){write_evidence(w,x);});}
std::vector<SourceEvidenceRef> read_evidences(HlgBinaryReader& r){std::vector<SourceEvidenceRef> v;const auto n=r.count();v.reserve(n);for(std::size_t i=0;i<n;++i)v.push_back(read_evidence(r));return v;}
void write_decision(HlgBinaryWriter& w,const ContextDecision& v){w.u32(static_cast<std::uint32_t>(v.kind));w.str(v.reason);w.str(v.policy_id);w.str(v.policy_version);write_strings(w,v.candidate_refs);write_strings(w,v.diagnostics);}
ContextDecision read_decision(HlgBinaryReader& r){ContextDecision v;auto k=r.u32();if(k>5)throw std::invalid_argument("invalid HLG context decision");v.kind=static_cast<ContextDecisionKind>(k);v.reason=r.str();v.policy_id=r.str();v.policy_version=r.str();v.candidate_refs=read_strings(r);v.diagnostics=read_strings(r);return v;}
void write_excluded(HlgBinaryWriter& w,const std::vector<ExcludedContextMember>& v){w.vec<ExcludedContextMember>(v,[&](const auto& x){w.str(x.record_id);w.str(x.reason);});}
std::vector<ExcludedContextMember> read_excluded(HlgBinaryReader& r){std::vector<ExcludedContextMember> v;const auto n=r.count();v.reserve(n);for(std::size_t i=0;i<n;++i)v.push_back({r.str(),r.str()});return v;}
void write_context(HlgBinaryWriter& w,const ContextRecord& v){
 w.u32(v.schema_version);w.str(v.id);write_world(w,v.world);w.str(v.request_id);w.str(v.query_id);w.str(v.stream_id);w.str(v.schema_id);
 w.str(v.derivation_policy_id);w.str(v.policy_version);w.str(v.producer_id);w.str(v.source_revision);w.str(v.hlg_source_pin);
 w.u64(v.as_of_sequence);w.i64(v.world_time);w.str(v.candidate_set_digest);write_assertions(w,v.assertions);
 write_assertions(w,v.lineage_assertions);write_revisions(w,v.revisions);write_evidences(w,v.source_evidence);
 write_strings(w,v.lineage_assertion_ids);write_strings(w,v.lineage_revision_ids);write_excluded(w,v.excluded);write_decision(w,v.decision);
 w.u64(v.candidates_examined);w.u64(v.bytes_accounted);w.u64(v.work_units);w.str(v.content_digest);
}
ContextRecord read_context(HlgBinaryReader& r){
 ContextRecord v;v.schema_version=r.u32();v.id=r.str();v.world=read_world(r);v.request_id=r.str();v.query_id=r.str();v.stream_id=r.str();v.schema_id=r.str();
 v.derivation_policy_id=r.str();v.policy_version=r.str();v.producer_id=r.str();v.source_revision=r.str();v.hlg_source_pin=r.str();
 v.as_of_sequence=r.u64();v.world_time=r.i64();v.candidate_set_digest=r.str();v.assertions=read_assertions(r);
 v.lineage_assertions=read_assertions(r);v.revisions=read_revisions(r);v.source_evidence=read_evidences(r);
 v.lineage_assertion_ids=read_strings(r);v.lineage_revision_ids=read_strings(r);v.excluded=read_excluded(r);v.decision=read_decision(r);
 v.candidates_examined=r.u64();v.bytes_accounted=r.u64();v.work_units=r.u64();v.content_digest=r.str();
 if(v.schema_version!=1||v.id.empty()||v.world.world_id.empty()||v.content_digest.empty())throw std::invalid_argument("HLG context checkpoint record identity invalid");
 return v;
}
void write_invalidation(HlgBinaryWriter& w,const DerivedInvalidation& v){w.str(v.id);w.u32(static_cast<std::uint32_t>(v.target_kind));w.str(v.derived_record_id);w.str(v.affected_assertion_id);w.str(v.revision_id);w.u64(v.observation_sequence);w.str(v.reason);w.str(v.content_digest);}
DerivedInvalidation read_invalidation(HlgBinaryReader& r){DerivedInvalidation v;v.id=r.str();auto k=r.u32();if(k>1)throw std::invalid_argument("invalid HLG invalidation target kind");v.target_kind=static_cast<DerivedRecordKind>(k);v.derived_record_id=r.str();v.affected_assertion_id=r.str();v.revision_id=r.str();v.observation_sequence=r.u64();v.reason=r.str();v.content_digest=r.str();if(v.id.empty()||v.derived_record_id.empty()||!v.observation_sequence||v.content_digest.empty())throw std::invalid_argument("HLG invalidation checkpoint identity invalid");return v;}
void write_trajectory(HlgBinaryWriter& w,const TrajectoryRecord& v){
 w.u32(v.schema_version);w.str(v.id);write_world(w,v.world);w.str(v.request_id);w.str(v.context_id);w.str(v.stream_id);w.str(v.schema_id);
 w.str(v.derivation_policy_id);w.str(v.policy_version);w.str(v.producer_id);w.str(v.source_revision);w.str(v.hlg_source_pin);
 w.u64(v.as_of_sequence);w.i64(v.world_time);
 w.vec<TrajectoryPath>(v.paths,[&](const auto& p){w.str(p.path_id);write_assertions(w,p.assertions);write_strings(w,p.edge_labels);write_evidences(w,p.source_evidence);});
 write_excluded(w,v.excluded);write_evidences(w,v.source_evidence);write_assertions(w,v.lineage_assertions);write_revisions(w,v.lineage_revisions);
 write_strings(w,v.lineage_assertion_ids);write_strings(w,v.lineage_revision_ids);write_decision(w,v.decision);
 w.u64(v.candidates_examined);w.u64(v.bytes_accounted);w.u64(v.work_units);w.str(v.content_digest);
}
TrajectoryRecord read_trajectory(HlgBinaryReader& r){
 TrajectoryRecord v;v.schema_version=r.u32();v.id=r.str();v.world=read_world(r);v.request_id=r.str();v.context_id=r.str();v.stream_id=r.str();v.schema_id=r.str();
 v.derivation_policy_id=r.str();v.policy_version=r.str();v.producer_id=r.str();v.source_revision=r.str();v.hlg_source_pin=r.str();
 v.as_of_sequence=r.u64();v.world_time=r.i64();const auto n=r.count();v.paths.reserve(n);
 for(std::size_t i=0;i<n;++i){TrajectoryPath p;p.path_id=r.str();p.assertions=read_assertions(r);p.edge_labels=read_strings(r);p.source_evidence=read_evidences(r);v.paths.push_back(std::move(p));}
 v.excluded=read_excluded(r);v.source_evidence=read_evidences(r);v.lineage_assertions=read_assertions(r);v.lineage_revisions=read_revisions(r);
 v.lineage_assertion_ids=read_strings(r);v.lineage_revision_ids=read_strings(r);v.decision=read_decision(r);
 v.candidates_examined=r.u64();v.bytes_accounted=r.u64();v.work_units=r.u64();v.content_digest=r.str();
 if(v.schema_version!=1||v.id.empty()||v.world.world_id.empty()||v.content_digest.empty())throw std::invalid_argument("HLG trajectory checkpoint record identity invalid");
 return v;
}
bool same_world(const WorldIdentity& a,const WorldIdentity& b){return a.world_id==b.world_id&&a.schema_version==b.schema_version&&a.fingerprint==b.fingerprint;}
}
std::string serialize_context_checkpoint(const std::vector<ContextRecord>& contexts,
                                         const std::vector<DerivedInvalidation>& invalidations) {
 HlgBinaryWriter w;w.str("ANA-HLG-CONTEXT-CHECKPOINT-1");
 w.vec<ContextRecord>(contexts,[&](const auto& v){write_context(w,v);});
 w.vec<DerivedInvalidation>(invalidations,[&](const auto& v){write_invalidation(w,v);});
 return std::move(w).take();
}
std::pair<std::vector<ContextRecord>,std::vector<DerivedInvalidation>> parse_context_checkpoint(const std::string& payload) {
 HlgBinaryReader r(payload);r.magic("ANA-HLG-CONTEXT-CHECKPOINT-1");
 std::vector<ContextRecord> contexts;const auto n=r.count();contexts.reserve(n);for(std::size_t i=0;i<n;++i)contexts.push_back(read_context(r));
 std::vector<DerivedInvalidation> invalidations;const auto m=r.count();invalidations.reserve(m);for(std::size_t i=0;i<m;++i)invalidations.push_back(read_invalidation(r));
 r.finish();return {std::move(contexts),std::move(invalidations)};
}
std::string serialize_trajectory_checkpoint(const std::vector<TrajectoryRecord>& trajectories) {
 HlgBinaryWriter w;w.str("ANA-HLG-TRAJECTORY-CHECKPOINT-1");
 w.vec<TrajectoryRecord>(trajectories,[&](const auto& v){write_trajectory(w,v);});
 return std::move(w).take();
}
std::vector<TrajectoryRecord> parse_trajectory_checkpoint(const std::string& payload) {
 HlgBinaryReader r(payload);r.magic("ANA-HLG-TRAJECTORY-CHECKPOINT-1");
 std::vector<TrajectoryRecord> result;const auto n=r.count();result.reserve(n);for(std::size_t i=0;i<n;++i)result.push_back(read_trajectory(r));
 r.finish();return result;
}
void ContextLedger::restore_checkpoint(std::vector<ContextRecord> contexts,
                                       std::vector<TrajectoryRecord> trajectories,
                                       std::vector<DerivedInvalidation> invalidations) {
 if(!contexts_.empty()||!trajectories_.empty()||!invalidations_.empty())
  throw std::logic_error("HLG checkpoint restore requires a fresh ContextLedger");
 std::set<std::string> context_ids,trajectory_ids;
 for(const auto& c:contexts) {
  if(c.schema_version!=1||c.id.empty()||!same_world(c.world,graph_.identity())||c.content_digest.empty()||
     !context_ids.insert(c.id).second)throw std::invalid_argument("HLG checkpoint context is invalid or belongs to another world");
 }
 for(const auto& t:trajectories) {
  if(t.schema_version!=1||t.id.empty()||!same_world(t.world,graph_.identity())||t.content_digest.empty()||
     !trajectory_ids.insert(t.id).second||!context_ids.count(t.context_id))
   throw std::invalid_argument("HLG checkpoint trajectory is invalid or has unresolved context lineage");
 }
 std::set<std::string> invalidation_ids;
 for(const auto& i:invalidations) {
  const bool target=i.target_kind==DerivedRecordKind::Context?context_ids.count(i.derived_record_id)!=0:
   trajectory_ids.count(i.derived_record_id)!=0;
  if(i.id.empty()||!target||!i.observation_sequence||i.content_digest.empty()||
     !invalidation_ids.insert(i.id).second)throw std::invalid_argument("HLG checkpoint invalidation is invalid or unresolved");
 }
 contexts_=std::move(contexts);trajectories_=std::move(trajectories);invalidations_=std::move(invalidations);
}

namespace {
void write_optional_string(HlgBinaryWriter& w,const std::optional<std::string>& value){w.u8(value?1:0);if(value)w.str(*value);}
std::optional<std::string> read_optional_string(HlgBinaryReader& r){const auto present=r.u8();if(present>1)throw std::invalid_argument("invalid HLG optional-string flag");if(!present)return std::nullopt;return r.str();}
void write_object(HlgBinaryWriter& w,const ana::world::ObjectValue& value){
 if(const auto* entity=std::get_if<ana::world::EntityReference>(&value)){w.u8(0);w.str(entity->entity_id);}
 else {const auto& literal=std::get<ana::world::TypedLiteral>(value);w.u8(1);w.str(literal.datatype);w.str(literal.lexical_value);}
}
ana::world::ObjectValue read_object(HlgBinaryReader& r){
 const auto tag=r.u8();if(tag==0)return ana::world::EntityReference{r.str()};
 if(tag==1)return ana::world::TypedLiteral{r.str(),r.str()};
 throw std::invalid_argument("invalid HLG world object tag");
}
void write_world_payload(HlgBinaryWriter& w,const ana::world::SyntheticWorld& world){
 w.str(world.id());w.u64(world.root_seed());w.str(world.generator_version());w.u32(world.schema_version());w.str(world.fingerprint());
 w.vec<ana::world::EntityRecord>(world.entities(),[&](const auto& x){w.str(x.id);w.str(x.type);write_optional_string(w,x.display_label);});
 w.vec<ana::world::EvidenceRecord>(world.evidence(),[&](const auto& x){w.str(x.id);w.str(x.source_id);w.str(x.provenance);w.str(x.observed_content);w.str(x.availability_policy_id);});
 w.vec<ana::world::FactRecord>(world.facts(),[&](const auto& x){
  w.str(x.id);w.str(x.subject_id);w.str(x.predicate);write_object(w,x.object);w.str(x.evidence_id);
  w.i64(x.event_time);w.i64(x.observed_time);w.u8(x.validity?1:0);
  if(x.validity){w.i64(x.validity->valid_from);w.u8(x.validity->valid_until?1:0);if(x.validity->valid_until)w.i64(*x.validity->valid_until);}
  write_optional_string(w,x.supersedes);
 });
 w.vec<ana::world::EventRecord>(world.events(),[&](const auto& x){
  w.str(x.id);w.str(x.event_type);w.vec<ana::world::EventAttribute>(x.attributes,[&](const auto& a){w.str(a.name);write_object(w,a.value);});
  w.i64(x.event_time);w.i64(x.observed_time);w.str(x.evidence_id);write_optional_string(w,x.supersedes);
 });
 w.vec<ana::world::RevisionRecord>(world.revisions(),[&](const auto& x){
  w.str(x.id);w.u32(static_cast<std::uint32_t>(x.target_kind));w.str(x.target_id);
  w.u32(static_cast<std::uint32_t>(x.operation));w.i64(x.observed_time);w.i64(x.effective_time);
  w.str(x.evidence_id);write_optional_string(w,x.replacement_id);
 });
}
ana::world::SyntheticWorld read_world_payload(HlgBinaryReader& r) {
 const auto id=r.str();const auto seed=r.u64();const auto generator=r.str();const auto schema=r.u32();const auto expected_fingerprint=r.str();
 ana::world::SyntheticWorld world(id,seed,generator,schema);
 const auto entities=r.count();for(std::size_t i=0;i<entities;++i)world.add_entity({r.str(),r.str(),read_optional_string(r)});
 const auto evidence=r.count();for(std::size_t i=0;i<evidence;++i)world.add_evidence({r.str(),r.str(),r.str(),r.str(),r.str()});
 const auto facts=r.count();for(std::size_t i=0;i<facts;++i){
  ana::world::FactRecord x;x.id=r.str();x.subject_id=r.str();x.predicate=r.str();x.object=read_object(r);x.evidence_id=r.str();
  x.event_time=r.i64();x.observed_time=r.i64();const auto has_validity=r.u8();if(has_validity>1)throw std::invalid_argument("invalid HLG validity flag");
  if(has_validity){ana::world::ValidityInterval v;v.valid_from=r.i64();const auto has_end=r.u8();if(has_end>1)throw std::invalid_argument("invalid HLG validity-end flag");if(has_end)v.valid_until=r.i64();x.validity=v;}
  x.supersedes=read_optional_string(r);world.add_fact(x);
 }
 const auto events=r.count();for(std::size_t i=0;i<events;++i){
  ana::world::EventRecord x;x.id=r.str();x.event_type=r.str();const auto attrs=r.count();x.attributes.reserve(attrs);
  for(std::size_t j=0;j<attrs;++j)x.attributes.push_back({r.str(),read_object(r)});
  x.event_time=r.i64();x.observed_time=r.i64();x.evidence_id=r.str();x.supersedes=read_optional_string(r);world.add_event(x);
 }
 const auto revisions=r.count();for(std::size_t i=0;i<revisions;++i){
  ana::world::RevisionRecord x;x.id=r.str();const auto target=r.u32();if(target>1)throw std::invalid_argument("invalid HLG revision target");
  x.target_kind=static_cast<ana::world::RevisionTargetKind>(target);x.target_id=r.str();const auto op=r.u32();if(op>3)throw std::invalid_argument("invalid HLG revision operation");
  x.operation=static_cast<ana::world::RevisionOperation>(op);x.observed_time=r.i64();x.effective_time=r.i64();x.evidence_id=r.str();x.replacement_id=read_optional_string(r);world.add_revision(x);
 }
 world.validate();if(world.fingerprint()!=expected_fingerprint)throw std::invalid_argument("HLG source-world fingerprint changed during checkpoint restore");
 return world;
}
}
std::string serialize_evidence_graph_checkpoint(
 const ana::world::SyntheticWorld& world,
 const std::unordered_map<std::string,std::string>& access_classes,
 const std::unordered_map<std::string,std::uint64_t>& observation_sequences) {
 world.validate();
 if(access_classes.size()!=world.evidence().size()||
    observation_sequences.size()!=world.facts().size()+world.events().size()+world.revisions().size())
  throw std::invalid_argument("HLG checkpoint trusted maps do not match the source world");
 HlgBinaryWriter w;w.str("ANA-HLG-EVIDENCE-GRAPH-CHECKPOINT-1");write_world_payload(w,world);
 std::map<std::string,std::string> ordered_access(access_classes.begin(),access_classes.end());
 w.u64(ordered_access.size());for(const auto& item:ordered_access){w.str(item.first);w.str(item.second);}
 std::map<std::string,std::uint64_t> ordered_sequences(observation_sequences.begin(),observation_sequences.end());
 w.u64(ordered_sequences.size());for(const auto& item:ordered_sequences){w.str(item.first);w.u64(item.second);}
 return std::move(w).take();
}
RestoredEvidenceGraphCheckpoint parse_evidence_graph_checkpoint(const std::string& payload) {
 HlgBinaryReader r(payload);r.magic("ANA-HLG-EVIDENCE-GRAPH-CHECKPOINT-1");
 auto world=std::make_unique<ana::world::SyntheticWorld>(read_world_payload(r));
 std::unordered_map<std::string,std::string> access;const auto access_count=r.count();
 for(std::size_t i=0;i<access_count;++i) {
  auto key=r.str();auto value=r.str();
  if(!access.emplace(std::move(key),std::move(value)).second)
   throw std::invalid_argument("duplicate HLG trusted access-class key");
 }
 std::unordered_map<std::string,std::uint64_t> sequences;const auto sequence_count=r.count();
 for(std::size_t i=0;i<sequence_count;++i){auto key=r.str();auto value=r.u64();if(!sequences.emplace(std::move(key),value).second)throw std::invalid_argument("duplicate HLG observation-sequence key");}
 r.finish();
 auto graph=std::make_unique<EvidenceGraph>(*world,std::move(access),std::move(sequences));
 return {std::move(world),std::move(graph)};
}

std::string serialize_hlg_context_checkpoint(
 const ana::world::SyntheticWorld& world,
 const std::unordered_map<std::string,std::string>& access_classes,
 const std::unordered_map<std::string,std::uint64_t>& observation_sequences,
 const std::vector<ContextRecord>& contexts,
 const std::vector<TrajectoryRecord>& trajectories,
 const std::vector<DerivedInvalidation>& invalidations) {
 HlgBinaryWriter w;w.str("ANA-HLG-CONTEXT-BUNDLE-2");
 w.str(serialize_evidence_graph_checkpoint(world,access_classes,observation_sequences));
 w.str(serialize_context_checkpoint(contexts,invalidations));
 w.str(serialize_trajectory_checkpoint(trajectories));
 return std::move(w).take();
}
RestoredHlgContextCheckpoint parse_hlg_context_checkpoint(const std::string& payload) {
 HlgBinaryReader r(payload);r.magic("ANA-HLG-CONTEXT-BUNDLE-2");
 auto graph=parse_evidence_graph_checkpoint(r.str());
 auto derived=parse_context_checkpoint(r.str());
 auto trajectories=parse_trajectory_checkpoint(r.str());r.finish();
 return {std::move(graph),std::move(derived.first),std::move(trajectories),std::move(derived.second)};
}

} // namespace ana::hlg
