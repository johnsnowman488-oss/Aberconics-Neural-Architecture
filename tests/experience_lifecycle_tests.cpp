#include "ana_experience.hpp"
#include "ana_task_generators.hpp"

#include <filesystem>
#include <functional>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
bool throws(const std::function<void()>& fn){try{fn();}catch(const std::exception&){return true;}return false;}
ana::experience::ExecutionProvenance provenance(const std::string& condition,const std::string& run){
    ana::experience::ExecutionProvenance p;
    p.run_id=run;p.condition_id=condition;p.source_commit="source-commit";
    p.compiler_id="GNU";p.compiler_version="15.2.0";p.cmake_version="4.5.1";
    p.build_type="Release";p.platform="linux-x86_64";p.task_provider_id="f1-generator-v1";p.evaluator_id="f1-oracle-v1";
    p.config_fingerprint="config-fingerprint";p.dataset_fingerprint="dataset-fingerprint";
    p.architecture_version="ana-0.7-dev";p.parameter_version="fixed-weights-v0";
    return p;
}
}
int main(){
 try{
    const auto root=std::filesystem::temp_directory_path()/"ana-wp18a-experience-tests";

    std::filesystem::remove_all(root);std::filesystem::create_directories(root);
    auto generated=ana::task::generators::make_f1_relational(771,"wp18a-test");
    const auto path=root/"stream.jsonl";
    ana::experience::ExperienceLedger ledger(path,"development-stream-A");

    const auto seq1=ledger.begin("experience-A","event-A1",generated.instance,
                                  provenance("condition-A","run-A"),"test-runner");
    require(seq1==1,"first encounter sequence must be one");
    ledger.seal_evidence("event-A2","test-runner");
    ana::experience::PredictionData prediction;
    prediction.prediction_id="prediction-A";prediction.answer_status=ana::task::AnswerStatus::Resolved;
    prediction.answers={{"answer_entity","entity-1"}};
    prediction.cited_witness_ids={"evidence-1"};
    bool evaluator_called=false;
    ledger.execute_prediction_barrier("event-A3","architecture-adapter",
        [&](const ana::task::TaskInstance& visible_task){
            require(visible_task.id==generated.instance.id,"architecture received a different task instance");
            return prediction;
        },
        [&](const ana::experience::PredictionData& committed){
            evaluator_called=true;
            require(committed.prediction_id=="prediction-A","evaluator received a different prediction");
            require(ledger.events().back().type==ana::experience::EventType::PredictionCommitted,
                    "evaluator ran before prediction event was committed");
            ledger.verify_journal();
        });
    require(evaluator_called,"evaluator callback was not invoked after prediction commit");

    const auto projection=ledger.learner_projection().canonical_json();
    require(projection.find("prediction-A")!=std::string::npos,"learner projection omitted committed prediction");
    require(projection.find("GroundTruth")==std::string::npos&&
            projection.find("acceptable_witness_sets")==std::string::npos&&
            projection.find("evaluator_rationale")==std::string::npos&&
            projection.find("generator_seed")==std::string::npos&&
            projection.find("\"split\"")==std::string::npos&&
            projection.find("evaluator_id")==std::string::npos&&
            projection.find("dataset_fingerprint")==std::string::npos&&
            projection.find("compiler_id")==std::string::npos&&
            projection.find("source_commit")==std::string::npos&&
            projection.find("task_provider_id")==std::string::npos,
            "learner projection exposed evaluator/generator/split fields");

    ana::experience::FeedbackItem feedback;
    feedback.feedback_id="feedback-A";feedback.source_id="authorised-source";
    feedback.content_json="{\"verified\":true}";feedback.available_sequence=1;
    feedback.verification_status="verified";feedback.policy_id="explicit-feedback-policy-v1";
    require(throws([&]{ledger.append_feedback("event-A4",feedback,false,"evaluator");}),
            "feedback was accepted without explicit authorisation");
    ledger.append_feedback("event-A4",feedback,true,"feedback-gateway");
    auto altered_feedback=feedback;altered_feedback.feedback_id="feedback-B";altered_feedback.content_json="{\"verified\":false}";
    require(throws([&]{ledger.append_feedback("event-A4",altered_feedback,true,"feedback-gateway");}),
            "same event ID was accepted with altered content");
    ledger.commit_experience("event-A5","ledger");
    require(throws([&]{ledger.append_feedback("event-A7",altered_feedback,true,"feedback-gateway");}),
            "feedback was accepted after experience commit");
    ana::experience::EligibilityDecision eligibility;
    eligibility.integrity=ana::experience::IntegrityEligibility::Valid;
    eligibility.retrieval=ana::experience::AccessEligibility::Eligible;
    eligibility.learning=ana::experience::AccessEligibility::Deferred;
    eligibility.reason="engineering fixture; no learning protocol";
    eligibility.policy_id="eligibility-policy-v1";
    ledger.review_eligibility("event-A6",eligibility,"policy-reviewer");
    ana::experience::CorrectionItem correction;
    correction.correction_id="correction-A";correction.target_event_id="event-A3";
    correction.operation="correct";correction.source_id="later-verified-source";
    correction.reason="post-prediction correction fixture";
    correction.content_json="{\"verified\":true}";correction.policy_id="correction-policy-v1";
    ledger.append_correction("event-A7",correction,"correction-gateway");
    require(ledger.events().back().type==ana::experience::EventType::CorrectionRecorded&&
            ledger.events().back().experience_id=="experience-A"&&
            ledger.events().back().encounter_sequence==1,
            "correction did not append against the original encounter");
    require(throws([&]{ledger.begin("experience-A","event-A-reuse",generated.instance,
                     provenance("condition-X","run-X"),"test-runner");}),
            "duplicate experience identity was accepted");

    const auto seq2=ledger.begin("experience-B","event-B1",generated.instance,
                                  provenance("condition-B","run-B"),"test-runner");
    require(seq2==2,"second encounter sequence must advance within stream");
    ledger.seal_evidence("event-B2","test-runner");
    ana::experience::PredictionData second=prediction;second.prediction_id="prediction-B";
    second.answer_status=ana::task::AnswerStatus::NoMatch;second.answers.clear();
    ledger.commit_prediction("event-B3",second,"architecture-adapter");
    auto reused_feedback=feedback;reused_feedback.available_sequence=2;
    require(throws([&]{ledger.append_feedback("event-B4",reused_feedback,true,"feedback-gateway");}),
            "feedback identity was reused across encounters in one stream");
    ledger.commit_experience("event-B4","ledger");
    ledger.review_eligibility("event-B5",eligibility,"policy-reviewer");
    ledger.verify_journal();
    ana::experience::ExperienceLedger::verify_journal_file(path);

    require(ledger.events().size()==12,"unexpected lifecycle event count");
    require(ledger.events().front().encounter_sequence==1&&
            ledger.events()[6].type==ana::experience::EventType::CorrectionRecorded&&
            ledger.events()[7].encounter_sequence==2,
            "encounter identity/sequence association is incorrect");
    for(std::size_t i=0;i<ledger.events().size();++i){
        require(ledger.events()[i].event_sequence==i+1,"event sequence is not strictly increasing");
        ledger.events()[i].verify();
    }
    auto altered=ledger.events().front();altered.payload_json+="tampered";
    require(throws([&]{altered.verify();}),"modified event payload passed digest verification");
    require(throws([&]{ana::experience::ExperienceLedger duplicate(path,"development-stream-A");}),
            "non-empty journal was silently resumed");

    const auto failed_path=root/"failed.jsonl";
    ana::experience::ExperienceLedger failed(failed_path,"failure-stream");
    failed.begin("failed-experience","failed-event-1",generated.instance,
                 provenance("condition-A","run-failed"),"test-runner");
    require(throws([&]{failed.commit_prediction("failed-event-2",prediction,"architecture-adapter");}),
            "prediction was accepted before evidence sealing");
    failed.seal_evidence("failed-event-2","test-runner");
    bool failed_evaluator_called=false;
    require(throws([&]{failed.execute_prediction_barrier("","architecture-adapter",
        [&](const ana::task::TaskInstance&){return prediction;},
        [&](const ana::experience::PredictionData&){failed_evaluator_called=true;});}),
        "prediction commit failure did not stop the evaluator");
    require(!failed_evaluator_called,"evaluator ran after a failed prediction commit");
    failed.record_failure("failed-event-3",ana::experience::ExecutionStatus::FailedBeforePrediction,
                          "injected prediction commit failure","architecture-adapter");
    require(throws([&]{failed.commit_prediction("failed-event-4",prediction,"architecture-adapter");}),
            "prediction was accepted after terminal pre-prediction failure");
    const auto failed_projection=failed.learner_projection();
    require(!failed_projection.prediction&&
            failed_projection.execution_status==ana::experience::ExecutionStatus::FailedBeforePrediction,
            "failure state was confused with an answer status");
    failed.commit_experience("failed-event-4","ledger");
    failed.review_eligibility("failed-event-5",eligibility,"policy-reviewer");
    failed.verify_journal();

    {
        std::ofstream corrupt(path,std::ios::binary|std::ios::app);corrupt<<"{partial";
    }
    require(throws([&]{ledger.verify_journal();}),"truncated/extra journal content was silently accepted");
    require(throws([&]{ana::experience::ExperienceLedger::verify_journal_file(path);}),
            "read-only verifier accepted a truncated journal");
    // WP-20: a clean process must reconstruct a complete mutable encounter projection,
    // including full provenance and feedback, then append safely to the same journal.
    const auto resume_path=root/"resume.jsonl";
    auto resume_provenance=provenance("resume-condition","resume-run");
    resume_provenance.checkpoint_ref="checkpoint-reference-17";
    {
        ana::experience::ExperienceLedger first(resume_path,"resume-stream");
        require(first.begin("resume-experience-1","resume-event-1",generated.instance,
                            resume_provenance,"test-runner")==1,
                "resumable encounter did not start at sequence one");
        first.seal_evidence("resume-event-2","test-runner");
        auto resume_prediction=prediction;resume_prediction.prediction_id="resume-prediction";
        first.commit_prediction("resume-event-3",resume_prediction,"architecture-adapter");
        auto resume_feedback=feedback;resume_feedback.feedback_id="resume-feedback";
        resume_feedback.available_sequence=1;
        first.append_feedback("resume-event-4",resume_feedback,true,"feedback-gateway");
        require(throws([&]{ana::experience::ExperienceLedger competing(
                    resume_path,"resume-stream",ana::experience::JournalOpenMode::Resume);}),
                "second writer acquired a journal lock while the first writer was alive");
    }
    {
        ana::experience::ExperienceLedger resumed(
            resume_path,"resume-stream",ana::experience::JournalOpenMode::Resume);
        require(resumed.events().size()==4,"WP-18A resume did not restore all prior events");
        const auto projection=resumed.learner_projection();
        require(projection.experience_id=="resume-experience-1"&&
                projection.encounter_sequence==1&&
                projection.execution.architecture_version=="ana-0.7-dev"&&
                projection.execution.parameter_version=="fixed-weights-v0"&&
                projection.execution.checkpoint_ref==std::optional<std::string>("checkpoint-reference-17")&&
                projection.prediction&&projection.prediction->prediction_id=="resume-prediction"&&
                projection.authorised_feedback.size()==1&&
                projection.authorised_feedback.front().feedback_id=="resume-feedback"&&
                projection.execution_status==ana::experience::ExecutionStatus::PredictionCommitted,
                "WP-18A resume did not reconstruct complete mutable learner projection/provenance");
        resumed.commit_experience("resume-event-5","ledger");
        ana::experience::EligibilityDecision resumed_eligibility;
        resumed_eligibility.integrity=ana::experience::IntegrityEligibility::Valid;
        resumed_eligibility.retrieval=ana::experience::AccessEligibility::Eligible;
        resumed_eligibility.learning=ana::experience::AccessEligibility::Deferred;
        resumed_eligibility.reason="resume integration fixture; learning remains gated";
        resumed_eligibility.policy_id="resume-eligibility-v1";
        resumed.review_eligibility("resume-event-6",resumed_eligibility,"policy-reviewer");
        ana::experience::CorrectionItem resumed_correction;
        resumed_correction.correction_id="resume-correction";
        resumed_correction.target_event_id="resume-event-3";
        resumed_correction.operation="correct";
        resumed_correction.source_id="resume-correction-source";
        resumed_correction.reason="verify correction identity index survives restart";
        resumed_correction.content_json="{\"verified\":true}";
        resumed_correction.policy_id="resume-correction-policy";
        resumed.append_correction("resume-event-7",resumed_correction,"correction-gateway");
    }
    {
        ana::experience::ExperienceLedger reopened(
            resume_path,"resume-stream",ana::experience::JournalOpenMode::Resume);
        require(reopened.events().size()==7&&
                reopened.events().back().type==ana::experience::EventType::CorrectionRecorded,
                "WP-18A correction/event projection did not survive a second restart");
        ana::experience::CorrectionItem duplicate_correction;
        duplicate_correction.correction_id="resume-correction";
        duplicate_correction.target_event_id="resume-event-3";
        duplicate_correction.operation="correct";
        duplicate_correction.source_id="resume-correction-source";
        duplicate_correction.reason="duplicate correction identity";
        duplicate_correction.content_json="{\"verified\":true}";
        duplicate_correction.policy_id="resume-correction-policy";
        require(throws([&]{reopened.append_correction("resume-event-8",duplicate_correction,"correction-gateway");}),
                "WP-18A correction identity index was not reconstructed");
        require(reopened.begin("resume-experience-2","resume-event-8",generated.instance,
                               provenance("resume-condition-2","resume-run-2"),"test-runner")==2,
                "WP-18A next encounter sequence was not reconstructed after restart");
    }
    require(throws([&]{ana::experience::ExperienceLedger create_only(resume_path,"resume-stream");}),
            "default CreateNew mode did not reject a non-empty journal after writer lock release");

    std::filesystem::remove_all(root);
    std::cout<<"ANA-0.7 WP-18A experience lifecycle tests passed\n";
    return 0;
 }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
