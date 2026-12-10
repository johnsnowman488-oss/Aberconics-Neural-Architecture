#include "ana_experience_integration.hpp"
#include "ana_task_generators.hpp"
#include "ana_protocol.hpp"

#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace {
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
bool throws(const std::function<void()>& fn){try{fn();}catch(const std::exception&){return true;}return false;}
ana::experience::ExecutionProvenance provenance(){
    ana::experience::ExecutionProvenance p;
    p.run_id="wp18b-run";p.condition_id="learning-disabled";
    p.source_commit="wp18b-test-source";p.compiler_id="GNU";p.compiler_version="15.2";
    p.cmake_version="4.5";p.build_type="Release";p.platform="linux-x86_64";
    p.task_provider_id="f1-generator";p.evaluator_id="f1-oracle";
    p.config_fingerprint="config-fp";p.dataset_fingerprint="dataset-fp";
    p.architecture_version="ana-0.7";p.parameter_version="fixed-weights";
    return p;
}
ana::hlg::ContextRecord context_record(const std::string& id,const std::string& decision){
    ana::hlg::ContextRecord c;
    c.id=id;c.world={"world-wp18b",1,"world-fingerprint"};
    c.request_id="request-"+id;c.query_id="query-1";c.stream_id="hlg-world-stream";
    c.schema_id="schema-v1";c.derivation_policy_id="context-policy";
    c.policy_version="1";c.producer_id="hlg-adapter";c.source_revision="ana-source";
    c.hlg_source_pin="relational-grassmannian@2e484b1";c.as_of_sequence=9;
    c.world_time=12;c.content_digest="fnv-reproducibility-digest";
    if(decision=="ACCEPT")c.decision.kind=ana::hlg::ContextDecisionKind::Accept;
    else if(decision=="ABSTAIN")c.decision.kind=ana::hlg::ContextDecisionKind::Abstain;
    else if(decision=="NOVEL")c.decision.kind=ana::hlg::ContextDecisionKind::Novel;
    else if(decision=="AMBIGUOUS")c.decision.kind=ana::hlg::ContextDecisionKind::Ambiguous;
    else if(decision=="CONFLICT")c.decision.kind=ana::hlg::ContextDecisionKind::Conflict;
    else if(decision=="CAPACITY_EXCEEDED")c.decision.kind=ana::hlg::ContextDecisionKind::CapacityExceeded;
    else throw std::invalid_argument("unknown fixture decision");
    c.decision.reason="fixture decision";c.decision.policy_id="context-policy";
    c.decision.policy_version="1";
    if(decision=="ACCEPT"){
        c.lineage_assertion_ids={"fact-1"};c.lineage_revision_ids={"revision-1"};
        ana::hlg::SourceEvidenceRef evidence;
        evidence.world=c.world;evidence.evidence_id="evidence-1";
        evidence.content_digest="evidence-fingerprint";evidence.availability_policy_id="access-v1";
        evidence.access_class="development";c.source_evidence.push_back(evidence);
    }
    return c;
}
ana::hlg::TrajectoryRecord trajectory_record(){
    ana::hlg::TrajectoryRecord t;
    t.id="trajectory-1";t.world={"world-wp18b",1,"world-fingerprint"};
    t.request_id="trajectory-request";t.context_id="context-1";
    t.stream_id="hlg-world-stream";t.schema_id="schema-v1";
    t.derivation_policy_id="trajectory-policy";t.policy_version="1";
    t.producer_id="hlg-adapter";t.source_revision="ana-source";
    t.hlg_source_pin="relational-grassmannian@2e484b1";t.as_of_sequence=9;
    t.content_digest="trajectory-reproducibility-digest";
    t.decision.kind=ana::hlg::ContextDecisionKind::Accept;
    t.decision.reason="fixture trajectory";t.decision.policy_id="trajectory-policy";
    t.decision.policy_version="1";t.lineage_assertion_ids={"fact-1","fact-2"};
    t.lineage_revision_ids={"revision-1"};
    ana::hlg::SourceEvidenceRef evidence;
    evidence.world=t.world;evidence.evidence_id="evidence-1";
    evidence.content_digest="evidence-fingerprint";evidence.availability_policy_id="access-v1";
    evidence.access_class="development";t.source_evidence.push_back(evidence);
    return t;
}
}

int main(){
 try{
    const auto root=std::filesystem::temp_directory_path()/"ana-wp18b-integration-tests";
    std::filesystem::remove_all(root);std::filesystem::create_directories(root);
    const auto generated=ana::task::generators::make_f1_relational(818,"wp18b-world");
    ana::experience::ExperienceLedger experience(root/"experience.jsonl","development-stream");
    experience.begin("experience-1","experience-received",generated.instance,provenance(),"test");
    experience.seal_evidence("experience-evidence","test");
    ana::experience::PredictionData prediction;
    prediction.prediction_id="prediction-1";
    prediction.answer_status=ana::task::AnswerStatus::Resolved;
    prediction.answers={{"answer","entity-1"}};
    experience.commit_prediction("experience-prediction",prediction,"architecture");
    experience.commit_experience("experience-commit","experience-ledger");
    const auto committed=experience.events().back();
    require(committed.type==ana::experience::EventType::ExperienceCommitted,"WP-18A commit missing");

    ana::experience::EncounterSequenceMapping mapping;
    mapping.mapping_id="encounter-to-hlg-v1";mapping.version=1;
    mapping.experience_stream_id="development-stream";mapping.experience_sequence=1;
    mapping.hlg_stream_id="hlg-world-stream";mapping.hlg_as_of_sequence=9;

    ana::history::HistoricalReference history;
    history.schema_version=1;history.kind=ana::history::RecordKind::SoeStateSnapshot;
    history.record_id="snapshot-1";history.stream_id="development-stream";
    history.experience_id="experience-1";history.encounter_sequence=1;
    history.item_sequence=0;history.cycle_id="cycle-1";history.capture_point="AFTER_CYCLE";
    history.source_commit="runtime-commit";history.config_fingerprint="runtime-config";
    history.digest_sha256=ana::protocol::sha256_hex("snapshot-payload");
    history.payload_bytes=64;history.access_policy_id="history-access-v1";
    history.retention_class="development";
    history.validate();

    ana::experience::ExperienceReferenceBundle bundle;
    bundle.bundle_id="bundle-1";bundle.experience_id="experience-1";
    bundle.stream_id="development-stream";bundle.encounter_sequence=1;
    bundle.experience_commit_event_id=committed.event_id;
    bundle.experience_commit_digest_sha256=committed.digest_sha256;
    bundle.producer_id="wp18b-adapter";bundle.source_revision="source-revision";
    bundle.bundle_policy_id="reference-bundle-policy";bundle.bundle_policy_version=1;
    bundle.soe_references.push_back(history);bundle.sequence_mappings.push_back(mapping);
    bundle.hlg_contexts.push_back(ana::experience::make_hlg_context_reference(
        context_record("context-1","ACCEPT"),mapping));
    bundle.hlg_contexts.push_back(ana::experience::make_hlg_context_reference(
        context_record("context-abstain","ABSTAIN"),mapping));
    bundle.hlg_contexts.push_back(ana::experience::make_hlg_context_reference(
        context_record("context-novel","NOVEL"),mapping));
    bundle.hlg_contexts.push_back(ana::experience::make_hlg_context_reference(
        context_record("context-ambiguous","AMBIGUOUS"),mapping));
    bundle.hlg_contexts.push_back(ana::experience::make_hlg_context_reference(
        context_record("context-conflict","CONFLICT"),mapping));
    bundle.hlg_contexts.push_back(ana::experience::make_hlg_context_reference(
        context_record("context-capacity","CAPACITY_EXCEEDED"),mapping));
    bundle.hlg_trajectories.push_back(ana::experience::make_hlg_trajectory_reference(
        trajectory_record(),mapping));
    bundle.validate(committed);
    ana::history::HistoryIndex history_index;
    history_index.add(history);
    const std::vector<ana::hlg::ContextRecord> hlg_contexts={
        context_record("context-1","ACCEPT"),context_record("context-abstain","ABSTAIN"),
        context_record("context-novel","NOVEL"),context_record("context-ambiguous","AMBIGUOUS"),
        context_record("context-conflict","CONFLICT"),context_record("context-capacity","CAPACITY_EXCEEDED")};
    const std::vector<ana::hlg::TrajectoryRecord> hlg_trajectories={trajectory_record()};
    const auto canonical=bundle.canonical_json();
    require(canonical.find("ABSTAIN")!=std::string::npos&&
            canonical.find("ACCEPT")!=std::string::npos&&
            canonical.find("NOVEL")!=std::string::npos&&
            canonical.find("AMBIGUOUS")!=std::string::npos&&
            canonical.find("CONFLICT")!=std::string::npos&&
            canonical.find("CAPACITY_EXCEEDED")!=std::string::npos,
            "one or more HLG decision outcomes were not preserved in the bundle");

    auto wrong_mapping=bundle;
    wrong_mapping.sequence_mappings.front().hlg_as_of_sequence=10;
    require(throws([&]{wrong_mapping.validate(committed);}),
            "mismatched HLG/encounter sequence mapping was accepted");
    auto wrong_history=bundle;
    wrong_history.soe_references.front().experience_id="another-experience";
    require(throws([&]{wrong_history.validate(committed);}),
            "WP-16 reference from another encounter was accepted");
    auto recursive=bundle;
    recursive.soe_references.front().kind=ana::history::RecordKind::ExperienceEvent;
    recursive.soe_references.front().cycle_id.clear();
    recursive.soe_references.front().capture_point.clear();
    recursive.soe_references.front().source_commit.clear();
    recursive.soe_references.front().config_fingerprint.clear();
    recursive.soe_references.front().item_sequence=1;
    require(throws([&]{recursive.validate(committed);}),
            "recursive WP-16 experience-event reference was accepted");

    ana::experience::ReferenceEligibilityReview review;
    review.review_id="reference-review-1";review.bundle_id="bundle-1";
    review.integrity=ana::experience::ReferenceIntegrity::Valid;
    review.retrieval=ana::experience::AccessEligibility::Eligible;
    review.learning=ana::experience::AccessEligibility::Deferred;
    review.reason="all supplied WP-16/WP-17 references verified; learning remains gated";
    review.policy_id="reference-review-policy";review.policy_version=1;

    std::string integration_original;
    {
    ana::experience::ExperienceIntegrationLedger integration(
        root/"references.jsonl",experience,history_index,hlg_contexts,hlg_trajectories);
    auto forged=bundle;
    forged.hlg_contexts.front().content_digest="forged-context-digest";
    require(throws([&]{integration.commit_references(forged,"forged-bundle","integration-adapter");}),
            "forged HLG context digest was not checked against the source record");
    ana::history::HistoryIndex tombstoned_index;
    tombstoned_index.add(history);
    tombstoned_index.tombstone("snapshot-1","retention expired","retention-policy",1);
    ana::experience::ExperienceIntegrationLedger tombstoned_integration(
        root/"tombstoned-references.jsonl",experience,tombstoned_index,hlg_contexts,hlg_trajectories);
    require(throws([&]{tombstoned_integration.commit_references(bundle,"tombstoned-commit","integration-adapter");}),
            "tombstoned WP-16 historical reference was accepted");
    const auto commit=integration.commit_references(bundle,"references-commit","integration-adapter");
    require(commit.event_type=="REFERENCE_BUNDLE_COMMITTED"&&
            commit.experience_commit_digest_sha256==committed.digest_sha256,
            "WP-18B reference bundle did not bind to the committed experience");
    require(throws([&]{integration.commit_references(bundle,"references-duplicate","integration-adapter");}),
            "duplicate reference bundle was accepted");

    require(throws([&]{
        auto forbidden=review;forbidden.learning=ana::experience::AccessEligibility::Eligible;
        forbidden.validate(bundle);
    }),"WP-18B permitted learning eligibility without authorisation");
    auto empty_bundle=bundle;
    empty_bundle.soe_references.clear();empty_bundle.hlg_contexts.clear();
    empty_bundle.hlg_trajectories.clear();empty_bundle.sequence_mappings.clear();
    empty_bundle.absence_reason.clear();
    empty_bundle.validate(committed);
    auto empty_review=review;empty_review.bundle_id=empty_bundle.bundle_id;
    empty_review.integrity=ana::experience::ReferenceIntegrity::Valid;
    empty_review.retrieval=ana::experience::AccessEligibility::Eligible;
    empty_review.learning=ana::experience::AccessEligibility::Deferred;
    require(!throws([&]{empty_review.validate(empty_bundle);}),
            "optional absence of WP-16/WP-17 references was incorrectly treated as invalid");
    integration.review_references(review,"references-review","eligibility-reviewer");
    require(throws([&]{integration.review_references(review,"references-review-duplicate","eligibility-reviewer");}),
            "duplicate reference eligibility review was accepted");

    ana::experience::EligibilityDecision overall;
    overall.integrity=ana::experience::IntegrityEligibility::Valid;
    overall.retrieval=ana::experience::AccessEligibility::Eligible;
    overall.learning=ana::experience::AccessEligibility::Deferred;
    overall.reason="reference integration reviewed; no learning protocol";
    overall.policy_id="overall-eligibility-v1";
    experience.review_eligibility("experience-eligibility",overall,"eligibility-reviewer");

    const auto generated2=ana::task::generators::make_f1_relational(819,"wp18b-world-2");
    experience.begin("experience-2","experience-received-2",generated2.instance,provenance(),"test");
    experience.seal_evidence("experience-evidence-2","test");
    ana::experience::PredictionData prediction2;
    prediction2.prediction_id="prediction-2";
    prediction2.answer_status=ana::task::AnswerStatus::Resolved;
    prediction2.answers={{"answer","entity-2"}};
    experience.commit_prediction("experience-prediction-2",prediction2,"architecture");
    experience.commit_experience("experience-commit-2","experience-ledger");
    const auto committed2=experience.events().back();
    ana::experience::ExperienceReferenceBundle bundle2;
    bundle2.bundle_id="bundle-2";bundle2.experience_id="experience-2";
    bundle2.stream_id="development-stream";bundle2.encounter_sequence=2;
    bundle2.experience_commit_event_id=committed2.event_id;
    bundle2.experience_commit_digest_sha256=committed2.digest_sha256;
    bundle2.producer_id="wp18b-adapter";bundle2.source_revision="source-revision";
    bundle2.bundle_policy_id="reference-bundle-policy";
    require(throws([&]{integration.commit_references(bundle2,"references-commit","integration-adapter");}),
            "duplicate WP-18B event ID was accepted for a distinct bundle");
    integration.commit_references(bundle2,"references-commit-2","integration-adapter");
    auto review2=review;
    review2.review_id="reference-review-2";review2.bundle_id="bundle-2";
    integration.review_references(review2,"references-review-2","eligibility-reviewer");
    experience.review_eligibility("experience-eligibility-2",overall,"eligibility-reviewer");

    integration.verify_journal();
    ana::experience::ExperienceIntegrationLedger::verify_journal_file(root/"references.jsonl");
    require(integration.events().size()==4,"expected two reference commits and two reviews");
    }
    {
        ana::experience::ExperienceIntegrationLedger resumed(
            root/"references.jsonl",experience,history_index,hlg_contexts,hlg_trajectories,
            ana::experience::JournalOpenMode::Resume);
        require(resumed.events().size()==4,
                "WP-18B resume did not restore committed bundle and review event projections");
        require(throws([&]{resumed.commit_references(bundle,"references-duplicate-after-restart","integration-adapter");}),
                "WP-18B resumed bundle identity index did not reject a duplicate bundle");
        require(throws([&]{resumed.review_references(review,"review-duplicate-after-restart","eligibility-reviewer");}),
                "WP-18B resumed review projection did not reject a duplicate review");
        const auto generated3=ana::task::generators::make_f1_relational(820,"wp18b-world-3");
        experience.begin("experience-3","experience-received-3",generated3.instance,provenance(),"test");
        experience.seal_evidence("experience-evidence-3","test");
        ana::experience::PredictionData prediction3;
        prediction3.prediction_id="prediction-3";
        prediction3.answer_status=ana::task::AnswerStatus::Resolved;
        prediction3.answers={{"answer","entity-3"}};
        experience.commit_prediction("experience-prediction-3",prediction3,"architecture");
        experience.commit_experience("experience-commit-3","experience-ledger");
        const auto committed3=experience.events().back();
        ana::experience::ExperienceReferenceBundle bundle3;
        bundle3.bundle_id="bundle-3";bundle3.experience_id="experience-3";
        bundle3.stream_id="development-stream";bundle3.encounter_sequence=3;
        bundle3.experience_commit_event_id=committed3.event_id;
        bundle3.experience_commit_digest_sha256=committed3.digest_sha256;
        bundle3.producer_id="wp18b-adapter";bundle3.source_revision="source-revision";
        bundle3.bundle_policy_id="reference-bundle-policy";
        const auto event3=resumed.commit_references(bundle3,"references-commit-3","integration-adapter");
        require(event3.event_sequence==5&&event3.previous_event_id=="references-review-2",
                "WP-18B append after restart did not continue the journal event chain");
        auto review3=review;
        review3.review_id="reference-review-3";review3.bundle_id="bundle-3";
        resumed.review_references(review3,"references-review-3","eligibility-reviewer");
        require(resumed.events().size()==6,
                "WP-18B append-after-restart did not update bundle/review projections");
        ana::experience::EligibilityDecision overall3;
        overall3.integrity=ana::experience::IntegrityEligibility::Valid;
        overall3.retrieval=ana::experience::AccessEligibility::Eligible;
        overall3.learning=ana::experience::AccessEligibility::Deferred;
        overall3.reason="WP-18B restored and extended; learning remains gated";
        overall3.policy_id="overall-eligibility-v1";
        experience.review_eligibility("experience-eligibility-3",overall3,"eligibility-reviewer");
        resumed.verify_journal();
    }

    // A crash after the immutable bundle commit but before its review is recoverable:
    // Resume reconstructs the pending bundle and permits only its matching review.
    const auto generated4=ana::task::generators::make_f1_relational(821,"wp18b-world-4");
    experience.begin("experience-4","experience-received-4",generated4.instance,provenance(),"test");
    experience.seal_evidence("experience-evidence-4","test");
    ana::experience::PredictionData prediction4;
    prediction4.prediction_id="prediction-4";
    prediction4.answer_status=ana::task::AnswerStatus::Resolved;
    prediction4.answers={{"answer","entity-4"}};
    experience.commit_prediction("experience-prediction-4",prediction4,"architecture");
    experience.commit_experience("experience-commit-4","experience-ledger");
    const auto committed4=experience.events().back();
    ana::experience::ExperienceReferenceBundle bundle4;
    bundle4.bundle_id="bundle-4";bundle4.experience_id="experience-4";
    bundle4.stream_id="development-stream";bundle4.encounter_sequence=4;
    bundle4.experience_commit_event_id=committed4.event_id;
    bundle4.experience_commit_digest_sha256=committed4.digest_sha256;
    bundle4.producer_id="wp18b-adapter";bundle4.source_revision="source-revision";
    bundle4.bundle_policy_id="reference-bundle-policy";
    bundle4.absence_reason="fixture intentionally omits optional historical and HLG references";
    {
        ana::experience::ExperienceIntegrationLedger partial(
            root/"partial-references.jsonl",experience,history_index,hlg_contexts,hlg_trajectories);
        partial.commit_references(bundle4,"partial-bundle-commit","integration-adapter");
        require(throws([&]{
            ana::experience::ExperienceIntegrationLedger competing(
                root/"partial-references.jsonl",experience,history_index,hlg_contexts,hlg_trajectories,
                ana::experience::JournalOpenMode::Resume);
        }),"WP-18B allowed a second writer while the first writer lock was held");
    }
    {
        ana::experience::ExperienceIntegrationLedger partial_resumed(
            root/"partial-references.jsonl",experience,history_index,hlg_contexts,hlg_trajectories,
            ana::experience::JournalOpenMode::Resume);
        require(partial_resumed.events().size()==1,
                "WP-18B restart did not reconstruct the committed-but-unreviewed bundle");
        auto partial_review=review;
        partial_review.review_id="partial-reference-review";
        partial_review.bundle_id="bundle-4";
        partial_resumed.review_references(partial_review,"partial-review-event","eligibility-reviewer");
        require(partial_resumed.events().size()==2,
                "WP-18B restart could not complete the pending review after a partial commit");
        partial_resumed.verify_journal();
    }

    std::ifstream input(root/"references.jsonl",std::ios::binary);
    integration_original.assign((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());
    auto altered=integration_original;
    const auto altered_at=altered.find("context-abstain");
    require(altered_at!=std::string::npos,"test fixture could not find nested HLG payload");
    altered.replace(altered_at,std::string("context-abstain").size(),"context-corrupt");
    {std::ofstream out(root/"altered.jsonl",std::ios::binary);out<<altered;}
    require(throws([&]{ana::experience::ExperienceIntegrationLedger::verify_journal_file(root/"altered.jsonl");}),
            "read-only WP-18B verifier accepted an altered payload");

    auto broken_chain=integration_original;
    const auto chain_at=broken_chain.find("\"previous_event_id\":\"references-commit\"");
    require(chain_at!=std::string::npos,"test fixture could not find reference event chain");
    broken_chain.replace(chain_at,std::string("\"previous_event_id\":\"references-commit\"").size(),
                         "\"previous_event_id\":\"wrong-event\"");
    {std::ofstream out(root/"broken-chain.jsonl",std::ios::binary);out<<broken_chain;}
    require(throws([&]{ana::experience::ExperienceIntegrationLedger::verify_journal_file(root/"broken-chain.jsonl");}),
            "read-only WP-18B verifier accepted a broken event chain");

    const auto verified_events=ana::experience::ExperienceIntegrationLedger::read_verified_journal(root/"references.jsonl");
    auto duplicate_event=verified_events.back();
    duplicate_event.event_id=verified_events.front().event_id;
    duplicate_event.event_sequence=verified_events.size()+1;
    duplicate_event.previous_event_id=verified_events.back().event_id;
    duplicate_event.seal();
    {std::ofstream out(root/"duplicate-event.jsonl",std::ios::binary);
     out<<integration_original<<duplicate_event.canonical_json()<<'\n';}
    require(throws([&]{ana::experience::ExperienceIntegrationLedger::verify_journal_file(root/"duplicate-event.jsonl");}),
            "read-only WP-18B verifier accepted a duplicate event ID");

    {
        std::ofstream tamper(root/"references.jsonl",std::ios::binary|std::ios::app);
        tamper<<"{partial";
    }
    require(throws([&]{ana::experience::ExperienceIntegrationLedger::verify_journal_file(root/"references.jsonl");}),
            "read-only WP-18B verifier accepted a truncated journal");
    std::filesystem::remove_all(root);
    std::cout<<"ANA-0.7 WP-18B experience integration tests passed\n";
    return 0;
 }catch(const std::exception& error){
    std::cerr<<error.what()<<'\n';return 1;
 }
}
