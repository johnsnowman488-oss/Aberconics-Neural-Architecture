#include "ana_experience_integration.hpp"
#include "ana_protocol.hpp"
#include "ana_task_generators.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
bool throws(const std::function<void()>& fn) {
    try { fn(); } catch (const std::exception&) { return true; }
    return false;
}
ana::experience::ExecutionProvenance provenance(const std::string& id) {
    ana::experience::ExecutionProvenance p;
    p.run_id = "wp21-lifecycle-run-" + id;
    p.condition_id = "ana06-learning-disabled-fixed";
    p.source_commit = "wp21-lifecycle-source";
    p.compiler_id = "GNU";
    p.compiler_version = "15.2";
    p.cmake_version = "4.5";
    p.build_type = "Release";
    p.platform = "linux-x86_64";
    p.task_provider_id = "ana06-task-generators";
    p.evaluator_id = "ana06-independent-oracle";
    p.config_fingerprint = "wp21-fixed-config";
    p.dataset_fingerprint = "wp21-dataset";
    p.architecture_version = "ana06-frozen";
    p.parameter_version = "semantic-runtime-fixed-v1";
    return p;
}
std::string read_file(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read WP-21 lifecycle journal");
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
}

int main() {
    try {
        using namespace ana::experience;
        using namespace ana::task;
        using namespace ana::task::generators;
        const auto root = std::filesystem::temp_directory_path() / "ana-wp21-experience-lifecycle";
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);

        const std::vector<GeneratedTask> tasks{
            make_f1_relational(2101, "wp21-lifecycle-f1"),
            make_f2_temporal(2102, "wp21-lifecycle-f2"),
            make_f3_revision(2103, "wp21-lifecycle-f3"),
            make_f4_structural_transfer(2104, "wp21-lifecycle-f4-structural")
        };

        const auto experience_path = root / "experience.jsonl";
        const auto integration_path = root / "references.jsonl";
        ExperienceLedger experience(experience_path, "wp21-lifecycle-stream");
        ana::history::HistoryIndex history;
        const std::vector<ana::hlg::ContextRecord> contexts;
        const std::vector<ana::hlg::TrajectoryRecord> trajectories;
        ExperienceIntegrationLedger integration(
            integration_path, experience, history, contexts, trajectories);

        std::vector<std::string> committed_ids;
        std::vector<std::uint64_t> prediction_sequences;
        for (std::size_t i = 0; i < tasks.size(); ++i) {
            const auto& generated = tasks[i];
            generated.instance.validate_against(generated.source_world);
            generated.ground_truth.validate_against(generated.instance, generated.source_world);
            const auto id = "wp21-experience-" + std::to_string(i);
            const auto sequence = experience.begin(
                id, id + "-received", generated.instance, provenance(std::to_string(i)), "wp21-runner");
            experience.seal_evidence(id + "-evidence-sealed", "wp21-runner");

            PredictionData prediction;
            prediction.prediction_id = id + "-prediction";
            prediction.answer_status = AnswerStatus::InsufficientEvidence;
            bool evaluator_called = false;
            experience.execute_prediction_barrier(
                id + "-prediction-event", "ana06-learning-disabled-adapter",
                [&](const TaskInstance& visible_task) {
                    require(visible_task.fingerprint() == generated.instance.fingerprint(),
                            "architecture callback received task data outside the manifest task");
                    return prediction;
                },
                [&](const PredictionData& committed_prediction) {
                    evaluator_called = true;
                    require(committed_prediction.prediction_id == prediction.prediction_id,
                            "evaluator received a different prediction record");
                    require(experience.events().back().type == EventType::PredictionCommitted,
                            "evaluator ran before the prediction event was durably appended");
                    prediction_sequences.push_back(experience.events().back().event_sequence);
                    experience.verify_journal();
                });
            require(evaluator_called, "prediction barrier did not invoke evaluator after commit");

            if (i == 0) {
                FeedbackItem feedback;
                feedback.feedback_id = id + "-feedback";
                feedback.source_id = "wp21-authorised-feedback-source";
                feedback.content_json = "{\"review\":\"verified\"}";
                feedback.available_sequence = sequence;
                feedback.verification_status = "verified";
                feedback.policy_id = "wp21-feedback-policy-v1";
                require(throws([&] {
                    experience.append_feedback(id + "-feedback-event", feedback, false, "wp21-feedback");
                }), "WP-18A accepted feedback without explicit authorisation");
                experience.append_feedback(id + "-feedback-event", feedback, true, "wp21-feedback");
                require(experience.events().back().event_sequence > prediction_sequences.back(),
                        "feedback event sequence did not follow prediction commitment");
            }

            experience.commit_experience(id + "-experience-committed", "wp21-ledger");
            const auto committed = experience.events().back();
            require(committed.type == EventType::ExperienceCommitted,
                    "WP-18A encounter did not reach EXPERIENCE_COMMITTED");

            ExperienceReferenceBundle bundle;
            bundle.bundle_id = id + "-reference-bundle";
            bundle.experience_id = id;
            bundle.stream_id = "wp21-lifecycle-stream";
            bundle.encounter_sequence = sequence;
            bundle.experience_commit_event_id = committed.event_id;
            bundle.experience_commit_digest_sha256 = committed.digest_sha256;
            bundle.producer_id = "wp21-reference-adapter";
            bundle.source_revision = "wp21-lifecycle-source";
            bundle.bundle_policy_id = "wp21-no-reference-fixture-v1";
            bundle.bundle_policy_version = 1;
            bundle.absence_reason = "this fixed-weight lifecycle fixture does not consume WP-16 or WP-17 payload references";
            const auto bundle_event = integration.commit_references(
                bundle, id + "-bundle-committed", "wp21-reference-adapter");
            require(bundle_event.experience_commit_event_id == committed.event_id &&
                    bundle_event.experience_commit_digest_sha256 == committed.digest_sha256,
                    "WP-18B bundle did not bind to exact WP-18A commit");

            ReferenceEligibilityReview reference_review;
            reference_review.review_id = id + "-reference-review";
            reference_review.bundle_id = bundle.bundle_id;
            reference_review.integrity = i == 3 ? ReferenceIntegrity::Incomplete : ReferenceIntegrity::Valid;
            reference_review.retrieval = i == 3 ? AccessEligibility::Deferred : AccessEligibility::Eligible;
            reference_review.learning = AccessEligibility::Deferred;
            reference_review.reason = i == 3
                ? "incomplete reference evidence fixture; fail closed"
                : "no external WP-16/WP-17 references required in this fixture";
            reference_review.policy_id = "wp21-reference-review-policy-v1";
            reference_review.policy_version = 1;
            integration.review_references(reference_review, id + "-reference-reviewed", "wp21-reviewer");

            EligibilityDecision decision;
            decision.integrity = i == 3 ? IntegrityEligibility::Incomplete : IntegrityEligibility::Valid;
            decision.retrieval = i == 3 ? AccessEligibility::Deferred : AccessEligibility::Eligible;
            decision.learning = AccessEligibility::Deferred;
            decision.reason = i == 3
                ? "incomplete reference lineage; no learning eligibility"
                : "engineering baseline only; learning remains deferred";
            decision.policy_id = "wp21-eligibility-policy-v1";
            experience.review_eligibility(id + "-eligibility-reviewed", decision, "wp21-reviewer");
            committed_ids.push_back(id);
        }

        experience.verify_journal();
        integration.verify_journal();
        const auto verified_experience = ExperienceLedger::read_verified_journal(experience_path);
        const auto verified_integration = ExperienceIntegrationLedger::read_verified_journal(integration_path);
        require(verified_experience.size() == experience.events().size(),
                "read-only WP-18A journal verifier lost lifecycle events");
        require(verified_integration.size() == integration.events().size(),
                "read-only WP-18B journal verifier lost integration events");
        require(committed_ids.size() == 4 && prediction_sequences.size() == 4,
                "WP-21 lifecycle fixture did not cover all four task families");
        require(throws([&] { (void)experience.learner_projection(); }),
                "WP-18A historical learner projection unexpectedly became available after review");

        for (const auto& id : committed_ids) {
            bool bundle_committed = false;
            bool reference_reviewed = false;
            for (const auto& event : verified_integration) {
                if (event.experience_id != id) continue;
                bundle_committed = bundle_committed || event.event_type == "REFERENCE_BUNDLE_COMMITTED";
                reference_reviewed = reference_reviewed || event.event_type == "REFERENCE_ELIGIBILITY_REVIEWED";
            }
            require(bundle_committed && reference_reviewed,
                    "WP-21 encounter lacks a complete WP-18B bundle/review association");
        }

        // A bundle committed without its review is a recoverable partial state,
        // but is not a complete learning-unit association.
        const auto interrupted_path = root / "interrupted-experience.jsonl";
        ExperienceLedger interrupted(interrupted_path, "wp21-interrupted-stream");
        interrupted.begin("wp21-interrupted-experience", "interrupted-received",
                          tasks.front().instance, provenance("interrupted"), "wp21-runner");
        interrupted.seal_evidence("interrupted-evidence", "wp21-runner");
        PredictionData interrupted_prediction;
        interrupted_prediction.prediction_id = "interrupted-prediction";
        interrupted_prediction.answer_status = AnswerStatus::InsufficientEvidence;
        interrupted.commit_prediction("interrupted-prediction-event", interrupted_prediction, "architecture");
        interrupted.commit_experience("interrupted-experience-commit", "ledger");
        const auto interrupted_commit = interrupted.events().back();
        ana::history::HistoryIndex interrupted_history;
        ExperienceIntegrationLedger interrupted_integration(
            root / "interrupted-references.jsonl", interrupted, interrupted_history, contexts, trajectories);
        ExperienceReferenceBundle interrupted_bundle;
        interrupted_bundle.bundle_id = "interrupted-bundle";
        interrupted_bundle.experience_id = "wp21-interrupted-experience";
        interrupted_bundle.stream_id = "wp21-interrupted-stream";
        interrupted_bundle.encounter_sequence = 1;
        interrupted_bundle.experience_commit_event_id = interrupted_commit.event_id;
        interrupted_bundle.experience_commit_digest_sha256 = interrupted_commit.digest_sha256;
        interrupted_bundle.producer_id = "wp21-reference-adapter";
        interrupted_bundle.source_revision = "wp21-lifecycle-source";
        interrupted_bundle.bundle_policy_id = "wp21-no-reference-fixture-v1";
        interrupted_bundle.absence_reason = "explicit no-reference fixture";
        interrupted_integration.commit_references(
            interrupted_bundle, "interrupted-bundle-commit", "adapter");
        const auto partial_reference_events =
            ExperienceIntegrationLedger::read_verified_journal(root / "interrupted-references.jsonl");
        require(partial_reference_events.size() == 1 &&
                partial_reference_events.front().event_type == "REFERENCE_BUNDLE_COMMITTED",
                "interrupted bundle fixture did not preserve its unreviewed partial state");
        bool partial_has_review = false;
        for (const auto& event : partial_reference_events)
            partial_has_review = partial_has_review || event.event_type == "REFERENCE_ELIGIBILITY_REVIEWED";
        require(!partial_has_review,
                "unreviewed WP-18B bundle was incorrectly treated as a complete association");

        // A completed WP-18A encounter reviewed before WP-18B association cannot
        // be retroactively integrated; the independent journals fail closed.
        const auto partial_path = root / "partial-experience.jsonl";
        ExperienceLedger partial(partial_path, "wp21-partial-stream");
        const auto& partial_task = tasks.front();
        partial.begin("wp21-partial-experience", "partial-received", partial_task.instance,
                      provenance("partial"), "wp21-runner");
        partial.seal_evidence("partial-evidence", "wp21-runner");
        PredictionData partial_prediction;
        partial_prediction.prediction_id = "partial-prediction";
        partial_prediction.answer_status = AnswerStatus::InsufficientEvidence;
        partial.commit_prediction("partial-prediction-event", partial_prediction, "architecture");
        partial.commit_experience("partial-experience-commit", "ledger");
        EligibilityDecision partial_decision;
        partial_decision.integrity = IntegrityEligibility::Valid;
        partial_decision.retrieval = AccessEligibility::Eligible;
        partial_decision.learning = AccessEligibility::Deferred;
        partial_decision.reason = "premature review fixture";
        partial_decision.policy_id = "wp21-eligibility-policy-v1";
        partial.review_eligibility("partial-eligibility-review", partial_decision, "reviewer");
        ana::history::HistoryIndex partial_history;
        ExperienceIntegrationLedger partial_integration(
            root / "partial-references.jsonl", partial, partial_history, contexts, trajectories);
        ExperienceReferenceBundle partial_bundle;
        // The last WP-18A event is eligibility review; find the immutable commit event.
        const auto commit_it = std::find_if(partial.events().begin(), partial.events().end(),
            [](const LifecycleEvent& event) { return event.type == EventType::ExperienceCommitted; });
        require(commit_it != partial.events().end(), "partial fixture lost experience commit");
        partial_bundle.bundle_id = "partial-bundle";
        partial_bundle.experience_id = "wp21-partial-experience";
        partial_bundle.stream_id = "wp21-partial-stream";
        partial_bundle.encounter_sequence = 1;
        partial_bundle.experience_commit_event_id = commit_it->event_id;
        partial_bundle.experience_commit_digest_sha256 = commit_it->digest_sha256;
        partial_bundle.producer_id = "wp21-reference-adapter";
        partial_bundle.source_revision = "wp21-lifecycle-source";
        partial_bundle.bundle_policy_id = "wp21-no-reference-fixture-v1";
        partial_bundle.absence_reason = "explicit no-reference fixture";
        require(throws([&] {
            partial_integration.commit_references(partial_bundle, "partial-bundle-commit", "adapter");
        }), "WP-18B accepted retroactive bundle after WP-18A eligibility review");

        const auto artifact_path = std::filesystem::current_path() / "wp21_experience_lifecycle_summary.json";
        std::ofstream artifact(artifact_path, std::ios::binary);
        require(static_cast<bool>(artifact), "cannot create WP-21 experience lifecycle artifact");
        artifact << "{\"encounters\":" << committed_ids.size()
                 << ",\"wp18a_events\":" << verified_experience.size()
                 << ",\"wp18b_events\":" << verified_integration.size()
                 << ",\"wp18a_journal_sha256\":\""
                 << ana::protocol::sha256_hex(read_file(experience_path)) << "\""
                 << ",\"wp18b_journal_sha256\":\""
                 << ana::protocol::sha256_hex(read_file(integration_path)) << "\""
                 << ",\"partial_cross_journal_association_rejected\":true,\"unreviewed_bundle_remains_partial\":true,\"historical_projection_api_missing\":true}\n";
        artifact.flush();
        require(static_cast<bool>(artifact), "WP-21 lifecycle artifact write failed");

        std::cout << "ANA-0.7 WP-21 WP-18A/WP-18B lifecycle fixtures passed (4 encounters)\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
