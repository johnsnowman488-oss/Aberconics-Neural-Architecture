#include "ana_learning.hpp"
#include "ana_learning_selection.hpp"
#include "ana_protocol.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool value,const char* message) { if(!value) throw std::runtime_error(message); }
ana::runtime::DevelopmentalCheckpointManifest make_manifest(const std::string& id,const std::string& revision) {
    ana::runtime::DevelopmentalCheckpointManifest m;
    m.checkpoint_id=id; m.source_revision=revision; m.architecture_version="ana-0.6-frozen";
    m.parameter_version="ana06-parameter-version-locked"; m.config_fingerprint="wp19b-config-fingerprint";
    m.condition_id="full_learning_disabled_ana";
    m.experience_ledger_digest=ana::protocol::sha256_hex("experience-ledger");
    m.integration_ledger_digest=ana::protocol::sha256_hex("integration-ledger");
    m.history_index_digest=ana::protocol::sha256_hex("history-index");
    m.hlg_source_revision="hlg-source-pin";
    return m;
}
ana::runtime::CheckpointContinuationMetadata make_continuation(const std::string& revision) {
    ana::runtime::CheckpointContinuationMetadata c;
    c.experiment_id="wp19b-experiment"; c.stream_id="wp19b-stream"; c.next_encounter_sequence=2;
    c.task_provider_id="wp19b-fixture-provider"; c.generator_version="fixture-generator-v1";
    c.dataset_manifest_digest=ana::protocol::sha256_hex("dataset");
    c.split_manifest_digest=ana::protocol::sha256_hex("split");
    c.source_revision=revision; c.config_fingerprint="wp19b-config-fingerprint";
    c.condition_id="full_learning_disabled_ana"; c.global_rng_not_applicable_reason="deterministic per-encounter seeds";
    c.encounter_seeds={{1,"task-one",11}};
    c.scheduler_state_payload="{\"next_encounter_sequence\":2}";
    c.scheduler_state_digest=ana::protocol::sha256_hex(c.scheduler_state_payload);
    return c;
}
std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> parent_sections(
    const std::string& revision,const std::string& neural_payload) {
    using A=ana::runtime::CheckpointSectionAvailability;
    std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> sections;
    for(const auto& name:ana::runtime::DevelopmentalCheckpointStore::required_sections())
        sections.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{A::Available,"fixture:"+name});
    sections["neural_parameters"].payload=neural_payload;
    sections["optimizer_state"]={A::NotApplicable,"{\"status\":\"NOT_PRESENT_LEARNING_DISABLED\"}"};
    sections["rng_continuation"].payload=make_continuation(revision).canonical_json();
    return sections;
}
ana::learning::ReadoutParameters initial_parameters() {
    ana::learning::ReadoutParameters p;
    p.input_dim=2; p.base_parameter_version="ana06-parameter-version-locked";
    p.version="task-output-readout-v1";
    p.labels={{ana::task::AnswerStatus::Resolved,"person","alice"},
              {ana::task::AnswerStatus::Resolved,"person","bob"},
              {ana::task::AnswerStatus::InsufficientEvidence,"",""}};
    p.weights.assign(6,0.0); p.biases.assign(3,0.0);
    return p;
}
}

int main(int argc,char** argv) {
    try {
        if(argc!=2) throw std::invalid_argument("expected checkpoint test directory");
        const std::filesystem::path root(argv[1]); std::filesystem::remove_all(root);
        ana::runtime::DevelopmentalCheckpointStore store(root);
        const std::string revision="wp19b-test-source";
        const std::string neural_payload="{\"kind\":\"frozen-ana06-fixture\",\"weights\":[0.25,-0.5]}";
        const auto parent=store.commit(make_manifest("wp19b-parent",revision),
                                       parent_sections(revision,neural_payload));
        const auto parent_optimizer=store.read_payload(parent,"optimizer_state");
        const auto parent_neural=store.read_payload(parent,"neural_parameters");

        ana::learning::TaskOutputReadout readout(initial_parameters());
        const auto before_digest=readout.parameter_digest();
        const std::vector<ana::learning::ReadoutTrainingExample> examples={
            {{1.0,0.0},0,"experience-1","feedback-event-1",ana::protocol::sha256_hex("feedback-1")},
            {{-1.0,0.0},1,"experience-2","feedback-event-2",ana::protocol::sha256_hex("feedback-2")},
            {{0.8,0.2},0,"experience-3","feedback-event-3",ana::protocol::sha256_hex("feedback-3")},
            {{-0.8,-0.2},1,"experience-4","feedback-event-4",ana::protocol::sha256_hex("feedback-4")}
        };
        ana::task::DatasetManifest validation_dataset;
        validation_dataset.id="wp19b-checkpoint-validation-dataset";
        validation_dataset.dataset_version="wp19b-checkpoint-validation-v1";
        validation_dataset.development={{"development-world-a",ana::protocol::sha256_hex("development-world-a")},
                                        {"development-world-b",ana::protocol::sha256_hex("development-world-b")}};
        validation_dataset.validation={{"validation-world",ana::protocol::sha256_hex("validation-world")}};
        validation_dataset.validate();
        ana::learning::DevelopmentLearningBatch batch;
        batch.selector_policy_id="wp19b-fixture-selector";batch.selector_policy_version=1;
        batch.selector_policy_json="{\"schema_version\":1}";
        batch.selector_policy_digest=ana::protocol::sha256_hex(batch.selector_policy_json);
        batch.curriculum_manifest_id="wp19b-fixture-curriculum";
        batch.curriculum_manifest_fingerprint=ana::protocol::sha256_hex("wp19b-fixture-curriculum");
        batch.dataset_manifest_id=validation_dataset.id;
        batch.dataset_manifest_fingerprint=validation_dataset.fingerprint();
        batch.base_parameter_version="ana06-parameter-version-locked";
        batch.label_vocabulary={readout.parameters().labels[0],readout.parameters().labels[1]};
        for(const auto& example:examples) {
            batch.selected_experience_ids.push_back(example.experience_id);
            batch.examples.push_back(example);
            const auto binding_json="{\"fixture_binding\":\""+example.experience_id+"\"}";
            batch.dispositions.push_back({example.experience_id,ana::protocol::sha256_hex("commit-"+example.experience_id),
                ana::protocol::sha256_hex("duplicate-"+example.experience_id),ana::protocol::sha256_hex(binding_json),
                binding_json,example.feedback_event_id,example.feedback_digest_sha256,
                ana::protocol::sha256_hex("feedback-payload-"+example.experience_id),
                ana::learning::SelectionDisposition::CandidateEligible,"explicit Development fixture"});
        }
        batch.batch_digest=ana::protocol::sha256_hex(batch.canonical_json());
        batch.validate();
        const auto receipt=ana::learning::DevelopmentBatchSelector::train_once(readout,batch);
        require(receipt.update_steps==1&&receipt.examples==4,"readout did not execute exactly one bounded batch step");
        require(receipt.before_digest==before_digest&&receipt.after_digest==readout.parameter_digest(),
                "readout update receipt does not bind the actual parameter change");
        require(receipt.parameter_delta_l2>0.0&&receipt.parameter_delta_l2<=0.001+1e-12,
                "readout parameter delta exceeded the fixed update budget");
        require(receipt.gradient_l2_after_clip<=1.0+1e-12&&receipt.learning_rate==0.001&&
                receipt.gradient_l2_cap==1.0&&receipt.parameter_delta_l2_cap==0.001&&
                receipt.feedback_event_digests_sha256.size()==examples.size()&&
                receipt.training_batch_digest.size()==64,"readout gradient/configuration/provenance receipt failed");

        ana::neural::NeuralOutput neural_output; neural_output.parameter_version="ana06-parameter-version-locked";
        neural_output.representation={1.0,0.0};
        const auto prediction=readout.predict(neural_output,"prediction-after-update");
        prediction.validate();
        require(prediction.answer_status==ana::task::AnswerStatus::Resolved&&prediction.answers.size()==1,
                "trainable readout did not produce WP-18A-compatible PredictionData");
        require(prediction.cited_witness_ids.empty(),"v0.1 readout must not fabricate witness references");

        ana::learning::FrozenValidationManifest validation_manifest;
        validation_manifest.manifest_id="wp19b-checkpoint-frozen-validation";
        validation_manifest.protocol_id="ANA-07-WP19B-PROTOTYPE-01";
        validation_manifest.protocol_version="0.1";
        validation_manifest.dataset_manifest_id=validation_dataset.id;
        validation_manifest.dataset_manifest_fingerprint=validation_dataset.fingerprint();
        validation_manifest.probes.push_back({"validation-probe","validation-world",
            ana::protocol::sha256_hex("validation-world"),"validation-task",
            ana::protocol::sha256_hex("validation-task"),ana::protocol::sha256_hex("validation-evidence"),
            {1.0,0.0},{ana::task::AnswerStatus::Resolved,"person","alice"}});
        const auto validation_receipt=ana::learning::ReadoutValidationEvaluator::evaluate_once(
            store,readout,validation_dataset,validation_manifest,parent.checkpoint_id,parent.integrity_sha256,
            "wp19b-candidate",batch,receipt);
        const auto candidate_receipt=ana::learning::ReadoutCandidateCheckpoint::commit(
            store,parent.checkpoint_id,"wp19b-candidate","wp19b-candidate-source",readout,receipt,batch,validation_receipt);
        candidate_receipt.validate();
        require(store.read_payload(parent,"neural_parameters")==parent_neural&&
                store.read_payload(parent,"optimizer_state")==parent_optimizer,
                "candidate update mutated immutable parent payloads");
        const auto candidate=store.load_manifest("wp19b-candidate");
        require(candidate.parent_checkpoint_id==parent.checkpoint_id&&
                candidate.parameter_version==parent.parameter_version,
                "candidate checkpoint lost parent lineage or changed frozen base parameter version");
        const auto child_payloads=store.restore_payloads(candidate);
        require(child_payloads.at("neural_parameters")==parent_neural,
                "candidate checkpoint changed ANA-0.6 neural parameter bytes");
        const auto optimizer_section=std::find_if(candidate.sections.begin(),candidate.sections.end(),
            [](const auto& s){return s.name=="optimizer_state";});
        require(optimizer_section!=candidate.sections.end()&&
                optimizer_section->availability==ana::runtime::CheckpointSectionAvailability::Available,
                "candidate checkpoint did not persist the actual readout update state");

        ana::learning::CandidateCheckpointReceipt restored_receipt;
        ana::learning::ReadoutValidationReceipt restored_validation;
        const auto restored=ana::learning::ReadoutCandidateCheckpoint::restore(
            store,parent.checkpoint_id,candidate.checkpoint_id,&restored_receipt,&restored_validation);
        require(restored_validation.digest()==validation_receipt.digest()&&
                restored_receipt.validation_receipt_digest==validation_receipt.digest(),
                "candidate checkpoint did not restore the frozen Validation receipt");
        require(restored.parameter_digest()==readout.parameter_digest()&&
                restored.validation_passes_applied()==1&&
                restored_receipt.candidate_manifest_digest==candidate.integrity_sha256,
                "candidate readout did not survive verified checkpoint restore");
        const auto restored_prediction=restored.predict(neural_output,"prediction-restored");
        require(restored_prediction.answer_status==prediction.answer_status&&
                restored_prediction.answers.size()==prediction.answers.size()&&
                restored_prediction.answers.front().slot==prediction.answers.front().slot&&
                restored_prediction.answers.front().value==prediction.answers.front().value,
                "restored readout changed its task-output prediction");

        require(ana::learning::ReadoutCandidateCheckpoint::rollback_to_parent(
                    store,parent.checkpoint_id,candidate.checkpoint_id)==parent.checkpoint_id,
                "rollback did not select the verified parent checkpoint");
        require(store.active_checkpoint_id().empty(),
                "WP-19B candidate integration must never change the active checkpoint pointer");

        bool oversized_rejected=false;
        auto oversized=examples;
        while(oversized.size()<=ana::learning::TaskOutputReadout::MaximumBatchExamples) {
            auto extra=examples.front();
            const auto suffix=std::to_string(oversized.size()+1);
            extra.experience_id="experience-"+suffix;
            extra.feedback_event_id="feedback-event-"+suffix;
            oversized.push_back(std::move(extra));
        }
        try { (void)readout.train_once(oversized); } catch(const std::invalid_argument&) { oversized_rejected=true; }
        require(oversized_rejected,"readout accepted a batch larger than eight examples");
        bool duplicate_rejected=false;
        auto duplicate=examples; duplicate[1].experience_id=duplicate[0].experience_id;
        try { (void)readout.train_once(duplicate); } catch(const std::invalid_argument&) { duplicate_rejected=true; }
        require(duplicate_rejected,"readout accepted duplicate experience identities");
        bool version_rejected=false;
        auto wrong_output=neural_output; wrong_output.parameter_version="mutated-base-version";
        try { (void)readout.predict(wrong_output,"bad-prediction"); } catch(const std::invalid_argument&) { version_rejected=true; }
        require(version_rejected,"readout accepted a representation from a different base parameter version");

        std::cout<<"WP19B_READOUT_UPDATE examples="<<receipt.examples
                 <<" gradient_l2="<<receipt.gradient_l2_before_clip
                 <<" delta_l2="<<receipt.parameter_delta_l2
                 <<" before="<<receipt.before_digest<<" after="<<receipt.after_digest<<"\n";
        std::cout<<"WP19B trainable readout and isolated candidate checkpoint tests passed\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<error.what()<<'\n'; return 1;
    }
}
