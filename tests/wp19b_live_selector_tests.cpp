#include "ana_learning_selection.hpp"
#include "ana_task_generators.hpp"
#include "ana_protocol.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
void require(bool value,const char* message) {
    if(!value) throw std::runtime_error(message);
}
std::string representation_json(const std::vector<double>& values) {
    std::string out="[";
    for(std::size_t i=0;i<values.size();++i) {
        if(i)out+=",";
        out+=values[i]==1.0?"1":(values[i]==0.0?"0":std::to_string(values[i]));
    }
    return out+"]";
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
        ana::task::DatasetManifest dataset;
        dataset.id="wp19b-live-dataset";dataset.dataset_version="wp19b-live-fixture-v1";
        dataset.development={{generated_a.source_world.id(),generated_a.source_world.fingerprint()},
                             {generated_b.source_world.id(),generated_b.source_world.fingerprint()}};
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
            make_encounter(generated_b.instance,generated_b.source_world,"curriculum-encounter-b",902)
        };
        curriculum.validate();

        ana::learning::TaskOutputReadout readout=initial_readout();
        ana::learning::LearningSelectorPolicy policy;
        policy.authorised_feedback_policy_ids={"wp19b-authorised-feedback-v1"};
        policy.accepted_feedback_verification_statuses={"verified"};
        policy.validate();

        ana::experience::ExperienceLedger experience(root/"experience.jsonl","wp19b-live-stream");
        ana::history::HistoryIndex history;
        const std::vector<ana::hlg::ContextRecord> contexts;
        const std::vector<ana::hlg::TrajectoryRecord> trajectories;
        ana::experience::ExperienceIntegrationLedger integration(
            root/"references.jsonl",experience,history,contexts,trajectories);
        std::vector<ana::learning::CapturedLearningUnit> captured;

        const auto execute=[&](const ana::task::TaskInstance& task,
                               const ana::world::SyntheticWorld& world,
                               const ana::curriculum::Encounter& encounter,
                               std::size_t order,const std::string& experience_id,
                               const std::string& prediction_id,const std::string& target,
                               const std::vector<double>& representation) {
            const auto p=provenance(dataset);
            const auto sequence=experience.begin(experience_id,experience_id+"-received",task,p,"fixture-runner");
            experience.seal_evidence(experience_id+"-sealed","fixture-runner");
            ana::neural::NeuralOutput output{representation,p.parameter_version};
            bool evaluator_called=false;
            const auto prediction=experience.execute_prediction_barrier(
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
            feedback.content_json=target;feedback.available_sequence=sequence;
            feedback.verification_status="verified";
            feedback.policy_id="wp19b-authorised-feedback-v1";
            experience.append_feedback(experience_id+"-feedback-event",feedback,true,"feedback-gateway");
            experience.commit_experience(experience_id+"-commit","experience-ledger");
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
            auto unit=ana::learning::DevelopmentBatchSelector::capture(
                experience,integration,dataset,curriculum,encounter,binding,readout,output,policy);
            require(unit.disposition==ana::learning::SelectionDisposition::CandidateEligible,
                    "live Development encounter was not selected: "+unit.reason);
            require(unit.feedback_event_id==experience_id+"-feedback-event"&&
                    unit.experience_commit_digest==committed.digest_sha256,
                    "selector lost exact feedback/experience event provenance");
            captured.push_back(std::move(unit));
        };

        execute(generated_a.instance,generated_a.source_world,curriculum.ordered_encounters[0],0,
            "wp19b-experience-a","wp19b-prediction-a",
            "{\"schema_version\":1,\"kind\":\"ANA_WP19B_VERIFIED_TARGET\",\"answer_status\":\"resolved\",\"answers\":[{\"slot\":\"person\",\"value\":\"alice\"}],\"closed_world\":false,\"closed_world_evidence_complete\":false}",
            {1.0,0.0});
        execute(generated_b.instance,generated_b.source_world,curriculum.ordered_encounters[1],1,
            "wp19b-experience-b","wp19b-prediction-b",
            "{\"schema_version\":1,\"kind\":\"ANA_WP19B_VERIFIED_TARGET\",\"answer_status\":\"resolved\",\"answers\":[{\"slot\":\"person\",\"value\":\"bob\"}],\"closed_world\":false,\"closed_world_evidence_complete\":false}",
            {0.0,1.0});

        const auto batch=ana::learning::DevelopmentBatchSelector::select(captured,policy);
        batch.validate();
        require(batch.examples.size()==2&&batch.selected_experience_ids.size()==2,
                "selector did not build the exact two-example Development batch");
        require(batch.label_vocabulary.size()==2&&batch.dispositions.size()==2,
                "selector did not freeze its Development label vocabulary and disposition ledger");
        require(batch.examples[0].target_label!=batch.examples[1].target_label,
                "selector batch does not contain two distinct target labels");
        require(batch.dataset_manifest_id==dataset.id&&
                batch.dataset_manifest_fingerprint==dataset.fingerprint(),
                "batch manifest lost the exact DatasetManifest identity");
        require(batch.batch_digest.size()==64&&
                batch.canonical_json().find("wp19b-experience-a")!=std::string::npos,
                "batch manifest is not content-addressed or reconstructable");

        const auto trainable_parameters=ana::learning::DevelopmentBatchSelector::initialize_readout(
            batch,batch.base_parameter_version,"task-output-readout-v1");
        ana::learning::TaskOutputReadout trainable_readout(trainable_parameters);
        const auto update=trainable_readout.train_once(batch.examples);
        require(update.examples==2&&update.update_steps==1&&
                update.before_digest!=update.after_digest&&
                update.after_digest==trainable_readout.parameter_digest(),
                "verified live Development batch did not drive one bounded readout parameter update");

        auto heldout=curriculum.ordered_encounters.front();
        heldout.split=ana::task::Split::HeldOut;
        auto heldout_binding=captured.front().binding;
        heldout_binding.encounter_order_index=0;
        // A changed host-side split declaration must fail closed against the frozen curriculum.
        heldout_binding.world_id="not-a-development-world";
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
