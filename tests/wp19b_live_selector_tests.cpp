#include "ana_learning_selection.hpp"
#include "ana_task_generators.hpp"
#include "ana_protocol.hpp"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {
void require(bool value,const std::string& message) {
    if(!value) throw std::runtime_error(message);
}
std::string representation_json(const std::vector<double>& values) {
    std::ostringstream out;out.imbue(std::locale::classic());
    out << '[' << std::setprecision(std::numeric_limits<double>::max_digits10);
    for(std::size_t i=0;i<values.size();++i) {
        if(i)out << ',';
        if(!std::isfinite(values[i]))throw std::invalid_argument("test representation is non-finite");
        out << values[i];
    }
    out << ']';return out.str();
}
ana::runtime::DevelopmentalCheckpointManifest parent_manifest() {
    ana::runtime::DevelopmentalCheckpointManifest m;
    m.checkpoint_id="wp19b-live-parent";m.source_revision="wp19b-live-source";
    m.architecture_version="ana-0.6-fixed";m.parameter_version="ana06-fixed-parameter-version";
    m.config_fingerprint="wp19b-live-config";m.condition_id="full_learning_disabled_ana";
    m.experience_ledger_digest=ana::protocol::sha256_hex("wp19b-experience-ledger");
    m.integration_ledger_digest=ana::protocol::sha256_hex("wp19b-integration-ledger");
    m.history_index_digest=ana::protocol::sha256_hex("wp19b-history-index");
    m.hlg_source_revision="wp19b-hlg-source-pin";return m;
}
ana::runtime::CheckpointContinuationMetadata parent_continuation() {
    ana::runtime::CheckpointContinuationMetadata c;
    c.experiment_id="wp19b-live-experiment";c.stream_id="wp19b-live-stream";
    c.next_encounter_sequence=3;c.task_provider_id="wp19b-live-fixture";
    c.generator_version=ana::task::generators::GeneratorVersion;
    c.dataset_manifest_digest=ana::protocol::sha256_hex("wp19b-live-dataset");
    c.split_manifest_digest=ana::protocol::sha256_hex("wp19b-live-splits");
    c.source_revision="wp19b-live-source";c.config_fingerprint="wp19b-live-config";
    c.condition_id="full_learning_disabled_ana";
    c.global_rng_not_applicable_reason="deterministic per-encounter seeds";
    c.encounter_seeds={{1,"wp19b-experience-a",901},{2,"wp19b-experience-b",902}};
    c.scheduler_state_payload="{\"next_encounter_sequence\":3}";
    c.scheduler_state_digest=ana::protocol::sha256_hex(c.scheduler_state_payload);return c;
}
std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> parent_sections() {
    using A=ana::runtime::CheckpointSectionAvailability;
    std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> sections;
    for(const auto& name:ana::runtime::DevelopmentalCheckpointStore::required_sections())
        sections.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{A::Available,"fixture:"+name});
    sections["neural_parameters"].payload="{\"kind\":\"frozen-ana06\",\"weights\":[0.25,-0.5]}";
    sections["optimizer_state"]={A::NotApplicable,"{\"status\":\"NOT_PRESENT_LEARNING_DISABLED\"}"};
    sections["rng_continuation"].payload=parent_continuation().canonical_json();
    return sections;
}
ana::experience::ExecutionProvenance provenance(const ana::task::DatasetManifest& dataset) {
    ana::experience::ExecutionProvenance p;
    p.run_id="wp19b-live-run";p.condition_id="wp19b-development-learning";
    p.source_commit="wp19b-live-source";p.compiler_id="GNU";p.compiler_version="15.2";
    p.cmake_version="4.5";p.build_type="Release";p.platform="linux-x86_64";
    p.task_provider_id="wp19b-live-fixture";p.evaluator_id="isolated-fixture-evaluator";
    p.config_fingerprint="wp19b-live-config";p.dataset_fingerprint=dataset.fingerprint();
    p.architecture_version="ana-0.6-fixed-representation";
    p.parameter_version="ana06-fixed-parameter-version";
    return p;
}
ana::learning::TaskOutputReadout initial_readout() {
    return ana::learning::TaskOutputReadout::abstention_only(
        2,"ana06-fixed-parameter-version","task-output-abstention-bootstrap-v1");
}
ana::curriculum::Encounter make_encounter(const ana::task::TaskInstance& task,
    const ana::world::SyntheticWorld& world,const std::string& encounter_id,std::uint64_t seed) {
    ana::curriculum::Encounter e;
    e.encounter_id=encounter_id;e.phase=ana::curriculum::Phase::FamilyAcquisition;
    e.task_id=task.id;e.world_id=world.id();e.world_fingerprint=world.fingerprint();
    e.family=task.spec.family;e.split=ana::task::Split::Development;e.seed=seed;
    e.task_fingerprint=task.fingerprint();e.evidence_fingerprint=task.permitted_input.fingerprint();
    e.evaluator_fingerprint="isolated-evaluator-fingerprint";
    e.difficulty.max_reasoning_depth=task.spec.max_reasoning_depth;
    e.difficulty.permitted_fact_count=static_cast<std::uint32_t>(task.permitted_input.facts.size());
    e.difficulty.temporal_fact_count=0;e.difficulty.revision_count=0;
    e.difficulty.permitted_evidence_count=static_cast<std::uint32_t>(task.permitted_input.evidence.size());
    return e;
}
ana::history::HistoricalReference make_history(
    const std::string& experience_id,std::uint64_t sequence,const std::string& suffix) {
    ana::history::HistoricalReference h;
    h.schema_version=1;h.kind=ana::history::RecordKind::SoeStateSnapshot;
    h.record_id="wp19b-snapshot-"+suffix;h.stream_id="wp19b-live-stream";
    h.experience_id=experience_id;h.encounter_sequence=sequence;
    h.item_sequence=0;h.cycle_id="wp19b-cycle-"+suffix;h.capture_point="AFTER_CYCLE";
    h.source_commit="wp19b-live-source";h.config_fingerprint="wp19b-live-config";
    h.digest_sha256=ana::protocol::sha256_hex("wp19b-snapshot-payload-"+suffix);
    h.payload_bytes=64;h.access_policy_id="wp19b-history-access-v1";
    h.retention_class="development";h.validate();return h;
}
ana::learning::EncounterExperienceBinding make_binding(
    const ana::curriculum::Manifest& curriculum,const ana::curriculum::Encounter& encounter,
    std::size_t order,const ana::task::TaskInstance& task,
    const ana::experience::LifecycleEvent& committed,const ana::experience::ExecutionProvenance& p,
    const ana::learning::TaskOutputReadout& readout,const ana::neural::NeuralOutput& output,
    const std::string& prediction_id) {
    ana::learning::EncounterExperienceBinding b;
    b.binding_id="binding-"+encounter.encounter_id;
    b.curriculum_manifest_id=curriculum.id;b.curriculum_manifest_fingerprint=curriculum.fingerprint();
    b.encounter_order_index=order;b.encounter_id=encounter.encounter_id;
    b.task_id=task.id;b.world_id=task.world_id;
    b.world_fingerprint=encounter.world_fingerprint;
    b.task_fingerprint=task.fingerprint();b.evidence_fingerprint=task.permitted_input.fingerprint();
    b.split=ana::task::Split::Development;
    b.adapter_fingerprint=curriculum.adapter_fingerprint;
    b.prediction_adapter_id="ANA-WP19B-TaskOutputReadout";
    b.prediction_adapter_version=readout.parameters().version;
    b.decoder_schema_version="WP18A-PredictionData-v1";
    b.configuration_digest=p.config_fingerprint;b.source_revision=p.source_commit;
    b.stream_id=committed.stream_id;b.experience_id=committed.experience_id;
    b.encounter_sequence=committed.encounter_sequence;
    b.prediction_id=prediction_id;b.base_parameter_version=p.parameter_version;
    b.readout_parameter_digest=readout.parameter_digest();
    b.representation_digest=ana::protocol::sha256_hex(representation_json(output.representation));
    b.experience_commit_event_id=committed.event_id;
    b.experience_commit_digest_sha256=committed.digest_sha256;
    b.no_references_required=true;b.no_references_reason="task policy requires no historical or HLG references";
    b.no_references_policy_id="wp19b-no-references-policy";b.no_references_policy_version=1;
    return b;
}
}

int main(int argc,char** argv) {
    try {
        if(argc!=2) throw std::invalid_argument("expected WP-19B selector test directory");
        const std::filesystem::path root(argv[1]);std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);

        const auto generated_a=ana::task::generators::make_f1_relational(901,"wp19b-live-world-a");
        const auto generated_b=ana::task::generators::make_f1_relational(902,"wp19b-live-world-b");
        const auto generated_c=ana::task::generators::make_f1_relational(903,"wp19b-live-world-c");
        const auto generated_validation=ana::task::generators::make_f1_relational(904,"wp19b-validation-world");
        ana::task::DatasetManifest dataset;
        dataset.id="wp19b-live-dataset";dataset.dataset_version="wp19b-live-fixture-v1";
        dataset.development={{generated_a.source_world.id(),generated_a.source_world.fingerprint()},
                             {generated_b.source_world.id(),generated_b.source_world.fingerprint()},
                             {generated_c.source_world.id(),generated_c.source_world.fingerprint()}};
        dataset.validation={{generated_validation.source_world.id(),generated_validation.source_world.fingerprint()}};
        dataset.validate();

        ana::curriculum::Manifest curriculum;
        curriculum.id="wp19b-live-curriculum";curriculum.protocol_id="ANA-07-WP21";
        curriculum.protocol_version="0.3";curriculum.condition_id="wp19b-development-learning";
        curriculum.adapter_fingerprint="wp19b-adapter-fingerprint";
        curriculum.source_revision="wp19b-live-source";
        curriculum.generator_version=ana::task::generators::GeneratorVersion;
        curriculum.dataset_manifest=dataset;
        curriculum.dataset_manifest_fingerprint=dataset.fingerprint();
        curriculum.ordered_encounters={
            make_encounter(generated_a.instance,generated_a.source_world,"curriculum-encounter-a",901),
            make_encounter(generated_b.instance,generated_b.source_world,"curriculum-encounter-b",902),
            make_encounter(generated_c.instance,generated_c.source_world,"curriculum-encounter-c",903)
        };
        curriculum.validate();

        ana::learning::TaskOutputReadout readout=initial_readout();
        ana::learning::LearningSelectorPolicy policy;
        policy.authorised_feedback_policy_ids={"wp19b-authorised-feedback-v1"};
        policy.accepted_feedback_verification_statuses={"verified"};
        policy.validate();

        ana::experience::ExperienceLedger experience(root/"experience.jsonl","wp19b-live-stream");
        ana::history::HistoryIndex history;
        const auto history_a=make_history("wp19b-experience-a",1,"a");
        const auto history_b=make_history("wp19b-experience-b",2,"b");
        history.add(history_a);history.add(history_b);
        const std::vector<ana::hlg::ContextRecord> contexts;
        const std::vector<ana::hlg::TrajectoryRecord> trajectories;
        ana::experience::ExperienceIntegrationLedger integration(
            root/"references.jsonl",experience,history,contexts,trajectories);
        std::vector<ana::learning::CapturedLearningUnit> captured;

        const auto execute=[&](const ana::task::TaskInstance& task,
                               const ana::curriculum::Encounter& encounter,
                               std::size_t order,const std::string& experience_id,
                               const std::string& prediction_id,const std::string& target,
                               const std::vector<double>& representation,bool include_references,
                               bool future_feedback) {
            const auto p=provenance(dataset);
            const auto sequence=experience.begin(experience_id,experience_id+"-received",task,p,"fixture-runner");
            experience.seal_evidence(experience_id+"-sealed","fixture-runner");
            ana::neural::NeuralOutput output{representation,p.parameter_version};
            bool evaluator_called=false;
            experience.execute_prediction_barrier(
                experience_id+"-prediction","wp19b-readout",
                [&](const ana::task::TaskInstance& permitted) {
                    require(permitted.fingerprint()==task.fingerprint(),
                            "prediction adapter received a different permitted task");
                    return readout.predict(output,prediction_id);
                },
                [&](const ana::experience::PredictionData& committed_prediction) {
                    evaluator_called=true;
                    require(committed_prediction.answer_status==ana::task::AnswerStatus::InsufficientEvidence,
                            "abstention bootstrap must not guess a class before Development feedback vocabulary exists");
                    require(committed_prediction.prediction_id==prediction_id,
                            "evaluator barrier observed a different committed prediction");
                    require(experience.events().back().type==ana::experience::EventType::PredictionCommitted,
                            "evaluator ran before PredictionCommitted was durably appended");
                });
            require(evaluator_called,"evaluator barrier was not invoked after prediction commit");

            ana::experience::FeedbackItem feedback;
            feedback.feedback_id=experience_id+"-feedback";
            feedback.source_id="authorised-feedback-source";
            feedback.content_json=target;feedback.available_sequence=sequence+(future_feedback?1:0);
            feedback.verification_status="verified";
            feedback.policy_id="wp19b-authorised-feedback-v1";
            experience.append_feedback(experience_id+"-feedback-event",feedback,true,"feedback-gateway");
            experience.commit_experience(experience_id+"-commit","experience-ledger");
            const auto committed_event=experience.events().back();
            if(include_references) {
                ana::experience::ExperienceReferenceBundle bundle;
                bundle.bundle_id="wp19b-bundle-"+experience_id;
                bundle.experience_id=experience_id;bundle.stream_id="wp19b-live-stream";
                bundle.encounter_sequence=sequence;
                bundle.experience_commit_event_id=committed_event.event_id;
                bundle.experience_commit_digest_sha256=committed_event.digest_sha256;
                bundle.producer_id="wp19b-reference-adapter";bundle.source_revision="wp19b-live-source";
                bundle.bundle_policy_id="wp19b-reference-bundle-policy";
                bundle.soe_references.push_back(experience_id=="wp19b-experience-a"?history_a:history_b);
                integration.commit_references(bundle,experience_id+"-bundle-event","wp19b-reference-adapter");
                ana::experience::ReferenceEligibilityReview reference_review;
                reference_review.review_id="wp19b-reference-review-"+experience_id;
                reference_review.bundle_id=bundle.bundle_id;
                reference_review.integrity=ana::experience::ReferenceIntegrity::Valid;
                reference_review.retrieval=ana::experience::AccessEligibility::Eligible;
                reference_review.learning=ana::experience::AccessEligibility::Deferred;
                reference_review.reason="SOE reference verified; WP-18B learning axis remains non-authorising";
                reference_review.policy_id="wp19b-reference-review-policy";
                integration.review_references(reference_review,experience_id+"-review-event","wp19b-reviewer");
            }
            ana::experience::EligibilityDecision eligibility;
            eligibility.integrity=ana::experience::IntegrityEligibility::Valid;
            eligibility.retrieval=ana::experience::AccessEligibility::Eligible;
            eligibility.learning=ana::experience::AccessEligibility::Eligible;
            eligibility.reason="explicit WP-19B prototype Development eligibility fixture";
            eligibility.policy_id="wp19b-overall-eligibility-v1";
            experience.review_eligibility(experience_id+"-eligibility",eligibility,"eligibility-reviewer");

            const auto committed=experience.events().at(experience.events().size()-2);
            require(committed.type==ana::experience::EventType::ExperienceCommitted,
                    "expected exact WP-18A commit before eligibility review");
            auto binding=make_binding(curriculum,encounter,order,task,committed,p,readout,output,prediction_id);
            if(include_references) {
                binding.no_references_required=false;
                binding.no_references_reason.clear();binding.no_references_policy_id.clear();
                binding.no_references_policy_version=0;
                binding.reference_bundle_id="wp19b-bundle-"+experience_id;
            }
            for(const auto& event:experience.events()) if(event.experience_id==experience_id) {
                switch(event.type) {
                case ana::experience::EventType::Received:
                    binding.received_event_id=event.event_id;binding.received_event_digest=event.digest_sha256;break;
                case ana::experience::EventType::EvidenceSealed:
                    binding.evidence_sealed_event_id=event.event_id;binding.evidence_sealed_event_digest=event.digest_sha256;break;
                case ana::experience::EventType::PredictionCommitted:
                    binding.prediction_event_id=event.event_id;binding.prediction_event_digest=event.digest_sha256;break;
                case ana::experience::EventType::EligibilityReview:
                    binding.eligibility_event_id=event.event_id;binding.eligibility_event_digest=event.digest_sha256;break;
                default: break;
                }
            }
            if(include_references) for(const auto& event:integration.events()) {
                if(event.experience_id!=experience_id)continue;
                if(event.event_type=="REFERENCE_BUNDLE_COMMITTED") {
                    binding.reference_bundle_event_id=event.event_id;
                    binding.reference_bundle_event_digest=event.digest_sha256;
                } else if(event.event_type=="REFERENCE_ELIGIBILITY_REVIEWED") {
                    binding.reference_review_event_id=event.event_id;
                    binding.reference_review_event_digest=event.digest_sha256;
                }
            }
            auto unit=ana::learning::DevelopmentBatchSelector::capture(
                experience,integration,dataset,curriculum,encounter,binding,readout,output,policy);
            if(future_feedback) {
                require(unit.disposition==ana::learning::SelectionDisposition::Deferred,
                        "future-available feedback was not deferred: disposition="+std::to_string(static_cast<int>(unit.disposition))+", reason="+unit.reason);
                require(unit.feedback_event_id==experience_id+"-feedback-event"&&
                        !unit.feedback_event_digest.empty(),
                        "deferred feedback lost exact event provenance");
                captured.push_back(std::move(unit));return;
            }
            require(unit.disposition==ana::learning::SelectionDisposition::CandidateEligible,
                    "live Development encounter was not selected: "+unit.reason);
            require(unit.feedback_event_id==experience_id+"-feedback-event"&&
                    unit.experience_commit_digest==committed.digest_sha256,
                    "selector lost exact feedback/experience event provenance");
            captured.push_back(std::move(unit));
        };

        execute(generated_a.instance,curriculum.ordered_encounters[0],0,
            "wp19b-experience-a","wp19b-prediction-a",
            "{\"schema_version\":1,\"kind\":\"ANA_WP19B_VERIFIED_TARGET\",\"answer_status\":\"resolved\",\"answers\":[{\"slot\":\"person\",\"value\":\"alice\"}],\"closed_world\":false,\"closed_world_evidence_complete\":false}",
            {1.0,0.0},false,false);
        execute(generated_b.instance,curriculum.ordered_encounters[1],1,
            "wp19b-experience-b","wp19b-prediction-b",
            "{\"schema_version\":1,\"kind\":\"ANA_WP19B_VERIFIED_TARGET\",\"answer_status\":\"resolved\",\"answers\":[{\"slot\":\"person\",\"value\":\"bob\"}],\"closed_world\":false,\"closed_world_evidence_complete\":false}",
            {0.0,1.0},true,false);
        execute(generated_c.instance,curriculum.ordered_encounters[2],2,
            "wp19b-experience-c","wp19b-prediction-c",
            "{\"schema_version\":1,\"kind\":\"ANA_WP19B_VERIFIED_TARGET\",\"answer_status\":\"resolved\",\"answers\":[{\"slot\":\"person\",\"value\":\"alice\"}],\"closed_world\":false,\"closed_world_evidence_complete\":false}",
            {0.5,0.5},false,true);

        const auto batch=ana::learning::DevelopmentBatchSelector::select(captured,policy);
        batch.validate();
        require(batch.examples.size()==2&&batch.selected_experience_ids.size()==2,
                "selector did not build the exact two-example Development batch");
        require(batch.label_vocabulary.size()==2&&batch.dispositions.size()==3,
                "selector did not freeze its Development label vocabulary and disposition ledger");
        require(batch.examples[0].target_label!=batch.examples[1].target_label,
                "selector batch does not contain two distinct target labels");
        require(std::any_of(batch.dispositions.begin(),batch.dispositions.end(),[](const auto& item){
                    return item.experience_id=="wp19b-experience-c"&&
                           item.disposition==ana::learning::SelectionDisposition::Deferred;
                }),"future-available feedback was not retained as a deferred disposition");
        require(batch.dataset_manifest_id==dataset.id&&
                batch.dataset_manifest_fingerprint==dataset.fingerprint()&&
                batch.selector_policy_digest==policy.digest()&&
                batch.selector_policy_json==policy.canonical_json(),
                "batch manifest lost the exact DatasetManifest identity");
        require(batch.batch_digest.size()==64&&
                batch.canonical_json().find("wp19b-experience-a")!=std::string::npos,
                "batch manifest is not content-addressed or reconstructable");

        const auto trainable_parameters=ana::learning::DevelopmentBatchSelector::initialize_readout(
            batch,batch.base_parameter_version,"task-output-readout-v1");
        require(trainable_parameters.labels.size()==3&&
                trainable_parameters.labels.back().status==ana::task::AnswerStatus::InsufficientEvidence,
                "Development vocabulary must retain an explicit abstention output class");
        ana::learning::TaskOutputReadout trainable_readout(trainable_parameters);
        const auto update=ana::learning::DevelopmentBatchSelector::train_once(trainable_readout,batch);
        require(update.examples==2&&update.update_steps==1&&
                update.training_batch_digest==batch.batch_digest&&
                update.training_examples_digest_sha256.size()==64&&
                update.before_digest!=update.after_digest&&
                update.after_digest==trainable_readout.parameter_digest(),
                "verified live Development batch did not drive one bounded readout parameter update");

        ana::runtime::DevelopmentalCheckpointStore checkpoint_store(root/"candidate-checkpoints");
        const auto parent=checkpoint_store.commit(parent_manifest(),parent_sections());
        const auto parent_neural=checkpoint_store.read_payload(parent,"neural_parameters");
        ana::learning::ReadoutLabel validation_target;
        validation_target.status=generated_validation.ground_truth.status;
        if(validation_target.status==ana::task::AnswerStatus::Resolved) {
            require(generated_validation.ground_truth.required_answers.size()==1,
                    "frozen Validation oracle must provide one resolved answer");
            validation_target.slot=generated_validation.ground_truth.required_answers.front().slot;
            validation_target.value=generated_validation.ground_truth.required_answers.front().value;
        }
        ana::learning::FrozenValidationManifest validation_manifest;
        validation_manifest.manifest_id="wp19b-frozen-validation-v1";
        validation_manifest.protocol_id="ANA-07-WP19B-PROTOTYPE-01";
        validation_manifest.protocol_version="0.1";
        validation_manifest.dataset_manifest_id=dataset.id;
        validation_manifest.dataset_manifest_fingerprint=dataset.fingerprint();
        validation_manifest.probes.push_back({"validation-probe-1",generated_validation.source_world.id(),
            generated_validation.source_world.fingerprint(),generated_validation.instance.id,
            generated_validation.instance.fingerprint(),generated_validation.instance.permitted_input.fingerprint(),
            {0.5,0.5},validation_target});
        const auto readout_before_validation=trainable_readout.parameter_digest();
        auto invalid_probe_readout=trainable_readout;
        const auto validation_receipt=ana::learning::ReadoutValidationEvaluator::evaluate_once(
            checkpoint_store,trainable_readout,dataset,validation_manifest,parent.checkpoint_id,parent.integrity_sha256,
            "wp19b-live-candidate",batch,update);
        const auto write_evidence=[&](const std::string& name,const std::string& payload) {
            std::ofstream output(root/name,std::ios::binary);
            if(!output)throw std::runtime_error("cannot create WP-19B evidence file: "+name);
            output << payload << '\n';
            if(!output)throw std::runtime_error("cannot write WP-19B evidence file: "+name);
        };
        write_evidence("development_batch_manifest.json",batch.canonical_json());
        write_evidence("readout_update_receipt.json",update.canonical_json());
        write_evidence("validation_manifest.json",validation_manifest.canonical_json());
        write_evidence("validation_receipt.json",validation_receipt.canonical_json());
        require(validation_receipt.probe_count==1&&
                validation_receipt.validation_manifest_digest==validation_manifest.digest()&&
                validation_receipt.readout_parameter_digest==readout_before_validation&&
                trainable_readout.parameter_digest()==readout_before_validation&&
                trainable_readout.update_steps_applied()==1,
                "frozen Validation pass did not produce an evaluator-only receipt without changing parameters");
        bool development_as_validation_rejected=false;
        auto invalid_validation=validation_manifest;
        invalid_validation.probes.front().world_id=generated_a.source_world.id();
        invalid_validation.probes.front().world_fingerprint=generated_a.source_world.fingerprint();
        try {
            (void)ana::learning::ReadoutValidationEvaluator::evaluate_once(
                checkpoint_store,invalid_probe_readout,dataset,invalid_validation,parent.checkpoint_id,parent.integrity_sha256,
                "wp19b-invalid-validation-candidate",batch,update);
        } catch(const std::invalid_argument&) { development_as_validation_rejected=true; }
        require(development_as_validation_rejected,
                "Validation evaluator accepted a Development world as Validation input");
        const auto candidate_receipt=ana::learning::ReadoutCandidateCheckpoint::commit(
            checkpoint_store,parent.checkpoint_id,"wp19b-live-candidate",
            "wp19b-live-candidate-source",trainable_readout,update,batch,validation_receipt);
        candidate_receipt.validate();
        bool second_candidate_rejected=false;
        try {
            (void)ana::learning::ReadoutCandidateCheckpoint::commit(
                checkpoint_store,parent.checkpoint_id,"wp19b-live-candidate-second",
                "wp19b-live-candidate-source-second",trainable_readout,update,batch,validation_receipt);
        } catch(const std::invalid_argument&) { second_candidate_rejected=true; }
        require(second_candidate_rejected,
                "frozen ANA-0.6 parent accepted a second WP-19B candidate child");
        const auto candidate_manifest=checkpoint_store.load_manifest(candidate_receipt.candidate_checkpoint_id);
        const auto candidate_optimizer=checkpoint_store.read_payload(candidate_manifest,"optimizer_state");
        require(candidate_optimizer.find(batch.batch_digest)!=std::string::npos&&
                candidate_optimizer.find("selector_policy_digest")!=std::string::npos,
                "candidate checkpoint did not preserve the exact selection manifest and policy");
        require(checkpoint_store.read_payload(parent,"neural_parameters")==parent_neural,
                "live-batch candidate update mutated frozen parent neural payload");
        ana::learning::ReadoutValidationReceipt restored_validation;
        auto restored=ana::learning::ReadoutCandidateCheckpoint::restore(
            checkpoint_store,parent.checkpoint_id,"wp19b-live-candidate",nullptr,&restored_validation);
        require(restored_validation.digest()==validation_receipt.digest()&&
                candidate_receipt.validation_receipt_digest==validation_receipt.digest(),
                "candidate checkpoint did not preserve the exact frozen Validation receipt");
        require(restored.parameter_digest()==trainable_readout.parameter_digest()&&
                restored.update_steps_applied()==1&&restored.validation_passes_applied()==1,
                "live Development batch candidate did not restore with exact readout digest and exhausted update budget");
        bool restored_update_rejected=false;
        try { (void)ana::learning::DevelopmentBatchSelector::train_once(restored,batch); }
        catch(const std::invalid_argument&) { restored_update_rejected=true; }
        require(restored_update_rejected,
                "restored candidate accepted an unbounded second parameter update");
        bool second_validation_rejected=false;
        try {
            (void)ana::learning::ReadoutValidationEvaluator::evaluate_once(
                checkpoint_store,restored,dataset,validation_manifest,parent.checkpoint_id,parent.integrity_sha256,
                "wp19b-live-candidate",batch,update);
        } catch(const std::invalid_argument&) { second_validation_rejected=true; }
        require(second_validation_rejected,
                "restored candidate accepted a second frozen Validation pass");
        require(ana::learning::ReadoutCandidateCheckpoint::rollback_to_parent(
            checkpoint_store,parent.checkpoint_id,"wp19b-live-candidate")==parent.checkpoint_id&&
            checkpoint_store.active_checkpoint_id().empty(),
            "live-batch candidate rollback changed active checkpoint or failed to select parent");

        auto heldout=curriculum.ordered_encounters.front();
        heldout.split=ana::task::Split::HeldOut;
        auto heldout_binding=captured.front().binding;
        heldout_binding.encounter_order_index=0;
        // A changed host-side split declaration must fail closed against the frozen curriculum.
        heldout_binding.world_id="not-a-development-world";heldout_binding.split=ana::task::Split::HeldOut;
        auto rejected=ana::learning::DevelopmentBatchSelector::capture(
            experience,integration,dataset,curriculum,heldout,heldout_binding,
            readout,ana::neural::NeuralOutput{{1.0,0.0},"ana06-fixed-parameter-version"},policy);
        require(rejected.disposition==ana::learning::SelectionDisposition::Excluded||
                rejected.disposition==ana::learning::SelectionDisposition::Invalid,
                "mismatched/non-Development binding was not rejected");

        std::cout<<"WP19B live selector selected="<<batch.examples.size()
                 <<" dispositions="<<batch.dispositions.size()
                 <<" digest="<<batch.batch_digest<<"\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<error.what()<<'\n';return 1;
    }
}
