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
}

int main() {
    try {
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
