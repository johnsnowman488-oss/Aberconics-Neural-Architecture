#include "ana_curriculum.hpp"
#include "ana_task_generators.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
template <typename F>
void require_invalid(F&& fn, const char* message) {
    bool rejected = false;
    try { fn(); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, message);
}
ana::curriculum::Encounter entry(const std::string& id,
                                 ana::curriculum::Phase phase,
                                 const ana::task::generators::GeneratedTask& task,
                                 ana::task::Split split,
                                 std::uint64_t seed) {
    ana::curriculum::Encounter result;
    result.encounter_id = id;
    result.phase = phase;
    result.task_id = task.instance.id;
    result.world_id = task.source_world.id();
    result.world_fingerprint = task.source_world.fingerprint();
    result.family = task.instance.spec.family;
    result.split = split;
    result.seed = seed;
    result.task_fingerprint = task.instance.fingerprint();
    result.evidence_fingerprint = task.instance.permitted_input.fingerprint();
    result.evaluator_fingerprint = task.ground_truth.fingerprint();
    result.difficulty.max_reasoning_depth = task.instance.spec.max_reasoning_depth;
    result.difficulty.permitted_fact_count =
        static_cast<std::uint32_t>(task.instance.permitted_input.facts.size());
    result.difficulty.temporal_fact_count = static_cast<std::uint32_t>(std::count_if(
        task.instance.permitted_input.facts.begin(), task.instance.permitted_input.facts.end(),
        [](const auto& fact) { return fact.validity.has_value(); }));
    result.difficulty.revision_count =
        static_cast<std::uint32_t>(task.instance.permitted_input.revisions.size());
    result.difficulty.permitted_evidence_count =
        static_cast<std::uint32_t>(task.instance.permitted_input.evidence.size());
    return result;
}
void require_near(double actual, double expected, const char* message) {
    require(std::abs(actual - expected) < 1e-12, message);
}
}

int main() {
    try {
        using namespace ana;
        using namespace task;
        using namespace task::generators;
        using namespace curriculum;

        auto f1 = make_f1_relational(11, "wp21-f1-development");
        auto f2 = make_f2_temporal(12, "wp21-f2-development");
        auto f3 = make_f3_revision(13, "wp21-f3-development");
        auto f4 = make_f4_combined(14, "wp21-f4-development");
        auto f3_retract = make_f3_revision(15, "wp21-f3-correction", world::RevisionOperation::Retract);
        auto f1_acquire = make_f1_relational(16, "wp21-f1-acquire");
        auto f2_interleave = make_f2_temporal(17, "wp21-f2-interleave");
        auto heldout_f1 = make_f1_relational(111, "wp21-f1-heldout");
        auto heldout_f4 = make_f4_structural_transfer(112, "wp21-f4-structural-heldout");

        Manifest manifest;
        manifest.id = "ana-07-wp21-fixture-v1";
        manifest.protocol_id = "ANA-07-WP21-CURRICULUM-01";
        manifest.protocol_version = "0.2";
        manifest.condition_id = "ana06-learning-disabled-semantic-fixed";
        manifest.adapter_fingerprint = "semantic-aware-fixed-v1";
        manifest.source_revision = "fixture-source-commit";
        manifest.generator_version = GeneratorVersion;
        manifest.dataset_manifest.id = "ana-07-wp21-dataset-v1";
        manifest.dataset_manifest.dataset_version = "wp21-fixture-dataset-0.1";
        manifest.dataset_manifest.development = {
            {f1.source_world.id(), f1.source_world.fingerprint()},
            {f2.source_world.id(), f2.source_world.fingerprint()},
            {f3.source_world.id(), f3.source_world.fingerprint()},
            {f1_acquire.source_world.id(), f1_acquire.source_world.fingerprint()},
            {f2_interleave.source_world.id(), f2_interleave.source_world.fingerprint()},
            {f3_retract.source_world.id(), f3_retract.source_world.fingerprint()},
            {f4.source_world.id(), f4.source_world.fingerprint()}
        };
        manifest.dataset_manifest.held_out = {
            {heldout_f1.source_world.id(), heldout_f1.source_world.fingerprint()},
            {heldout_f4.source_world.id(), heldout_f4.source_world.fingerprint()}
        };
        manifest.dataset_manifest_fingerprint = manifest.dataset_manifest.fingerprint();
        manifest.ordered_encounters.push_back(entry("enc-f1-entry", Phase::EntryBaseline, f1, Split::Development, 11));
        manifest.ordered_encounters.push_back(entry("enc-f2-entry", Phase::EntryBaseline, f2, Split::Development, 12));
        manifest.ordered_encounters.push_back(entry("enc-f3-entry", Phase::EntryBaseline, f3, Split::Development, 13));
        manifest.ordered_encounters.push_back(entry("enc-f1-acquire", Phase::FamilyAcquisition,
                                                    f1_acquire, Split::Development, 16));
        manifest.ordered_encounters.push_back(entry("enc-f2-interleave", Phase::Interleaved,
                                                    f2_interleave, Split::Development, 17));
        auto delayed = manifest.ordered_encounters.front();
        delayed.encounter_id = "enc-f1-delayed";
        delayed.phase = Phase::DelayedRevisit;
        delayed.revisit_of = "enc-f1-entry";
        delayed.intervening_encounters = 4;
        manifest.ordered_encounters.push_back(delayed);
        manifest.ordered_encounters.push_back(entry("enc-f3-correct", Phase::Correction,
                                                    f3_retract, Split::Development, 15));
        manifest.ordered_encounters.push_back(entry("enc-f4-compose", Phase::CompositionTransfer,
                                                    f4, Split::Development, 14));
        manifest.ordered_encounters.push_back(entry("enc-f1-heldout-instance",
                                                    Phase::CompositionTransfer,
                                                    heldout_f1, Split::HeldOut, 111));
        manifest.ordered_encounters.push_back(entry("enc-f4-heldout-structure",
                                                    Phase::CompositionTransfer,
                                                    heldout_f4, Split::HeldOut, 112));
        auto post = manifest.ordered_encounters[1];
        post.encounter_id = "enc-f2-post-retention";
        post.phase = Phase::PostSequenceRetention;
        post.revisit_of = "enc-f2-entry";
        post.intervening_encounters = 8;
        manifest.ordered_encounters.push_back(post);

        manifest.validate();
        auto matched_control = manifest;
        matched_control.condition_id = "ana06-numeric-fixed-control";
        matched_control.adapter_fingerprint = "numeric-residual-fixed-v1";
        validate_matched_pair(manifest, matched_control);
        auto mismatched_control = matched_control;
        mismatched_control.ordered_encounters[0].evidence_fingerprint = "different-permitted-evidence";
        require_invalid([&] { validate_matched_pair(manifest, mismatched_control); },
                        "matched conditions with different permitted evidence were accepted");
        const auto fingerprint = manifest.fingerprint();
        require(fingerprint == manifest.fingerprint(), "curriculum manifest fingerprint is unstable");
        const auto canonical_manifest = manifest.canonical_json();
        require(canonical_manifest.find("\"ordered_encounters\":[") != std::string::npos &&
                canonical_manifest.find("\"dataset_manifest\":{") != std::string::npos &&
                canonical_manifest.find("\"held_out\":[") != std::string::npos &&
                canonical_manifest.find("\"difficulty_schema_id\":") != std::string::npos &&
                canonical_manifest.find("\"difficulty\":{") != std::string::npos,
                "canonical curriculum manifest omitted ordered encounters or split assignments");
        std::ofstream manifest_artifact("wp21_curriculum_manifest.json", std::ios::binary);
        require(static_cast<bool>(manifest_artifact), "cannot create curriculum manifest artifact");
        manifest_artifact << "{\"manifest\":" << canonical_manifest
                          << ",\"reproducibility_fingerprint\":\"" << fingerprint << "\"}\n";
        manifest_artifact.flush();
        require(static_cast<bool>(manifest_artifact), "curriculum manifest artifact write failed");
        auto reordered = manifest;
        std::swap(reordered.ordered_encounters[0], reordered.ordered_encounters[1]);
        require_invalid([&] { reordered.validate(); },
                        "reordered curriculum accepted a delayed reference with invalid order");

        auto wrong_delay = manifest;
        wrong_delay.ordered_encounters[5].intervening_encounters = 3;
        require_invalid([&] { wrong_delay.validate(); },
                        "incorrect delayed-revisit distance was accepted");
        auto changed_revisit = manifest;
        changed_revisit.ordered_encounters[5].evidence_fingerprint = "changed-evidence";
        require_invalid([&] { changed_revisit.validate(); },
                        "delayed revisit with changed evidence was accepted");
        auto split_leak = manifest;
        split_leak.ordered_encounters[5].split = Split::HeldOut;
        require_invalid([&] { split_leak.validate(); },
                        "one world assigned to multiple splits was accepted");
        auto duplicate_id = manifest;
        duplicate_id.ordered_encounters[1].encounter_id = "enc-f1-entry";
        require_invalid([&] { duplicate_id.validate(); },
                        "duplicate encounter identity was accepted");
        auto missing_revisit = manifest;
        missing_revisit.ordered_encounters[5].revisit_of.reset();
        require_invalid([&] { missing_revisit.validate(); },
                        "delayed revisit without source identity was accepted");
        auto wrong_dataset_fingerprint = manifest;
        wrong_dataset_fingerprint.dataset_manifest.development.front().world_fingerprint = "tampered-world";
        require_invalid([&] { wrong_dataset_fingerprint.validate(); },
                        "curriculum accepted a world fingerprint outside its frozen dataset manifest");
        auto wrong_difficulty = manifest;
        wrong_difficulty.ordered_encounters[5].difficulty.max_reasoning_depth += 1;
        require_invalid([&] { wrong_difficulty.validate(); },
                        "delayed revisit with altered difficulty vector was accepted");
        auto wrong_dataset_digest = manifest;
        wrong_dataset_digest.dataset_manifest_fingerprint = "tampered-dataset-digest";
        require_invalid([&] { wrong_dataset_digest.validate(); },
                        "curriculum accepted a mismatched dataset manifest fingerprint");
        auto cross_split_world_duplicate = manifest;
        cross_split_world_duplicate.dataset_manifest.held_out.push_back(
            {"duplicate-heldout-world", f1.source_world.fingerprint()});
        cross_split_world_duplicate.dataset_manifest_fingerprint =
            cross_split_world_duplicate.dataset_manifest.fingerprint();
        require_invalid([&] { cross_split_world_duplicate.validate(); },
                        "curriculum accepted identical canonical world content across splits");
        auto unknown_phase = manifest;
        unknown_phase.ordered_encounters[0].phase = static_cast<Phase>(99);
        require_invalid([&] { unknown_phase.validate(); },
                        "curriculum accepted an unknown phase value");
        auto unknown_split = manifest;
        unknown_split.ordered_encounters[0].split = static_cast<Split>(99);
        require_invalid([&] { unknown_split.validate(); },
                        "curriculum accepted an unknown split value");

        // Existing generators/oracles remain the evaluator-side source of truth.
        f1.instance.validate_against(f1.source_world);
        f1.ground_truth.validate_against(f1.instance, f1.source_world);
        f2.instance.validate_against(f2.source_world);
        f2.ground_truth.validate_against(f2.instance, f2.source_world);
        f3_retract.instance.validate_against(f3_retract.source_world);
        f3_retract.ground_truth.validate_against(f3_retract.instance, f3_retract.source_world);
        f4.instance.validate_against(f4.source_world);
        f4.ground_truth.validate_against(f4.instance, f4.source_world);
        const auto f4_oracle = oracle_f4_combined(f4.source_world,
            f4.source_world.entities().front().id, *f4.instance.spec.query_time);
        require(f4_oracle.status == f4.ground_truth.status &&
                f4_oracle.acceptable_witness_sets == f4.ground_truth.acceptable_witness_sets,
                "F4 composition oracle/witness fixture mismatch");

        const std::vector<ScoreObservation> observations{
            {true, true, true, true, 0, 2},
            {false, true, true, false, 1, 3},
            {true, false, false, true, 0, 0}
        };
        const auto summary = summarize(observations);
        require(summary.examples == 3 && summary.returned_witnesses == 5 &&
                summary.false_witnesses == 1, "score summary counts are incorrect");
        require_near(summary.answer_accuracy, 2.0 / 3.0, "answer accuracy denominator is incorrect");
        require_near(summary.witness_accuracy, 2.0 / 3.0, "witness accuracy denominator is incorrect");
        require_near(summary.status_accuracy, 2.0 / 3.0, "status accuracy denominator is incorrect");
        require_near(summary.abstention_accuracy, 2.0 / 3.0, "abstention accuracy denominator is incorrect");
        require_near(summary.false_witness_rate, 1.0 / 5.0, "false-witness denominator is incorrect");
        const auto zero_witness = summarize({{true, true, true, true, 0, 0}});
        require_near(zero_witness.false_witness_rate, 0.0,
                     "zero returned witnesses must have a defined zero false-witness rate");

        const auto delta = retention_delta(observations[0], observations[1]);
        require_near(delta.answer_delta, -1.0, "answer retention delta is incorrect");
        require_near(delta.witness_delta, 0.0, "witness retention delta is incorrect");
        require_near(delta.status_delta, 0.0, "status retention delta is incorrect");
        require_near(delta.abstention_delta, -1.0, "abstention retention delta is incorrect");
        require_invalid([&] { summarize({}); }, "empty score set was accepted");
        require_invalid([&] { summarize({{true, true, true, true, 2, 1}}); },
                        "false witness count greater than returned count was accepted");

        std::cout << "ANA-0.7 WP-21 deterministic curriculum and retention metric fixtures passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
