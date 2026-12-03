#include "ana_task.hpp"

#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace ana::task;
using namespace ana::world;

namespace {
void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
template <typename Function>
void require_invalid(Function&& fn, const char* message) {
    bool rejected = false;
    try { fn(); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, message);
}
EvidenceRecord ev(const std::string& id) {
    return {id, "source-" + id, "fixture provenance", "visible content " + id, "visible-v1"};
}
SyntheticWorld fixture() {
    SyntheticWorld w("world-alpha", 41, "task-fixture-v1");
    w.add_entity({"e-person", "person", "Person"});
    w.add_entity({"e-org", "organisation", "Organisation"});
    w.add_entity({"e-hidden", "project", "Hidden project"});
    w.add_evidence(ev("ev-visible"));
    w.add_evidence(ev("ev-hidden"));
    w.add_fact({"f-visible", "e-person", "works_at", EntityReference{"e-org"},
                "ev-visible", 2, 3, ValidityInterval{2, 8}, std::nullopt});
    w.add_fact({"f-hidden", "e-person", "manages", EntityReference{"e-hidden"},
                "ev-hidden", 4, 5, std::nullopt, std::nullopt});
    w.add_event({"event-visible", "joined", {{"person", EntityReference{"e-person"}}},
                 2, 3, "ev-visible", std::nullopt});
    w.add_event({"event-hidden", "project_created", {{"project", EntityReference{"e-hidden"}}},
                 4, 5, "ev-hidden", std::nullopt});
    w.validate();
    return w;
}
TaskInstance instance_for(const SyntheticWorld& w) {
    TaskSpec spec{"spec-f1", 1, TaskFamily::F1Relational, AnswerPolicy::OpenWorld,
                  "relation_lookup", "Where does the person work?", std::nullopt, 2, "visible-v1"};
    TaskInstance instance;
    instance.id = "task-opaque-01"; instance.world_id = w.id(); instance.spec = spec;
    instance.permitted_evidence_ids = {"ev-visible"};
    instance.permitted_input = make_evidence_packet(w, instance.permitted_evidence_ids);
    return instance;
}
}

int main() {
    try {
        const auto world = fixture();
        const auto task = instance_for(world);
        task.validate_against(world);
        require(task.permitted_input.facts.size() == 1 &&
                task.permitted_input.events.size() == 1 &&
                task.permitted_input.evidence.size() == 1,
                "packet included records outside the evidence allow-list");
        require(task.permitted_input.entities.size() == 2,
                "packet entity closure should include only visible fact/event references");
        require(task.fingerprint() == task.fingerprint(), "task fingerprint is unstable");

        GroundTruth truth;
        truth.task_instance_id = task.id; truth.status = AnswerStatus::Answered;
        truth.required_answers = {{"organisation", "e-org"}};
        truth.acceptable_witness_sets = {{"ev-visible"}};
        truth.evaluator_rationale = "Hand-calculated fixture answer.";
        truth.validate_against(task, world);
        require(truth.fingerprint() == truth.fingerprint(), "ground-truth fingerprint is unstable");

        auto leaked_truth = truth;
        leaked_truth.acceptable_witness_sets = {{"ev-hidden"}};
        require_invalid([&] { leaked_truth.validate_against(task, world); },
                        "ground-truth witness outside permitted evidence was accepted");

        auto leaked_packet = task;
        leaked_packet.permitted_input.facts.push_back(world.facts().back());
        require_invalid([&] { leaked_packet.validate_against(world); },
                        "runtime packet containing hidden fact was accepted");

        auto altered_packet = task;
        altered_packet.permitted_input.evidence.front().observed_content = "tampered";
        require_invalid([&] { altered_packet.validate_against(world); },
                        "altered evidence packet was accepted");

        auto stale_task = task;
        stale_task.permitted_input.world_fingerprint = "stale-world-fingerprint";
        require_invalid([&] { stale_task.validate_against(world); },
                        "task packet from a stale world fingerprint was accepted");

        auto wrong_policy = task;
        wrong_policy.spec.evidence_policy_id = "other-policy";
        require_invalid([&] { wrong_policy.validate_against(world); },
                        "task evidence policy mismatch was accepted");

        GroundTruth no_match;
        no_match.task_instance_id = task.id; no_match.status = AnswerStatus::NoMatch;
        no_match.evaluator_rationale = "No matching assertion in the permitted packet.";
        no_match.validate_against(task, world);
        GroundTruth insufficient;
        insufficient.task_instance_id = task.id; insufficient.status = AnswerStatus::InsufficientEvidence;
        insufficient.evaluator_rationale = "The task policy does not permit enough evidence.";
        insufficient.validate_against(task, world);

        GroundTruth bad_no_match = no_match;
        bad_no_match.required_answers = {{"answer", "unexpected"}};
        require_invalid([&] { bad_no_match.validate_against(task, world); },
                        "no-match status with an answer was accepted");
        GroundTruth bad_answer = truth;
        bad_answer.acceptable_witness_sets.clear();
        require_invalid([&] { bad_answer.validate_against(task, world); },
                        "answered status without a witness was accepted");

        DatasetManifest manifest;
        manifest.id = "dataset-v1"; manifest.dataset_version = "1.0.0";
        manifest.development = {{"world-alpha", world.fingerprint()}};
        manifest.validation = {{"world-beta", "fingerprint-beta"}};
        manifest.held_out = {{"world-gamma", "fingerprint-gamma"}};
        manifest.validate();
        manifest.validate_task(task);
        require(manifest.split_for_world("world-alpha") == Split::Development,
                "development world split lookup failed");
        require(manifest.split_for_world("world-gamma") == Split::HeldOut,
                "held-out world split lookup failed");
        require(manifest.fingerprint() == manifest.fingerprint(), "dataset fingerprint is unstable");

        auto duplicate_split = manifest;
        duplicate_split.held_out.push_back({"world-alpha", world.fingerprint()});
        require_invalid([&] { duplicate_split.validate(); },
                        "world duplicated across dataset splits was accepted");
        auto wrong_manifest = manifest;
        wrong_manifest.held_out.front().world_fingerprint = "changed";
        require_invalid([&] { wrong_manifest.validate_task(task); },
                        "dataset manifest world fingerprint mismatch was accepted");
        require_invalid([&] { manifest.split_for_world("not-registered"); },
                        "unregistered world received a split");

        auto duplicate_allowlist = task;
        duplicate_allowlist.permitted_evidence_ids.push_back("ev-visible");
        require_invalid([&] { duplicate_allowlist.validate_against(world); },
                        "duplicate evidence allow-list entry was accepted");
        require_invalid([&] { make_evidence_packet(world, {"unknown-evidence"}); },
                        "unknown permitted evidence ID was accepted");

        std::cout << "ANA-0.6 task/evidence/ground-truth/dataset contracts passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
