#include "ana_task_generators.hpp"

#include <iostream>
#include <algorithm>
#include <optional>
#include <stdexcept>
#include <string>

using namespace ana::task;
using namespace ana::task::generators;

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}

void exhaustive_f1_small_worlds() {
    using namespace ana::world;
    const char* nodes[] = {"s", "m", "a"};
    struct Edge { const char* subject; const char* predicate; const char* object; };
    const Edge edges[] = {{"s","p","m"},{"s","p","a"},{"m","q","m"},{"m","q","a"},{"a","q","m"},{"a","q","a"}};
    for (unsigned mask = 0; mask < (1u << 6u); ++mask) {
        SyntheticWorld w("oracle-f1-" + std::to_string(mask), mask, GeneratorVersion);
        for (const auto* id : nodes) w.add_entity({id, "node", std::nullopt});
        for (unsigned i = 0; i < 6; ++i) if (mask & (1u << i)) {
            const auto ev = "ev-" + std::to_string(i);
            w.add_evidence({ev, "source-" + ev, "hand-authored", "edge", "generator-visible-v1"});
            w.add_fact({"fact-" + std::to_string(i), edges[i].subject, edges[i].predicate,
                        EntityReference{edges[i].object}, ev, 0, 0, std::nullopt, std::nullopt});
        }
        w.validate();
        std::vector<std::string> expected;
        for (const auto& first : w.facts()) if (first.subject_id == "s" && first.predicate == "p") {
            const auto middle = std::get<EntityReference>(first.object).entity_id;
            for (const auto& second : w.facts())
                if (second.subject_id == middle && second.predicate == "q")
                    expected.push_back(std::get<EntityReference>(second.object).entity_id);
        }
        std::sort(expected.begin(), expected.end());
        expected.erase(std::unique(expected.begin(), expected.end()), expected.end());
        require(oracle_f1_two_hop(w, "s", "p", "q") ==
                (expected.size() == 1 ? expected.front() : std::string{}), "F1 exhaustive oracle mismatch");
    }
}
void exhaustive_f2_boundaries() {
    using namespace ana::world;
    unsigned index = 0;
    for (LogicalTime start = -1; start <= 1; ++start)
        for (LogicalTime end = 0; end <= 2; ++end) if (end > start)
            for (LogicalTime query = -1; query <= 2; ++query) {
                const auto n = index++;
                SyntheticWorld w("oracle-f2-" + std::to_string(n), n, GeneratorVersion);
                w.add_entity({"s","person",std::nullopt}); w.add_entity({"o","organisation",std::nullopt});
                w.add_evidence({"ev","source","hand-authored","interval","generator-visible-v1"});
                w.add_fact({"f","s","p",EntityReference{"o"},"ev",query,query,ValidityInterval{start,end},std::nullopt});
                w.validate();
                const bool expected = query >= start && query < end;
                require((!oracle_f2_at_time(w,"s","p",query).empty()) == expected,
                        "F2 exhaustive interval boundary mismatch");
            }
}
void exhaustive_f3_revision_chains() {
    using namespace ana::world;
    for (unsigned length = 1; length <= 4; ++length) {
        SyntheticWorld w("oracle-f3-" + std::to_string(length), length, GeneratorVersion);
        w.add_entity({"s","project",std::nullopt});
        for (unsigned i = 0; i <= length; ++i) w.add_entity({"v"+std::to_string(i),"person",std::nullopt});
        std::string previous;
        for (unsigned i = 0; i <= length; ++i) {
            const auto ev = "ev"+std::to_string(i), fact = "f"+std::to_string(i);
            w.add_evidence({ev,"source-"+ev,"hand-authored","claim","generator-visible-v1"});
            w.add_fact({fact,"s","p",EntityReference{"v"+std::to_string(i)},ev,i,i,std::nullopt,
                        previous.empty()?std::nullopt:std::optional<std::string>(previous)});
            if (!previous.empty()) {
                const auto rev="rev"+std::to_string(i);
                w.add_evidence({rev,"source-"+rev,"hand-authored","correction","generator-visible-v1"});
                w.add_revision({"r"+std::to_string(i),RevisionTargetKind::Fact,previous,
                                RevisionOperation::Correct,i+1,i,rev,fact});
            }
            previous=fact;
        }
        w.validate();
        require(oracle_f3_current_value(w,"s","p")=="v"+std::to_string(length),
                "F3 exhaustive revision-chain mismatch");
    }
}

}

int main() {
    try {
        exhaustive_f1_small_worlds();
        exhaustive_f2_boundaries();
        exhaustive_f3_revision_chains();
        // Hand-authored contract checks and exhaustive small seed sweeps. The oracle
        // implementations are intentionally separate from task construction.
        for (std::uint64_t seed = 0; seed < 256; ++seed) {
            auto f1 = make_f1_relational(seed, "f1-world-" + std::to_string(seed));
            auto f1_repeat = make_f1_relational(seed, "f1-world-" + std::to_string(seed));
            require(f1.source_world.fingerprint() == f1_repeat.source_world.fingerprint(),
                    "F1 generation is not deterministic");
            require(f1.instance.fingerprint() == f1_repeat.instance.fingerprint(),
                    "F1 task is not deterministic");
            require(f1.ground_truth.fingerprint() == f1_repeat.ground_truth.fingerprint(),
                    "F1 answer key is not deterministic");
            const auto f1_answer = f1.ground_truth.required_answers.front().value;
            const auto f1_subject = f1.source_world.facts().front().subject_id;
            require(oracle_f1_two_hop(f1.source_world, f1_subject, "employed_by", "located_in") == f1_answer,
                    "F1 oracle disagrees with hand-authored expected path");
            require(f1.ground_truth.acceptable_witness_sets.front().size() == 2,
                    "F1 witness must include both path edges");
            {
                std::vector<std::string> edge_evidence;
                for (const auto& fact : f1.source_world.facts()) edge_evidence.push_back(fact.evidence_id);
                auto expected = f1.ground_truth.acceptable_witness_sets.front();
                std::sort(edge_evidence.begin(), edge_evidence.end());
                std::sort(expected.begin(), expected.end());
                require(edge_evidence == expected, "F1 witnesses do not identify the actual path edges");
            }

            auto f2 = make_f2_temporal(seed, "f2-world-" + std::to_string(seed));
            auto f2_repeat = make_f2_temporal(seed, "f2-world-" + std::to_string(seed));
            require(f2.source_world.fingerprint() == f2_repeat.source_world.fingerprint(),
                    "F2 generation is not deterministic");
            const auto& temporal_fact = f2.source_world.facts().front();
            require(oracle_f2_at_time(f2.source_world, temporal_fact.subject_id,
                    temporal_fact.predicate, *f2.instance.spec.query_time) ==
                    f2.ground_truth.required_answers.front().value,
                    "F2 oracle disagrees at the declared query time");
            require(!temporal_fact.validity->contains(*temporal_fact.validity->valid_until),
                    "F2 half-open end boundary was treated as active");
            require(temporal_fact.validity->contains(temporal_fact.validity->valid_from),
                    "F2 start boundary was not treated as active");
            require(f2.ground_truth.acceptable_witness_sets.front() ==
                    std::vector<std::string>{temporal_fact.evidence_id},
                    "F2 witness does not identify the temporally active fact");

            auto f3 = make_f3_revision(seed, "f3-world-" + std::to_string(seed));
            auto f3_repeat = make_f3_revision(seed, "f3-world-" + std::to_string(seed));
            require(f3.source_world.fingerprint() == f3_repeat.source_world.fingerprint(),
                    "F3 generation is not deterministic");
            const auto& initial = f3.source_world.facts().front();
            require(oracle_f3_current_value(f3.source_world, initial.subject_id, initial.predicate) ==
                    f3.ground_truth.required_answers.front().value,
                    "F3 oracle disagrees with revision head");
            require(f3.source_world.revisions().size() == 1 &&
                    f3.source_world.revisions().front().operation == ana::world::RevisionOperation::Correct,
                    "F3 fixture lacks its explicit correction lineage");
            for (const auto operation : {ana::world::RevisionOperation::Replace,
                                         ana::world::RevisionOperation::Correct,
                                         ana::world::RevisionOperation::Retract,
                                         ana::world::RevisionOperation::Reinstate}) {
                auto scenario = make_f3_revision(seed, "f3-scenario-" + std::to_string(seed) +
                                                  "-" + ana::world::revision_operation_name(operation), operation);
                const auto oracle_answer = oracle_f3_current_value(scenario.source_world,
                    scenario.source_world.facts().front().subject_id, "managed_by");
                if (operation == ana::world::RevisionOperation::Retract) {
                    require(oracle_answer.empty() && scenario.ground_truth.status == AnswerStatus::NoMatch,
                            "F3 retraction did not produce a closed-world no-match");
                } else {
                    require(oracle_answer == scenario.ground_truth.required_answers.front().value,
                            "F3 scenario oracle disagrees with answer key");
                }
                if (operation == ana::world::RevisionOperation::Replace ||
                    operation == ana::world::RevisionOperation::Correct) {
                    const auto& replacement_fact = scenario.source_world.facts().back();
                    const auto& revision = scenario.source_world.revisions().back();
                    auto witness = scenario.ground_truth.acceptable_witness_sets.front();
                    std::sort(witness.begin(), witness.end());
                    std::vector<std::string> expected{replacement_fact.evidence_id, revision.evidence_id};
                    std::sort(expected.begin(), expected.end());
                    require(witness == expected, "F3 replacement witness omits replacement or revision evidence");
                } else if (operation == ana::world::RevisionOperation::Reinstate) {
                    const auto& revision = scenario.source_world.revisions().back();
                    auto witness = scenario.ground_truth.acceptable_witness_sets.front();
                    std::sort(witness.begin(), witness.end());
                    std::vector<std::string> expected{scenario.source_world.facts().front().evidence_id,
                                                      revision.evidence_id};
                    std::sort(expected.begin(), expected.end());
                    require(witness == expected, "F3 reinstatement witness omits claim or reinstatement evidence");
                } else {
                    require(scenario.ground_truth.acceptable_witness_sets.empty(),
                            "F3 no-match retraction must not expose a proof witness");
                }
                scenario.instance.validate_against(scenario.source_world);
                scenario.ground_truth.validate_against(scenario.instance, scenario.source_world);
            }

            f1.instance.validate_against(f1.source_world);
            f1.ground_truth.validate_against(f1.instance, f1.source_world);
            f2.instance.validate_against(f2.source_world);
            f2.ground_truth.validate_against(f2.instance, f2.source_world);
            f3.instance.validate_against(f3.source_world);
            f3.ground_truth.validate_against(f3.instance, f3.source_world);
        }

        auto dev = make_f1_relational(7, "partition-dev");
        auto val = make_f2_temporal(7, "partition-val");
        auto held = make_f3_revision(7, "partition-held");
        DatasetManifest manifest;
        manifest.id = "generator-partitions";
        manifest.dataset_version = GeneratorVersion;
        manifest.development = {{dev.source_world.id(), dev.source_world.fingerprint()}};
        manifest.validation = {{val.source_world.id(), val.source_world.fingerprint()}};
        manifest.held_out = {{held.source_world.id(), held.source_world.fingerprint()}};
        manifest.validate();
        manifest.validate_task(dev.instance, dev.source_world);
        manifest.validate_task(val.instance, val.source_world);
        manifest.validate_task(held.instance, held.source_world);
        require(manifest.split_for_world(dev.source_world.id()) == Split::Development &&
                manifest.split_for_world(val.source_world.id()) == Split::Validation &&
                manifest.split_for_world(held.source_world.id()) == Split::HeldOut,
                "world-level split assignment failed");

        auto overlap = manifest;
        overlap.held_out.push_back(manifest.development.front());
        bool rejected = false;
        try { overlap.validate(); } catch (const std::invalid_argument&) { rejected = true; }
        require(rejected, "cross-split world reuse was accepted");
        std::cout << "ANA-0.6 F1/F2/F3 generator and oracle checks passed (256 seeds/family)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
