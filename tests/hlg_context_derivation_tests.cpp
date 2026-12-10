#include "ana_hlg_derivation.hpp"

#include <algorithm>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <cstdlib>
#include <iterator>
#include <stdexcept>
#include <string>
#include <unordered_map>

using namespace ana::world;
using namespace ana::hlg;

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template <typename F>
void require_invalid(F&& fn, const char* message) {
    bool rejected = false;
    try { fn(); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, message);
}

SyntheticWorld history_world() {
    SyntheticWorld world("wp17b-history", 19, "wp17b-fixture-v1");
    world.add_entity({"person-1", "person", "Person"});
    world.add_entity({"org-1", "organisation", "Org"});
    world.add_evidence({"ev-1", "source-1", "fixture", "old assertion", "development-v1"});
    world.add_evidence({"ev-2", "source-2", "correction", "replacement assertion", "development-v1"});
    world.add_evidence({"ev-3", "source-3", "late event", "event payload", "audit-v1"});
    world.add_fact({"fact-1", "person-1", "works_at", EntityReference{"org-1"},
                    "ev-1", 2, 3, ValidityInterval{0, 5}, std::nullopt});
    world.add_fact({"fact-2", "person-1", "works_at", EntityReference{"org-1"},
                    "ev-2", 2, 12, ValidityInterval{5, 10}, std::string("fact-1")});
    world.add_event({"event-1", "joined", {{"person", EntityReference{"person-1"}}},
                     1, 9, "ev-3", std::nullopt});
    world.add_revision({"revision-1", RevisionTargetKind::Fact, "fact-1",
                        RevisionOperation::Correct, 13, 5, "ev-2", "fact-2"});
    world.validate();
    return world;
}

EvidenceGraph history_graph(const SyntheticWorld& world) {
    return EvidenceGraph(world,
        {{"ev-1", "development"}, {"ev-2", "development"}, {"ev-3", "audit"}},
        {{"fact-1", 1}, {"fact-2", 4}, {"event-1", 5}, {"revision-1", 4}});
}

ContextRequest base_request() {
    ContextRequest request;
    request.request_id = "ctx-request-1";
    request.query_id = "query-1";
    request.stream_id = "stream-1";
    request.schema_id = "world-schema-v1";
    request.derivation_policy_id = "context-policy-v1";
    request.policy_version = "1";
    request.producer_id = "wp17b-test";
    request.source_revision = "ana-test-commit";
    request.hlg_source_pin = "2e484b162e00ca2d99a9352093c69ddcd136f5f3";
    request.as_of_sequence = 4;
    request.world_time = 6;
    request.candidate_assertion_ids = {"fact-1", "fact-2", "event-1"};
    request.candidate_revision_ids = {"revision-1"};
    request.allowed_access_classes = {"development"};
    request.allowed_kinds = {AssertionKind::Fact};
    request.required_predicates = {"works_at"};
    request.functional_predicates = {"works_at"};
    request.limits = {16, 100000, 1000};
    return request;
}

SyntheticWorld conflict_world() {
    SyntheticWorld world("wp17b-conflict", 20, "conflict-fixture-v1");
    world.add_entity({"person-1", "person", "Person"});
    world.add_entity({"org-1", "organisation", "Org One"});
    world.add_entity({"org-2", "organisation", "Org Two"});
    world.add_evidence({"ev-a", "source-a", "fixture", "first", "development-v1"});
    world.add_evidence({"ev-b", "source-b", "fixture", "second", "development-v1"});
    world.add_fact({"fact-a", "person-1", "works_at", EntityReference{"org-1"},
                    "ev-a", 1, 1, ValidityInterval{0, 10}, std::nullopt});
    world.add_fact({"fact-b", "person-1", "works_at", EntityReference{"org-2"},
                    "ev-b", 1, 2, ValidityInterval{0, 10}, std::nullopt});
    world.validate();
    return world;
}
}

void verify_hlg_bundle_in_fresh_process(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open HLG checkpoint bundle in fresh process");
    const std::string payload((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    auto restored = parse_hlg_context_checkpoint(payload);
    ContextLedger ledger(*restored.evidence_graph.graph);
    ledger.restore_checkpoint(std::move(restored.contexts), std::move(restored.trajectories),
                             std::move(restored.invalidations));
    require(ledger.contexts().size() == 1 && ledger.trajectories().size() == 1 &&
            ledger.invalidations().size() == 2,
            "fresh process did not restore the complete HLG derived-record bundle");
    require(ledger.is_invalidated(ledger.contexts().front().id, 4) &&
            ledger.is_invalidated(ledger.trajectories().front().id, 4),
            "fresh-process HLG correction invalidations were not restored");
}

int main(int argc, char** argv) {
    if (argc == 3 && std::string(argv[1]) == "--restore-hlg") {
        try { verify_hlg_bundle_in_fresh_process(argv[2]); return 0; }
        catch (const std::exception& error) {
            std::cerr << "WP-20 fresh-process HLG restore failure: " << error.what() << '\n';
            return 1;
        }
    }
    if (argc != 1) {
        std::cerr << "unexpected HLG test arguments\n";
        return 1;
    }
    try {
        const auto world = history_world();
        const auto graph = history_graph(world);
        ContextLedger ledger(graph);

        const auto request = base_request();
        const auto context = ledger.assemble(request);
        require(context.decision.kind == ContextDecisionKind::Accept,
                "valid bounded query did not produce ACCEPT");
        require(!context.decision.reason.empty() && context.decision.policy_id == request.derivation_policy_id,
                "context decision omitted reason or policy identity");
        require(context.assertions.size() == 1 && context.assertions.front().record_id == "fact-2",
                "context included future, invalid or wrong-kind evidence");
        require(context.excluded.size() == 2,
                "context did not record explicit exclusions");
        require(context.lineage_assertions.size() == 2 &&
                context.lineage_assertions[0].record_id == "fact-1" &&
                context.lineage_assertion_ids.size() == 2 &&
                context.lineage_assertion_ids[0] == "fact-1" &&
                context.lineage_assertion_ids[1] == "fact-2",
                "context did not retain transitive assertion lineage");
        require(context.lineage_revision_ids.size() == 1 &&
                context.lineage_revision_ids.front() == "revision-1",
                "context did not retain revision lineage");
        require(context.source_evidence.size() == 2,
                "context did not retain exact transitive source evidence");

        TrajectoryRequest trajectory_request;
        trajectory_request.request_id = "trajectory-request-1";
        trajectory_request.context_id = context.id;
        trajectory_request.derivation_policy_id = "trajectory-policy-v1";
        trajectory_request.policy_version = "1";
        trajectory_request.producer_id = "wp17b-test";
        trajectory_request.source_revision = "ana-test-commit";
        trajectory_request.hlg_source_pin = request.hlg_source_pin;
        trajectory_request.paths = {
            {"witness-path-a", {"fact-1", "fact-2"}, {"supersedes"}},
            {"witness-path-b", {"fact-2"}, {}}
        };
        trajectory_request.limits = {8, 100000, 1000};
        const auto trajectory = ledger.derive_trajectory(trajectory_request);
        require(trajectory.decision.kind == ContextDecisionKind::Accept,
                "valid witness paths did not produce ACCEPT trajectory");
        require(trajectory.paths.size() == 2 &&
                trajectory.paths[0].path_id == "witness-path-a" &&
                trajectory.paths[1].path_id == "witness-path-b",
                "distinct witness paths were coalesced or reordered");
        require(trajectory.lineage_assertions.size() == 2 &&
                trajectory.lineage_revisions.size() == 1 &&
                trajectory.lineage_assertion_ids.size() == 2 &&
                trajectory.lineage_revision_ids.size() == 1,
                "trajectory omitted transitive assertion/revision lineage");
        require(trajectory.source_evidence.size() == 2,
                "trajectory omitted transitive source evidence");

        ContextLedger replay_context_ledger(graph);
        const auto replay_context = replay_context_ledger.assemble(request);
        require(replay_context.id == context.id &&
                replay_context.content_digest == context.content_digest,
                "context replay did not reproduce the same immutable content identity");

        ContextRequest later_request = request;
        later_request.request_id = "ctx-recomputed-as-of-5";
        later_request.as_of_sequence = 5;
        ContextLedger recompute_ledger(graph);
        const auto recomputed_context = recompute_ledger.assemble(later_request);
        require(recomputed_context.as_of_sequence == 5 && recomputed_context.id != context.id &&
                recompute_ledger.contexts().size() == 1,
                "new as-of derivation did not preserve a distinct immutable context");

        ContextLedger replay_trajectory_ledger(graph);
        const auto replay_trajectory_context = replay_trajectory_ledger.assemble(request);
        auto replay_trajectory_request = trajectory_request;
        replay_trajectory_request.context_id = replay_trajectory_context.id;
        const auto replay_trajectory =
            replay_trajectory_ledger.derive_trajectory(replay_trajectory_request);
        require(replay_trajectory.id == trajectory.id &&
                replay_trajectory.content_digest == trajectory.content_digest,
                "trajectory replay did not reproduce the same immutable content identity");

        const auto context_digest_before = ledger.contexts().front().content_digest;
        const auto invalidations = ledger.invalidate_dependents(
            "fact-1", "revision-1", 4, "source assertion corrected");
        require(invalidations.size() == 2,
                "correction did not append invalidations for context and trajectory");
        require(!ledger.is_invalidated(context.id, 3) && ledger.is_invalidated(context.id, 4) &&
                ledger.is_invalidated(trajectory.id, 4),
                "invalidation as-of sequence was not respected");
        require(ledger.contexts().front().content_digest == context_digest_before &&
                ledger.contexts().size() == 1 && ledger.trajectories().size() == 1,
                "correction mutated or deleted an immutable derived record");


        // WP-20 durable binary checkpoint codec: preserve exact derived records and restore
        // them into a fresh ContextLedger bound to the same verified world graph.
        const auto hlg_context_payload = serialize_context_checkpoint(ledger.contexts(), ledger.invalidations());
        const auto decoded_context_payload = parse_context_checkpoint(hlg_context_payload);
        const auto hlg_trajectory_payload = serialize_trajectory_checkpoint(ledger.trajectories());
        const auto decoded_trajectories = parse_trajectory_checkpoint(hlg_trajectory_payload);
        require(decoded_context_payload.first.size() == ledger.contexts().size() &&
                decoded_context_payload.second.size() == ledger.invalidations().size() &&
                decoded_trajectories.size() == ledger.trajectories().size(),
                "HLG checkpoint codec changed record cardinality");
        require(decoded_context_payload.first.front().content_digest == ledger.contexts().front().content_digest &&
                decoded_trajectories.front().content_digest == ledger.trajectories().front().content_digest,
                "HLG checkpoint codec changed immutable record identity");
        ContextLedger restored_hlg_ledger(graph);
        restored_hlg_ledger.restore_checkpoint(decoded_context_payload.first, decoded_trajectories,
                                               decoded_context_payload.second);
        require(restored_hlg_ledger.contexts().front().id == context.id &&
                restored_hlg_ledger.trajectories().front().id == trajectory.id &&
                restored_hlg_ledger.is_invalidated(context.id, 4) &&
                restored_hlg_ledger.is_invalidated(trajectory.id, 4),
                "HLG checkpoint did not rehydrate contexts, trajectories and correction invalidations");

        const auto context_bundle_payload = serialize_hlg_context_checkpoint(
            world, {{"ev-1", "development"}, {"ev-2", "development"}, {"ev-3", "audit"}},
            {{"fact-1", 1}, {"fact-2", 4}, {"event-1", 5}, {"revision-1", 4}},
            ledger.contexts(), ledger.trajectories(), ledger.invalidations());
        auto restored_context_bundle = parse_hlg_context_checkpoint(context_bundle_payload);
        require(restored_context_bundle.evidence_graph.world->fingerprint() == world.fingerprint() &&
                restored_context_bundle.evidence_graph.graph->identity().fingerprint == graph.identity().fingerprint,
                "HLG checkpoint did not reconstruct exact source world and trusted graph maps");
        ContextLedger clean_graph_ledger(*restored_context_bundle.evidence_graph.graph);
        clean_graph_ledger.restore_checkpoint(std::move(restored_context_bundle.contexts),
                                              std::move(restored_context_bundle.trajectories),
                                              std::move(restored_context_bundle.invalidations));
        require(clean_graph_ledger.contexts().front().id == context.id &&
                clean_graph_ledger.trajectories().front().id == trajectory.id &&
                clean_graph_ledger.is_invalidated(context.id, 4),
                "HLG derived records did not rehydrate against reconstructed source world");
        const auto hlg_bundle_path = std::filesystem::temp_directory_path() / "ana-wp20-hlg-fresh-process.bin";
        {
            std::ofstream out(hlg_bundle_path, std::ios::binary | std::ios::trunc);
            out.write(context_bundle_payload.data(), static_cast<std::streamsize>(context_bundle_payload.size()));
            require(static_cast<bool>(out), "could not persist HLG bundle for fresh-process test");
        }
        const auto child_command = "\"" + std::string(argv[0]) + "\" --restore-hlg \"" +
                                   hlg_bundle_path.string() + "\"";
        const int child_status = std::system(child_command.c_str());
        std::filesystem::remove(hlg_bundle_path);
        require(child_status == 0, "HLG source graph/context/trajectory bundle failed fresh-process restore");
        bool truncated_hlg_checkpoint = false;
        try { (void)parse_context_checkpoint(hlg_context_payload.substr(0, hlg_context_payload.size() - 1)); }
        catch (const std::invalid_argument&) { truncated_hlg_checkpoint = true; }
        require(truncated_hlg_checkpoint, "truncated HLG checkpoint payload was accepted");

        auto novel_request = base_request();
        novel_request.request_id = "ctx-novel";
        novel_request.required_predicates = {"lives_in"};
        novel_request.functional_predicates.clear();
        novel_request.novelty_policy_id = "novelty-policy-v1";
        ContextLedger novel_ledger(graph);
        require(novel_ledger.assemble(novel_request).decision.kind == ContextDecisionKind::Novel,
                "declared novelty candidate did not produce NOVEL");

        auto abstain_request = base_request();
        abstain_request.request_id = "ctx-abstain";
        abstain_request.allowed_access_classes = {"audit"};
        abstain_request.novelty_policy_id = "novelty-policy-v1";
        ContextLedger abstain_ledger(graph);
        require(abstain_ledger.assemble(abstain_request).decision.kind == ContextDecisionKind::Abstain,
                "access-restricted evidence was incorrectly promoted to NOVEL or ACCEPT");

        auto capacity_request = base_request();
        capacity_request.request_id = "ctx-capacity";
        capacity_request.limits.candidate_limit = 1;
        ContextLedger capacity_ledger(graph);
        const auto capacity = capacity_ledger.assemble(capacity_request);
        require(capacity.decision.kind == ContextDecisionKind::CapacityExceeded &&
                !capacity.excluded.empty(),
                "candidate exhaustion was not explicit or excluded members were lost");

        auto lineage_budget_request = base_request();
        lineage_budget_request.request_id = "ctx-lineage-capacity";
        lineage_budget_request.candidate_assertion_ids = {"fact-2"};
        lineage_budget_request.candidate_revision_ids.clear();
        const auto fact_two = std::find_if(graph.assertion_refs().begin(), graph.assertion_refs().end(),
            [](const auto& ref) { return ref.record_id == "fact-2"; });
        require(fact_two != graph.assertion_refs().end(), "fixture fact-2 reference missing");
        lineage_budget_request.limits.byte_limit =
            fact_two->record_id.size() + fact_two->subject_id.size() +
            fact_two->semantic_key.size() + fact_two->value_signature.size() +
            fact_two->evidence.evidence_id.size() + fact_two->evidence.content_digest.size() +
            fact_two->evidence.access_class.size();
        ContextLedger lineage_budget_ledger(graph);
        const auto lineage_capacity = lineage_budget_ledger.assemble(lineage_budget_request);
        require(lineage_capacity.decision.kind == ContextDecisionKind::CapacityExceeded &&
                std::any_of(lineage_capacity.excluded.begin(), lineage_capacity.excluded.end(),
                    [](const auto& item) { return item.reason == "transitive_lineage_capacity_exceeded"; }),
                "transitive lineage budget exhaustion was not explicitly recorded");

        auto zero_budget_request = base_request();
        zero_budget_request.request_id = "ctx-zero-budget";
        zero_budget_request.limits.byte_limit = 0;
        ContextLedger zero_budget_ledger(graph);
        const auto zero_budget = zero_budget_ledger.assemble(zero_budget_request);
        require(zero_budget.decision.kind == ContextDecisionKind::CapacityExceeded &&
                !zero_budget.excluded.empty(),
                "zero resource budget did not fail closed");

        auto conflict = conflict_world();
        EvidenceGraph conflict_graph(conflict, {{"ev-a", "development"}, {"ev-b", "development"}},
                                     {{"fact-a", 1}, {"fact-b", 2}});
        auto conflict_request = base_request();
        conflict_request.request_id = "ctx-conflict";
        conflict_request.candidate_assertion_ids = {"fact-a", "fact-b"};
        conflict_request.candidate_revision_ids.clear();
        conflict_request.as_of_sequence = 2;
        conflict_request.world_time = 4;
        ContextLedger conflict_ledger(conflict_graph);
        require(conflict_ledger.assemble(conflict_request).decision.kind == ContextDecisionKind::Conflict,
                "functional predicate contradiction did not produce CONFLICT");

        auto ambiguous_request = conflict_request;
        ambiguous_request.request_id = "ctx-ambiguous";
        ambiguous_request.functional_predicates.clear();
        ambiguous_request.singular_predicates = {"works_at"};
        ContextLedger ambiguous_ledger(conflict_graph);
        require(ambiguous_ledger.assemble(ambiguous_request).decision.kind == ContextDecisionKind::Ambiguous,
                "singular unresolved alternatives did not produce AMBIGUOUS");

        auto trajectory_lineage_request = trajectory_request;
        trajectory_lineage_request.request_id = "trajectory-lineage-capacity";
        trajectory_lineage_request.paths = {{"path-fact-2", {"fact-2"}, {}}};
        const auto fact_two_for_path = std::find_if(graph.assertion_refs().begin(), graph.assertion_refs().end(),
            [](const auto& ref) { return ref.record_id == "fact-2"; });
        trajectory_lineage_request.limits.byte_limit =
            fact_two_for_path->record_id.size() + fact_two_for_path->subject_id.size() +
            fact_two_for_path->semantic_key.size() + fact_two_for_path->value_signature.size() +
            fact_two_for_path->evidence.evidence_id.size() + fact_two_for_path->evidence.content_digest.size() +
            fact_two_for_path->evidence.access_class.size();
        ContextLedger trajectory_lineage_ledger(graph);
        const auto trajectory_lineage_context = trajectory_lineage_ledger.assemble(request);
        trajectory_lineage_request.context_id = trajectory_lineage_context.id;
        const auto trajectory_lineage_capacity =
            trajectory_lineage_ledger.derive_trajectory(trajectory_lineage_request);
        require(trajectory_lineage_capacity.decision.kind == ContextDecisionKind::CapacityExceeded &&
                std::any_of(trajectory_lineage_capacity.excluded.begin(), trajectory_lineage_capacity.excluded.end(),
                    [](const auto& item) { return item.reason == "trajectory_lineage_capacity_exceeded"; }),
                "trajectory transitive lineage budget exhaustion was not recorded");

        auto trajectory_capacity_request = trajectory_request;
        trajectory_capacity_request.request_id = "trajectory-capacity";
        trajectory_capacity_request.context_id = context.id;
        trajectory_capacity_request.limits.byte_limit = 1;
        ContextLedger trajectory_capacity_ledger(graph);
        const auto capacity_context = trajectory_capacity_ledger.assemble(request);
        trajectory_capacity_request.context_id = capacity_context.id;
        const auto trajectory_capacity_result = trajectory_capacity_ledger.derive_trajectory(trajectory_capacity_request);
        require(trajectory_capacity_result.decision.kind == ContextDecisionKind::CapacityExceeded &&
                !trajectory_capacity_result.excluded.empty(),
                "trajectory byte exhaustion did not produce CAPACITY_EXCEEDED");

        auto rejected_context = base_request();
        rejected_context.request_id = "ctx-rejected";
        rejected_context.allowed_access_classes = {"audit"};
        ContextLedger rejected_ledger(graph);
        const auto rejected = rejected_ledger.assemble(rejected_context);
        TrajectoryRequest rejected_trajectory = trajectory_request;
        rejected_trajectory.request_id = "trajectory-rejected";
        rejected_trajectory.context_id = rejected.id;
        const auto rejected_trajectory_result = rejected_ledger.derive_trajectory(rejected_trajectory);
        require(rejected_trajectory_result.decision.kind == ContextDecisionKind::Abstain &&
                rejected_trajectory_result.excluded.size() == rejected_trajectory.paths.size(),
                "trajectory was derived from a non-accepted context");

        require_invalid([&] {
            auto bad = base_request();
            bad.candidate_assertion_ids = {"not-a-record"};
            ContextLedger invalid_ledger(graph);
            (void)invalid_ledger.assemble(bad);
        }, "unknown context candidate was accepted");

        std::cout << "WP-17B context and trajectory tests passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "WP-17B context and trajectory test failure: " << error.what() << '\n';
        return 1;
    }
}
