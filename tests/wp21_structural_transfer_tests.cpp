#include "ana_task_generators.hpp"

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
}

int main() {
    try {
        using namespace ana::task;
        using namespace ana::task::generators;
        for (std::uint64_t seed = 0; seed < 128; ++seed) {
            const auto world_id = "wp21-structural-transfer-" + std::to_string(seed);
            const auto generated = make_f4_structural_transfer(seed, world_id);
            const auto repeated = make_f4_structural_transfer(seed, world_id);
            require(generated.source_world.fingerprint() == repeated.source_world.fingerprint(),
                    "structural-transfer world generation is not deterministic");
            require(generated.instance.fingerprint() == repeated.instance.fingerprint(),
                    "structural-transfer task generation is not deterministic");
            require(generated.ground_truth.fingerprint() == repeated.ground_truth.fingerprint(),
                    "structural-transfer evaluator record is not deterministic");

            generated.instance.validate_against(generated.source_world);
            generated.ground_truth.validate_against(generated.instance, generated.source_world);

            const auto& facts = generated.source_world.facts();
            const auto employment = std::find_if(facts.begin(), facts.end(),
                [](const auto& fact) { return fact.predicate == "employed_by"; });
            require(employment != facts.end(), "structural motif lacks employment edge");
            const auto subsidiary = std::get<ana::world::EntityReference>(employment->object).entity_id;
            const auto affiliation = std::find_if(facts.begin(), facts.end(),
                [&](const auto& fact) {
                    return fact.subject_id == subsidiary && fact.predicate == "subsidiary_of";
                });
            require(affiliation != facts.end(),
                    "held-out motif lacks the intermediate subsidiary-parent edge");
            const auto affiliation_count = std::count_if(facts.begin(), facts.end(),
                [&](const auto& fact) {
                    return fact.subject_id == subsidiary && fact.predicate == "subsidiary_of";
                });
            require(affiliation_count == 2,
                    "structural fixture must include a decoy parent path requiring revision resolution");
            const auto parent = std::get<ana::world::EntityReference>(affiliation->object).entity_id;
            const auto ownership = std::find_if(facts.begin(), facts.end(),
                [&](const auto& fact) {
                    return fact.predicate == "owned_by" &&
                           std::get<ana::world::EntityReference>(fact.object).entity_id == parent;
                });
            require(ownership != facts.end(), "structural motif lacks parent ownership edge");

            const auto person = generated.source_world.entities().front().id;
            const auto query_time = *generated.instance.spec.query_time;
            const auto oracle = oracle_f4_structural_transfer(
                generated.source_world, person, query_time);
            require(oracle.status == AnswerStatus::Resolved,
                    "independent structural-transfer oracle did not resolve");
            require(oracle.answers.size() == generated.ground_truth.required_answers.size(),
                    "structural-transfer oracle answer count disagrees with generated ground truth");
            for (std::size_t i = 0; i < oracle.answers.size(); ++i)
                require(oracle.answers[i].slot == generated.ground_truth.required_answers[i].slot &&
                        oracle.answers[i].value == generated.ground_truth.required_answers[i].value,
                        "structural-transfer oracle answer disagrees with generated ground truth");
            require(oracle.acceptable_witness_sets ==
                    generated.ground_truth.acceptable_witness_sets,
                    "structural-transfer oracle witnesses disagree with generated ground truth");
            require(oracle.acceptable_witness_sets.size() == 1 &&
                    oracle.acceptable_witness_sets.front().size() == 5,
                    "structural-transfer witness must cover all four edges and revision evidence");
            require(oracle_f4_structural_transfer(
                        generated.source_world, person, query_time - 1).status ==
                    AnswerStatus::InsufficientEvidence,
                    "structural-transfer oracle ignored employment validity boundary");

            auto ambiguous = generated.source_world;
            const auto project = generated.ground_truth.required_answers.front().value;
            const auto manager = "competing-manager-" + std::to_string(seed);
            const auto evidence_id = "competing-evidence-" + std::to_string(seed);
            ambiguous.add_entity({manager, "person", std::nullopt});
            ambiguous.add_evidence({evidence_id, "source-" + evidence_id, "test",
                                    "competing management evidence", "generator-visible-v1"});
            ambiguous.add_fact({"competing-management-" + std::to_string(seed), project,
                                "managed_by", ana::world::EntityReference{manager}, evidence_id,
                                query_time, query_time,
                                ana::world::ValidityInterval{query_time, std::nullopt}, std::nullopt});
            ambiguous.validate();
            require(oracle_f4_structural_transfer(ambiguous, person, query_time).status ==
                    AnswerStatus::Ambiguous,
                    "structural-transfer oracle failed to detect competing manager path");
        }
        std::cout << "ANA-0.7 WP-21 held-out structural-transfer fixtures passed (128 seeds)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
