#include "ana_checkpoint.hpp"
#include "ana_protocol.hpp"
#include "ana_temporal.hpp"
#include "ana_relational.hpp"
#include "ana_history.hpp"
#include "ana_experience_integration.hpp"
#include "ana_task_generators.hpp"
#include <cmath>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
std::string current_source_revision() {
 const char* value=std::getenv("ANA_GIT_SHA");
 return value&&*value?std::string(value):"test-source-sha";
}
ana::neural::SemanticAwareResidualMlp make_ana06_semantic_baseline_processor() {
 ana::neural::SemanticAwareResidualMlpParameters p;
 p.numeric.input_dim=4;p.numeric.hidden_dim=3;p.numeric.output_dim=2;
 p.numeric.version="semantic-runtime-fixed-v1";
 p.numeric.w1.assign(12,0.0);p.numeric.b1.assign(3,0.0);
 p.numeric.w2={0.7,-0.2,0.3,-0.4,0.8,0.1};p.numeric.b2={0.0,0.0};
 p.numeric.residual_projection.assign(8,0.0);
 p.semantic_dim=128;p.semantic_version="runtime-sine-weights-v1";
 p.semantic_w1.resize(3*p.semantic_dim);
 for(std::size_t h=0;h<3;++h)
  for(std::size_t i=0;i<p.semantic_dim;++i)
   p.semantic_w1[h*p.semantic_dim+i]=std::sin(static_cast<double>((h+1)*(i+1))*0.017);
 p.semantic_residual_projection.assign(2*p.semantic_dim,0.0);
 return ana::neural::SemanticAwareResidualMlp(std::move(p));
}
ana::neural::ResidualMlpParameters numeric_parameters(){
 ana::neural::ResidualMlpParameters p;p.input_dim=2;p.hidden_dim=2;p.output_dim=2;p.version="wp20-fixed-v1";
 p.w1={0.1,0.2,-0.3,0.4};p.b1={0.01,-0.02};p.w2={0.5,-0.6,0.7,0.8};
 p.b2={0.03,-0.04};p.residual_projection={1,0,0,1};return p;
}
ana::runtime::DevelopmentalCheckpointManifest manifest(const std::string& id){
 ana::runtime::DevelopmentalCheckpointManifest m;m.checkpoint_id=id;m.source_revision=current_source_revision();
 m.architecture_version="ana-0.7-test";m.parameter_version="wp20-fixed-v1";
 m.config_fingerprint="config-sha";m.condition_id="full_learning_disabled_ana";
 m.experience_ledger_digest=ana::protocol::sha256_hex("experience-ledger");
 m.integration_ledger_digest=ana::protocol::sha256_hex("integration-ledger");
 m.history_index_digest=ana::protocol::sha256_hex("history-index");m.hlg_source_revision="hlg-source-pin";return m;
}
ana::runtime::CheckpointContinuationMetadata continuation_fixture() {
 ana::runtime::CheckpointContinuationMetadata c;c.experiment_id="fixture-experiment";c.stream_id="fixture-stream";
 c.next_encounter_sequence=2;c.task_provider_id="fixture-task-provider";c.generator_version="fixture-generator-v1";
 c.dataset_manifest_digest=ana::protocol::sha256_hex("fixture-dataset");
 c.split_manifest_digest=ana::protocol::sha256_hex("fixture-split");
 c.source_revision=current_source_revision();c.config_fingerprint="config-sha";c.condition_id="full_learning_disabled_ana";
 c.global_rng_state_available=false;c.global_rng_not_applicable_reason="per-encounter deterministic task seeds; no process-global RNG in this baseline";
 c.encounter_seeds={{1,"fixture-task-1",17}};
 c.scheduler_state_payload="{\"next_encounter_sequence\":2,\"last_completed_task_id\":\"fixture-task-1\"}";
 c.scheduler_state_digest=ana::protocol::sha256_hex(c.scheduler_state_payload);return c;
}
std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> payloads(bool incomplete=false){
 using A=ana::runtime::CheckpointSectionAvailability;
 std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> p;
 for(const auto& name:ana::runtime::DevelopmentalCheckpointStore::required_sections()){
  const auto availability=(incomplete&&name=="hlg_context_manifest")?A::Unavailable:A::Available;
  p.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{availability,"payload:"+name+":v1"});
 }
 p["rng_continuation"].payload=continuation_fixture().canonical_json();
 p["optimizer_state"].availability=A::NotApplicable;
 p["optimizer_state"].payload="{\"status\":\"NOT_PRESENT_LEARNING_DISABLED\"}";
 return p;
}
std::string read_binary_file(const std::filesystem::path& path) {
 std::ifstream in(path,std::ios::binary);
 if(!in)throw std::runtime_error("cannot read checkpoint test file");
 return std::string(std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>());
}
ana::history::RetrievalRequest wp20_history_request() {
 ana::history::RetrievalRequest r;r.request_id="wp20-history-request";r.stream_id="wp20-experience-stream";
 r.current_experience_id="wp20-current";r.current_sequence=2;r.first_sequence=1;r.last_sequence=1;
 r.query_identity="wp20-exact-history-query";r.allowed_kinds={ana::history::RecordKind::SoeStateSnapshot};
 r.access_policy_id="ANA_WP16_DEFAULT";r.retrieval_policy_id="wp20-checkpoint-tail-v1";
 r.max_candidates=16;r.max_reference_bytes=100000;r.max_work_units=1000;return r;
}
void verify_wp16_history_in_fresh_process(const ana::runtime::DevelopmentalCheckpointManifest& manifest,
 const ana::runtime::DevelopmentalCheckpointStore& checkpoint_store,
 const std::filesystem::path& history_index_path,const std::filesystem::path& snapshot_root,
 const std::filesystem::path& receipt_path,const std::filesystem::path& tail_path) {
 const auto history_bytes=read_binary_file(history_index_path);
 require(ana::protocol::sha256_hex(history_bytes)==manifest.history_index_digest,
         "checkpoint did not bind the exact WP-16 history-index journal digest");
 ana::history::HistoryIndex index(history_index_path);index.verify_journal();
 ana::history::SnapshotStore snapshots(snapshot_root);
 require(index.is_checkpoint_pinned(manifest.checkpoint_id,"wp20-snapshot")&&
         index.resource_stats().checkpoint_pin_count==1,
         "checkpoint did not retain its exact WP-16 snapshot pin after restart");
 const auto request=wp20_history_request();
 const auto policies=ana::history::HistoryAccessPolicyRegistry::ana07_defaults();
 const auto receipt=index.retrieve(request,policies);
 const auto tail=index.make_tail_manifest("wp20-exact-tail",request,receipt);
 require(tail.members.size()==1&&index.is_payload_live(tail.members.front().digest_sha256),
         "checkpoint-pinned SOE payload was not retained in the reopened history index");
 bool tombstone_blocked=false;
 try{index.tombstone("wp20-snapshot","retention expired","wp20-retention-policy",1);}
 catch(const std::invalid_argument&){tombstone_blocked=true;}
 require(tombstone_blocked&&snapshots.collect_garbage(index)==0,
         "checkpoint-pinned WP-16 snapshot was tombstoned or garbage-collected");
 receipt.verify_persisted(receipt_path);tail.verify_persisted(tail_path);
 const auto checkpoint_tail=checkpoint_store.read_payload(manifest,"soe_tail_manifest");
 const auto separator=checkpoint_tail.find('\n');
 require(separator!=std::string::npos&&checkpoint_tail.substr(0,separator)==tail.canonical_json()&&
         checkpoint_tail.substr(separator+1)==receipt.canonical_json(),
         "checkpoint SOE section does not bind the exact retrieval receipt and tail manifest");
 require(tail.members.size()==1&&tail.members.front().kind==ana::history::RecordKind::SoeStateSnapshot,
         "WP-16 exact tail did not retain its selected SOE snapshot reference");
 const auto& member=tail.members.front();
 ana::history::SnapshotReference ref;ref.snapshot_id=member.record_id;ref.stream_id=member.stream_id;
 ref.experience_id=member.experience_id;ref.encounter_sequence=member.encounter_sequence;
 ref.cycle_id=member.cycle_id;ref.capture_point=member.capture_point=="BEFORE_CYCLE"?
  ana::history::CapturePoint::BeforeCycle:ana::history::CapturePoint::AfterCycle;
 ref.source_commit=member.source_commit;ref.config_fingerprint=member.config_fingerprint;
 ref.access_policy_id=member.access_policy_id;ref.digest_sha256=member.digest_sha256;ref.payload_bytes=member.payload_bytes;
 const auto restored=index.read_snapshot(ref,snapshots,"ANA_WP16_DEFAULT",policies);
 require(restored.state.time==12.5&&restored.state.u==std::vector<double>{0.2},
         "clean-process WP-16 exact SOE snapshot payload did not resolve");
}
std::string pack_wp18_journals(const std::string& experience,const std::string& integration) {
 std::string out="ANA-WP18-JOURNAL-BUNDLE-1";
 const auto append_length=[&](std::uint64_t n){for(unsigned i=0;i<8;++i)out.push_back(static_cast<char>((n>>(i*8))&0xff));};
 append_length(experience.size());out+=experience;append_length(integration.size());out+=integration;return out;
}
std::pair<std::string,std::string> unpack_wp18_journals(const std::string& payload) {
 const std::string magic="ANA-WP18-JOURNAL-BUNDLE-1";
 if(payload.compare(0,magic.size(),magic)!=0)throw std::invalid_argument("WP-18 journal bundle magic mismatch");
 std::size_t p=magic.size();
 const auto read_length=[&](){if(payload.size()-p<8)throw std::invalid_argument("truncated WP-18 journal length");
  std::uint64_t n=0;for(unsigned i=0;i<8;++i)n|=static_cast<std::uint64_t>(static_cast<unsigned char>(payload[p++]))<<(i*8);return n;};
 const auto read_string=[&](){const auto n=read_length();if(n>payload.size()-p)throw std::invalid_argument("truncated WP-18 journal bytes");
  const auto value=payload.substr(p,static_cast<std::size_t>(n));p+=static_cast<std::size_t>(n);return value;};
 auto experience=read_string(),integration=read_string();
 if(p!=payload.size())throw std::invalid_argument("trailing WP-18 journal bundle bytes");
 return {std::move(experience),std::move(integration)};
}
void write_binary_file(const std::filesystem::path& path,const std::string& bytes) {
 std::ofstream out(path,std::ios::binary|std::ios::trunc);
 if(!out)throw std::runtime_error("cannot create restored journal file");
 out.write(bytes.data(),static_cast<std::streamsize>(bytes.size()));
 if(!out)throw std::runtime_error("cannot write restored journal file");
}
void verify_wp18_journals_in_fresh_process(const ana::runtime::DevelopmentalCheckpointManifest& manifest,
 const ana::runtime::DevelopmentalCheckpointStore& checkpoint_store,const std::filesystem::path& root) {
 const auto journals=unpack_wp18_journals(checkpoint_store.read_payload(manifest,"experience_lineage"));
 const auto experience_path=root/"restored-wp18a.jsonl",integration_path=root/"restored-wp18b.jsonl";
 write_binary_file(experience_path,journals.first);write_binary_file(integration_path,journals.second);
 const auto lifecycle_events=ana::experience::ExperienceLedger::read_verified_journal(experience_path);
 const auto integration_events=ana::experience::ExperienceIntegrationLedger::read_verified_journal(integration_path);
 ana::experience::ExperienceLedger::verify_journal_file(experience_path);
 ana::experience::ExperienceIntegrationLedger::verify_journal_file(integration_path);
 require(lifecycle_events.size()==5&&
         lifecycle_events.front().type==ana::experience::EventType::Received&&
         lifecycle_events.back().type==ana::experience::EventType::EligibilityReview&&
         lifecycle_events.back().event_id=="wp20-experience-review"&&
         integration_events.size()==2&&
         integration_events.front().event_type=="REFERENCE_BUNDLE_COMMITTED"&&
         integration_events.back().event_type=="REFERENCE_ELIGIBILITY_REVIEWED"&&
         integration_events.back().bundle_id=="wp20-reference-bundle",
         "clean-process typed WP-18 journal reconstruction lost lifecycle/reference events");
 require(ana::protocol::sha256_hex(journals.first)==manifest.experience_ledger_digest&&
         ana::protocol::sha256_hex(journals.second)==manifest.integration_ledger_digest,
         "checkpoint WP-18 journal heads did not match their exact byte digests");
 require(journals.first.find("wp20-experience-commit")!=std::string::npos&&
         journals.first.find("wp20-prediction")!=std::string::npos&&
         journals.second.find("wp20-reference-bundle")!=std::string::npos,
         "clean-process WP-18 journal recovery lost committed experience/reference projections");
}
void verify_runtime_in_fresh_process(const std::filesystem::path& root,
 const std::filesystem::path& history_index_path,const std::filesystem::path& snapshot_root,
 const std::filesystem::path& receipt_path,const std::filesystem::path& tail_path) {
 ana::runtime::DevelopmentalCheckpointStore store(root);
 const auto manifest=store.load_manifest("runtime-capture");
 const auto continuation=ana::runtime::parse_checkpoint_continuation_json(store.read_payload(manifest,"rng_continuation"));
 require(continuation.next_encounter_sequence==2&&continuation.encounter_seeds.size()==1&&
         continuation.encounter_seeds.front().encounter_sequence==1&&
         continuation.encounter_seeds.front().task_id==ana::task::generators::make_f1_relational(772,"wp20-experience").instance.id&&
         continuation.encounter_seeds.front().seed==772&&!continuation.global_rng_state_available&&
         !continuation.global_rng_not_applicable_reason.empty(),
         "clean-process continuation restore lost exact task scheduler/per-encounter RNG metadata");
 auto processor=ana::runtime::parse_neural_processor_checkpoint_json(
  store.read_payload(manifest,"neural_parameters"));
 require(processor->parameter_version().find("semantic-runtime-fixed-v1/semantic-aware-fixed-projection-v1")==0&&
         processor->parameter_version().find("runtime-sine-weights-v1")!=std::string::npos&&
         store.read_payload(manifest,"neural_parameters").find("runtime-sine-weights-v1")!=std::string::npos,
         "checkpoint did not contain the accepted ANA-0.6 semantic-aware fixed-weight processor");
 ana::Config config{1,1,0.01,0.2,ana::Mode::InputDriven};
 ana::Kernel kernel{{2.0},{0.5}};ana::State state{{0.0},{0.0},0.0};
 ana::temporal::SoeTemporalAdapter temporal(config,kernel,state);
 ana::relational::RelationSchema schema;schema.inverses["parent_of"]="child_of";
 ana::relational::Store relations(schema);
 ana::runtime::LearningDisabledOrchestrator orchestrator(temporal,relations,*processor,1);
 const auto expected=ana::runtime::parse_checkpoint_json(store.read_payload(manifest,"soe_runtime"));
 ana::history::HistoryIndex restored_history_index(history_index_path);
 store.restore_learning_disabled(manifest,orchestrator,*processor,restored_history_index,
  {manifest.architecture_version,manifest.config_fingerprint,manifest.condition_id});
 require(temporal.state().time==expected.temporal.state.time&&
         orchestrator.checkpoint().last_processing_time==expected.last_processing_time&&
         orchestrator.checkpoint().last_trace.cycle_id==expected.last_trace.cycle_id&&
         orchestrator.checkpoint().last_trace.semantic_projection==expected.last_trace.semantic_projection&&
         orchestrator.checkpoint().relational.facts.size()==expected.relational.facts.size()&&
         relations.Retrieve().size()==1,
         "separate process failed to restore accepted ANA-0.6 SOE/runtime continuation and model parameters");
 verify_wp16_history_in_fresh_process(manifest,store,history_index_path,snapshot_root,receipt_path,tail_path);
 verify_wp18_journals_in_fresh_process(manifest,store,root);
}
}
int main(int argc,char**argv){try{
 if(argc==7&&std::string(argv[1])=="--restore"){
  verify_runtime_in_fresh_process(argv[2],argv[3],argv[4],argv[5],argv[6]);return 0;}
 if(argc!=2)throw std::runtime_error("test root argument required");
 const auto root=std::filesystem::path(argv[1]);std::filesystem::remove_all(root);
 // Fixed-weight model parameter payloads are exact, canonical and round-trip through the factory.
 ana::neural::ResidualMlp original(numeric_parameters());
 const auto neural_json=original.checkpoint_payload_json();
 auto restored=ana::runtime::parse_neural_processor_checkpoint_json(neural_json);
 ana::neural::NeuralInput input;input.values={0.25,-0.75};
 const auto before=original.process(input),after=restored->process(input);
 require(before.parameter_version==after.parameter_version&&before.representation==after.representation,
         "ResidualMlp parameters did not round-trip exactly");
 ana::neural::SemanticAwareResidualMlpParameters sp;sp.numeric=numeric_parameters();sp.semantic_dim=12;
 sp.semantic_version="semantic-fixed-v1";sp.semantic_w1.assign(24,0.02);
 sp.semantic_residual_projection.assign(24,0.01);
 ana::neural::SemanticAwareResidualMlp semantic(sp);
 auto semantic_restored=ana::runtime::parse_neural_processor_checkpoint_json(semantic.checkpoint_payload_json());
 ana::neural::NeuralInput semantic_input;semantic_input.values={0.25,-0.75};
 semantic_input.semantic_projection.values.assign(12,0.1);
 const auto sb=semantic.process(semantic_input),sa=semantic_restored->process(semantic_input);
 require(sb.parameter_version==sa.parameter_version&&sb.representation==sa.representation,
         "semantic-aware fixed parameters did not round-trip exactly");

 ana::runtime::DevelopmentalCheckpointStore store(root);
 const auto history_index_path=root/"wp16-history-index.bin";
 const auto snapshot_root=root/"wp16-snapshots";
 ana::history::SnapshotStore snapshot_store(snapshot_root);
 ana::Config history_config{1,1,0.01,0.2,ana::Mode::InputDriven};
 ana::Kernel history_kernel{{2.0},{0.5}};
 ana::State history_state{{0.2},{0.01},12.5};
 ana::temporal::Snapshot history_snapshot{history_config,history_kernel,history_state};
 ana::history::SnapshotIdentity snapshot_identity{"wp20-snapshot","wp20-experience-stream","wp20-experience",
  1,"wp20-cycle-1",ana::history::CapturePoint::AfterCycle,"ana-mainline-baseline","wp20-history-config"};
 const auto snapshot_ref=snapshot_store.put(snapshot_identity,history_snapshot);
 ana::history::HistoryIndex history_index(history_index_path);
 history_index.add(ana::history::reference_for_snapshot(snapshot_ref));
 // Pin before publishing the checkpoint manifest; a crash can leak retention but cannot lose data.
 history_index.pin_checkpoint("runtime-capture",{"wp20-snapshot"});
 const auto history_request=wp20_history_request();
 const auto history_policies=ana::history::HistoryAccessPolicyRegistry::ana07_defaults();
 const auto history_receipt=history_index.retrieve(history_request,history_policies);
 const auto history_tail=history_index.make_tail_manifest("wp20-exact-tail",history_request,history_receipt);
 const auto receipt_path=root/"wp16-receipt.json",tail_path=root/"wp16-tail.json";
 history_receipt.persist(receipt_path);history_tail.persist(tail_path);
 const auto history_index_digest=ana::protocol::sha256_hex(read_binary_file(history_index_path));

 const auto generated=ana::task::generators::make_f1_relational(772,"wp20-experience");
 auto runtime_processor=make_ana06_semantic_baseline_processor();
 ana::experience::ExecutionProvenance provenance;
 provenance.run_id="wp20-run";provenance.condition_id="full_learning_disabled_ana";
 provenance.source_commit=current_source_revision();provenance.compiler_id="GNU";provenance.compiler_version="15.2.0";
 provenance.cmake_version="4.5.1";provenance.build_type="Release";provenance.platform="linux-x86_64";
 provenance.task_provider_id="ana-task-generators-f1-relational";provenance.evaluator_id="f1-oracle-v1";
 provenance.config_fingerprint=ana::protocol::sha256_hex("ANA-0.6 semantic-runtime fixed config: dim=1;channels=1;dt=0.01;leak=0.2;mode=InputDriven");provenance.dataset_fingerprint=generated.source_world.fingerprint();
 provenance.architecture_version="ana-0.6-semantic-aware-fixed";provenance.parameter_version=runtime_processor.parameter_version();
 const auto experience_path=root/"wp18a-experience.jsonl",integration_path=root/"wp18b-references.jsonl";
 ana::experience::ExperienceLedger experience(experience_path,"wp20-experience-stream");
 experience.begin("wp20-experience","wp20-experience-received",generated.instance,provenance,"wp20-test");
 experience.seal_evidence("wp20-experience-evidence","wp20-test");
 ana::experience::PredictionData prediction;prediction.prediction_id="wp20-prediction";
 prediction.answer_status=ana::task::AnswerStatus::Resolved;
 prediction.answers={{"answer_entity","entity-1"}};prediction.cited_witness_ids={"evidence-1"};
 experience.commit_prediction("wp20-experience-prediction",prediction,"wp20-architecture");
 experience.commit_experience("wp20-experience-commit","wp20-ledger");
 const auto experience_commit=experience.events().back();
 ana::experience::EligibilityDecision eligibility;eligibility.integrity=ana::experience::IntegrityEligibility::Valid;
 eligibility.retrieval=ana::experience::AccessEligibility::Eligible;
 eligibility.learning=ana::experience::AccessEligibility::Deferred;
 eligibility.reason="checkpoint persistence fixture; learning disabled";
 eligibility.policy_id="wp20-experience-eligibility-v1";
 ana::experience::ExperienceReferenceBundle bundle;bundle.bundle_id="wp20-reference-bundle";
 bundle.experience_id="wp20-experience";bundle.stream_id="wp20-experience-stream";bundle.encounter_sequence=1;
 bundle.experience_commit_event_id=experience_commit.event_id;
 bundle.experience_commit_digest_sha256=experience_commit.digest_sha256;
 bundle.producer_id="wp20-integration-adapter";bundle.source_revision=provenance.source_commit;
 bundle.bundle_policy_id="wp20-reference-policy";bundle.bundle_policy_version=1;
 bundle.soe_references.push_back(ana::history::reference_for_snapshot(snapshot_ref));
 bundle.validate(experience_commit);
 const std::vector<ana::hlg::ContextRecord> no_contexts;
 const std::vector<ana::hlg::TrajectoryRecord> no_trajectories;
 ana::experience::ExperienceIntegrationLedger integration(integration_path,experience,history_index,no_contexts,no_trajectories);
 integration.commit_references(bundle,"wp20-reference-commit","wp20-integration");
 ana::experience::ReferenceEligibilityReview reference_review;reference_review.review_id="wp20-reference-review";
 reference_review.bundle_id=bundle.bundle_id;reference_review.integrity=ana::experience::ReferenceIntegrity::Valid;
 reference_review.retrieval=ana::experience::AccessEligibility::Eligible;
 reference_review.learning=ana::experience::AccessEligibility::Deferred;
 reference_review.reason="WP-16 reference verified; learning remains disabled";
 reference_review.policy_id="wp20-reference-review-policy";
 integration.review_references(reference_review,"wp20-reference-review-event","wp20-reviewer");
 // Preserve the accepted WP-18B-before-WP-18A overall eligibility ordering.
 experience.review_eligibility("wp20-experience-review",eligibility,"wp20-reviewer");
 experience.verify_journal();ana::experience::ExperienceLedger::verify_journal_file(experience_path);
 integration.verify_journal();ana::experience::ExperienceIntegrationLedger::verify_journal_file(integration_path);
 const auto experience_journal=read_binary_file(experience_path),integration_journal=read_binary_file(integration_path);
 const auto experience_digest=ana::protocol::sha256_hex(experience_journal);
 const auto integration_digest=ana::protocol::sha256_hex(integration_journal);
 ana::runtime::CheckpointContinuationMetadata continuation;
 continuation.experiment_id="wp20-run";continuation.stream_id="wp20-experience-stream";
 continuation.next_encounter_sequence=2;continuation.task_provider_id=provenance.task_provider_id;
 continuation.generator_version=ana::task::generators::GeneratorVersion;
 continuation.dataset_manifest_digest=ana::protocol::sha256_hex(provenance.dataset_fingerprint);
 continuation.split_manifest_digest=ana::protocol::sha256_hex("development:wp20-experience:"+provenance.dataset_fingerprint);
 continuation.source_revision=provenance.source_commit;continuation.config_fingerprint=provenance.config_fingerprint;
 continuation.condition_id=provenance.condition_id;continuation.global_rng_state_available=false;
 continuation.global_rng_not_applicable_reason="task generators receive an explicit per-encounter seed; no process-global RNG is used by this learning-disabled run";
 continuation.encounter_seeds={{1,generated.instance.id,772}};
 continuation.scheduler_state_payload="{\"next_encounter_sequence\":2,\"last_completed_experience_id\":\"wp20-experience\",\"last_completed_task_id\":\""+generated.instance.id+"\"}";
 continuation.scheduler_state_digest=ana::protocol::sha256_hex(continuation.scheduler_state_payload);
 auto input_sections=payloads();
 input_sections["neural_parameters"].payload=neural_json;
 auto committed=store.commit(manifest("checkpoint-parent"),input_sections);
 require(committed.restorable(),"complete checkpoint incorrectly marked non-restorable");
 const std::string interrupted_payload="orphan object from interrupted manifest-last publication";
 const auto interrupted_digest=ana::protocol::sha256_hex(interrupted_payload);
 const auto interrupted_path=root/"objects"/interrupted_digest.substr(0,2)/interrupted_digest;
 std::filesystem::create_directories(interrupted_path.parent_path());
 write_binary_file(interrupted_path,interrupted_payload);
 const auto object_temp_path=root/"objects"/"aa"/"interrupted-object.tmp";
 const auto manifest_temp_path=root/"manifests"/"interrupted.json.tmp";
 const auto active_temp_path=root/"active.json.tmp";
 std::filesystem::create_directories(object_temp_path.parent_path());
 std::filesystem::create_directories(manifest_temp_path.parent_path());
 write_binary_file(object_temp_path,"partial object write");
 write_binary_file(manifest_temp_path,"partial manifest write");
 write_binary_file(active_temp_path,"partial active pointer write");
 const auto temporary_files=store.temporary_checkpoint_files();
 require(temporary_files.size()==3&&
         temporary_files[0].relative_path=="active.json.tmp"&&
         temporary_files[1].relative_path=="manifests/interrupted.json.tmp"&&
         temporary_files[2].relative_path=="objects/aa/interrupted-object.tmp"&&
         temporary_files[0].content_sha256==ana::protocol::sha256_hex("partial active pointer write")&&
         temporary_files[1].payload_bytes==std::string("partial manifest write").size()&&
         temporary_files[2].content_sha256==ana::protocol::sha256_hex("partial object write")&&
         store.orphan_payload_object_digests()==std::vector<std::string>{interrupted_digest},
         "checkpoint temporary files were not inventoried separately from committed/orphan objects");
 const auto orphan_objects=store.orphan_payload_object_digests();
 require(orphan_objects==std::vector<std::string>{interrupted_digest},
         "checkpoint storage inventory did not isolate an unreferenced content-verified payload object");
 write_binary_file(interrupted_path,"corrupted orphan object bytes");
 bool corrupt_orphan_rejected=false;
 try{(void)store.orphan_payload_object_digests();}
 catch(const std::runtime_error&){corrupt_orphan_rejected=true;}
 require(corrupt_orphan_rejected,"checkpoint orphan inventory did not fail closed on a content-address mismatch");
 write_binary_file(interrupted_path,interrupted_payload);
 store.verify(committed);
 const auto loaded=store.load_manifest("checkpoint-parent");
 require(loaded.integrity_sha256==committed.integrity_sha256,"manifest did not survive disk round-trip");
 const auto restored_payloads=store.restore_payloads(loaded);
 require(restored_payloads.at("neural_parameters")==neural_json,"neural parameter payload changed");
 require(restored_payloads.at("optimizer_state").find("NOT_PRESENT_LEARNING_DISABLED")!=std::string::npos,
         "learning-disabled optimizer absence was not explicit");
 auto invalid_continuation_sections=payloads();
 auto invalid_continuation_json=invalid_continuation_sections.at("rng_continuation").payload;
 const std::string rng_reason="\"global_rng_not_applicable_reason\":\"per-encounter deterministic task seeds; no process-global RNG in this baseline\"";
 const auto rng_reason_pos=invalid_continuation_json.find(rng_reason);
 require(rng_reason_pos!=std::string::npos,"continuation fixture reason field missing");
 invalid_continuation_json.replace(rng_reason_pos,rng_reason.size(),
  "\"global_rng_not_applicable_reason\":\"\"");
 invalid_continuation_sections["rng_continuation"].payload=invalid_continuation_json;
 bool invalid_continuation_rejected=false;
 try{(void)store.commit(manifest("invalid-continuation"),invalid_continuation_sections);}
 catch(const std::invalid_argument&){invalid_continuation_rejected=true;}
 require(invalid_continuation_rejected,"checkpoint accepted a fabricated/missing global RNG NOT_APPLICABLE reason");
 auto mismatched_continuation_manifest=manifest("mismatched-continuation");
 mismatched_continuation_manifest.source_revision="different-source-sha";
 bool mismatched_continuation_rejected=false;
 try{(void)store.commit(mismatched_continuation_manifest,payloads());}
 catch(const std::invalid_argument&){mismatched_continuation_rejected=true;}
 require(mismatched_continuation_rejected,"checkpoint accepted continuation metadata for a different source revision");
 const auto child=store.fork("checkpoint-parent","checkpoint-child","child-source-sha");
 require(child.parent_checkpoint_id=="checkpoint-parent","fork did not preserve exact parent lineage");
 const auto child_continuation=ana::runtime::parse_checkpoint_continuation_json(
  store.read_payload(child,"rng_continuation"));
 require(child_continuation.source_revision=="child-source-sha"&&
         child_continuation.encounter_seeds==continuation_fixture().encounter_seeds,
         "checkpoint fork did not rebind source revision while preserving exact task continuation");
 require(store.restore_payloads(child).at("neural_parameters")==neural_json,"fork changed checkpoint payload");

 bool duplicate_id=false;try{(void)store.commit(manifest("checkpoint-parent"),input_sections);}
 catch(const std::invalid_argument&){duplicate_id=true;}
 require(duplicate_id,"immutable checkpoint manifest was overwritten");

 auto partial=store.commit(manifest("checkpoint-incomplete"),payloads(true));
 require(!partial.restorable(),"checkpoint with unavailable HLG payload marked restorable");
 bool partial_restore=false;try{(void)store.restore_payloads(partial);}
 catch(const std::invalid_argument&){partial_restore=true;}
 require(partial_restore,"incomplete checkpoint restore was not rejected");

 // Reconciliation is inspection-only: it classifies exact tail/pin mismatches and never releases pins automatically.
 ana::runtime::DevelopmentalCheckpointStore reconciliation_store(root/"reconciliation-checkpoints");
 ana::history::HistoryIndex reconciliation_index(root/"reconciliation-history-index.bin");
 reconciliation_index.add(ana::history::reference_for_snapshot(snapshot_ref));
 auto extra_reference=ana::history::reference_for_snapshot(snapshot_ref);
 extra_reference.record_id="extra-snapshot";
 reconciliation_index.add(extra_reference);
 auto reconciliation_sections=payloads();
 reconciliation_sections["soe_tail_manifest"].payload=history_tail.canonical_json()+"\n"+history_receipt.canonical_json();
 (void)reconciliation_store.commit(manifest("reconciliation-committed"),reconciliation_sections);
 (void)reconciliation_store.commit(manifest("reconciliation-mismatch"),reconciliation_sections);
 (void)reconciliation_store.commit(manifest("reconciliation-unpinned"),reconciliation_sections);
 reconciliation_index.pin_checkpoint("reconciliation-committed",{"wp20-snapshot"});
 reconciliation_index.pin_checkpoint("reconciliation-mismatch",{"extra-snapshot"});
 reconciliation_index.pin_checkpoint("orphan-checkpoint",{"wp20-snapshot"});
 auto pin_reconciliation=ana::runtime::inspect_checkpoint_history_pins(
  reconciliation_store,reconciliation_index);
 require(pin_reconciliation.orphan_pin_checkpoint_ids==std::vector<std::string>{"orphan-checkpoint"}&&
         pin_reconciliation.manifests_without_history_pins==std::vector<std::string>{"reconciliation-unpinned"}&&
         pin_reconciliation.record_set_mismatches.size()==2&&
         pin_reconciliation.record_set_mismatches[0].checkpoint_id=="reconciliation-mismatch"&&
         pin_reconciliation.record_set_mismatches[0].tail_record_ids_without_pins==std::vector<std::string>{"wp20-snapshot"}&&
         pin_reconciliation.record_set_mismatches[0].pinned_record_ids_not_in_tail==std::vector<std::string>{"extra-snapshot"}&&
         pin_reconciliation.record_set_mismatches[1].checkpoint_id=="reconciliation-unpinned"&&
         pin_reconciliation.record_set_mismatches[1].tail_record_ids_without_pins==std::vector<std::string>{"wp20-snapshot"},
         "checkpoint/history reconciliation did not identify exact tail/pin set mismatches");
 reconciliation_store.verify_history_pins(
  reconciliation_store.load_manifest("reconciliation-committed"),reconciliation_index);
 bool mismatch_restore_rejected=false;
 try{reconciliation_store.verify_history_pins(
  reconciliation_store.load_manifest("reconciliation-mismatch"),reconciliation_index);}
 catch(const std::invalid_argument&){mismatch_restore_rejected=true;}
 bool missing_pin_restore_rejected=false;
 try{reconciliation_store.verify_history_pins(
  reconciliation_store.load_manifest("reconciliation-unpinned"),reconciliation_index);}
 catch(const std::invalid_argument&){missing_pin_restore_rejected=true;}
 require(mismatch_restore_rejected&&missing_pin_restore_rejected,
         "checkpoint restore did not fail closed on missing or mismatched WP-16 pins");
 reconciliation_index.release_checkpoint("orphan-checkpoint","wp20-orphan-pin-retirement",
                                          "ana-wp20-checkpoint-retention-v1",1);
 pin_reconciliation=ana::runtime::inspect_checkpoint_history_pins(
  reconciliation_store,reconciliation_index);
 require(pin_reconciliation.orphan_pin_checkpoint_ids.empty()&&
         reconciliation_index.is_checkpoint_pinned("reconciliation-committed","wp20-snapshot"),
         "explicit orphan-pin retirement disturbed the committed checkpoint pin");


 // Active state is a separate atomic pointer; incomplete candidates cannot displace it.
 const auto validation_digest=ana::protocol::sha256_hex("fixture-validation-pass");
 store.activate("checkpoint-parent","decision-activate-parent",validation_digest);
 require(store.active_checkpoint_id()=="checkpoint-parent","approved checkpoint activation pointer was not published");
 bool incomplete_activation=false;
 try{store.activate("checkpoint-incomplete","decision-invalid-candidate",validation_digest);}
 catch(const std::invalid_argument&){incomplete_activation=true;}
 require(incomplete_activation&&store.active_checkpoint_id()=="checkpoint-parent",
         "incomplete candidate changed the previously active checkpoint");
 store.activate("checkpoint-child","decision-activate-child",validation_digest);
 require(store.active_checkpoint_id()=="checkpoint-child","child checkpoint activation failed");
 store.rollback_to("checkpoint-parent","decision-rollback-parent",validation_digest);
 require(store.active_checkpoint_id()=="checkpoint-parent","ancestor rollback did not restore prior active checkpoint");

 auto orphan_child=manifest("orphan-child");orphan_child.parent_checkpoint_id="missing-parent";
 bool missing_parent=false;try{(void)store.commit(orphan_child,payloads());}
 catch(const std::runtime_error&){missing_parent=true;}
 require(missing_parent,"checkpoint with missing parent lineage was committed");
 auto incomplete_child=manifest("incomplete-child");incomplete_child.parent_checkpoint_id="checkpoint-incomplete";
 bool incomplete_parent=false;try{(void)store.commit(incomplete_child,payloads());}
 catch(const std::invalid_argument&){incomplete_parent=true;}
 require(incomplete_parent,"checkpoint forked from an incomplete parent");
 const auto& section=loaded.sections.front();
 const auto object=root/"objects"/section.digest_sha256.substr(0,2)/section.digest_sha256;
 {std::ofstream out(object,std::ios::binary|std::ios::trunc);out<<"tampered";}
 bool corruption=false;try{store.verify(loaded);}catch(const std::invalid_argument&){corruption=true;}
 require(corruption,"corrupted checkpoint payload passed integrity verification");

 // Capture and restore the actual ANA learning-disabled runtime and fixed neural weights.
 ana::Config config{1,1,0.01,0.2,ana::Mode::InputDriven};
 ana::Kernel kernel{{2.0},{0.5}};ana::State state{{0.0},{0.0},0.0};
 ana::temporal::SoeTemporalAdapter temporal(config,kernel,state);
 ana::relational::RelationSchema baseline_schema;baseline_schema.inverses["parent_of"]="child_of";
 ana::relational::Store relations(baseline_schema);
 relations.insert({"f-1","alice","parent_of","bob","ev-1",0.5,0.6,10.0,std::nullopt});
 ana::runtime::LearningDisabledOrchestrator orchestrator(temporal,relations,runtime_processor,1);
 ana::runtime::ExecutionContext baseline_context{"semantic-cycle",{{0.0},1.0,1.0},"semantic-cfg-v1",13};
 ana::runtime::Observation baseline_observation{"semantic-observation","semantic-source",{{0.0},1.0,1.0},{0.25}};
 ana::relational::RetrievalQuery baseline_query;baseline_query.subject="alice";
 orchestrator.process(baseline_context,baseline_observation,baseline_query);
 std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> auxiliary;
 for(const auto& name:{"soe_tail_manifest","hlg_context_manifest","hlg_trajectory_manifest",
                       "experience_lineage","rng_continuation","run_provenance"})
  auxiliary.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{
   ana::runtime::CheckpointSectionAvailability::Available,std::string("{\"fixture\":\"")+name+"\"}"});
 auxiliary["soe_tail_manifest"].payload=history_tail.canonical_json()+"\n"+history_receipt.canonical_json();
 auxiliary["experience_lineage"].payload=pack_wp18_journals(experience_journal,integration_journal);
 auxiliary["rng_continuation"].payload=continuation.canonical_json();
 auxiliary["run_provenance"].payload="{\"schema_version\":1,\"run_id\":\"wp20-run\",\"source_revision\":\""+provenance.source_commit+"\",\"baseline_commit\":\"cf6a83fbeac35a4094efe77445f84b1cf422873b\",\"architecture_design_commit\":\"41c77fd3922aaf107fb2ce2f4fc8f6809c7f7a8d\",\"architecture_version\":\"ana-0.6-semantic-aware-fixed\",\"parameter_version\":\""+runtime_processor.parameter_version()+"\",\"semantic_parameter_version\":\"runtime-sine-weights-v1\",\"config_fingerprint\":\""+provenance.config_fingerprint+"\",\"condition_id\":\"full_learning_disabled_ana\",\"learning_enabled\":false,\"compiler_id\":\"GNU\",\"compiler_version\":\"15.2.0\",\"cmake_version\":\"4.5.1\",\"build_type\":\"Release\",\"platform\":\"linux-x86_64\",\"dataset_manifest_digest\":\""+continuation.dataset_manifest_digest+"\",\"split_manifest_digest\":\""+continuation.split_manifest_digest+"\",\"task_provider_id\":\""+provenance.task_provider_id+"\",\"generator_version\":\""+std::string(ana::task::generators::GeneratorVersion)+"\"}";
 auto captured=ana::runtime::capture_learning_disabled_sections(
  orchestrator.checkpoint(),runtime_processor,auxiliary);
 auto runtime_manifest=manifest("runtime-capture");
 runtime_manifest.architecture_version="ana-0.6-semantic-aware-fixed";
 runtime_manifest.config_fingerprint=provenance.config_fingerprint;
 runtime_manifest.parameter_version=runtime_processor.parameter_version();
 runtime_manifest.history_index_digest=history_index_digest;
 runtime_manifest.experience_ledger_digest=experience_digest;
 runtime_manifest.integration_ledger_digest=integration_digest;
 const auto store_start=std::chrono::steady_clock::now();
 auto runtime_saved=store.commit(runtime_manifest,captured);
 const auto store_elapsed_us=std::chrono::duration_cast<std::chrono::microseconds>(
  std::chrono::steady_clock::now()-store_start).count();
 require(runtime_saved.restorable(),"complete runtime fixture was not restorable");
 const auto restore_start=std::chrono::steady_clock::now();
 const auto restored_runtime_payloads=store.restore_payloads(runtime_saved);
 const auto restore_elapsed_us=std::chrono::duration_cast<std::chrono::microseconds>(
  std::chrono::steady_clock::now()-restore_start).count();
 require(restored_runtime_payloads.size()==ana::runtime::DevelopmentalCheckpointStore::required_sections().size(),
         "resource measurement restore did not return every checkpoint section");
 const auto checkpoint_resources=store.resource_stats(runtime_saved);
 require(checkpoint_resources.section_count==ana::runtime::DevelopmentalCheckpointStore::required_sections().size()&&
         checkpoint_resources.unique_payload_object_count<=checkpoint_resources.section_count&&
         checkpoint_resources.unique_payload_bytes<=checkpoint_resources.logical_payload_bytes&&
         checkpoint_resources.manifest_bytes>0,
         "checkpoint resource byte accounting is inconsistent");
 std::cout<<"WP20_RESOURCE_METRICS logical_payload_bytes="<<checkpoint_resources.logical_payload_bytes
          <<" unique_payload_bytes="<<checkpoint_resources.unique_payload_bytes
          <<" unique_objects="<<checkpoint_resources.unique_payload_object_count
          <<" manifest_bytes="<<checkpoint_resources.manifest_bytes
          <<" store_us="<<store_elapsed_us<<" restore_us="<<restore_elapsed_us<<"\n";
 const auto child_command="\""+std::string(argv[0])+"\" --restore \"" + root.string() + "\" \"" +
  history_index_path.string()+"\" \""+snapshot_root.string()+"\" \""+receipt_path.string()+
  "\" \""+tail_path.string()+"\"";
 const int child_status=std::system(child_command.c_str());
 require(child_status==0,"fresh-process checkpoint restore failed");
 orchestrator.process({"runtime-cycle",{{0.0},1.0,1.0},"runtime-config",17},
                       {"runtime-observation","runtime-source",{{0.0},1.0,1.0},{0.25}});
 require(temporal.state().time>0.0,"runtime fixture did not advance before restore");
 auto reconstructed_processor=ana::runtime::parse_neural_processor_checkpoint_json(
  store.read_payload(store.load_manifest("runtime-capture"),"neural_parameters"));
 ana::temporal::SoeTemporalAdapter fresh_temporal(config,kernel,state);
 ana::relational::RelationSchema fresh_schema;fresh_schema.inverses["parent_of"]="child_of";
 ana::relational::Store fresh_relations(fresh_schema);
 ana::runtime::LearningDisabledOrchestrator fresh_orchestrator(
  fresh_temporal,fresh_relations,*reconstructed_processor,1);
 const auto runtime_checkpoint_manifest=store.load_manifest("runtime-capture");
 bool incompatible_restore=false;
 try{store.restore_learning_disabled(runtime_checkpoint_manifest,fresh_orchestrator,*reconstructed_processor,history_index,
  {"wrong-architecture",runtime_checkpoint_manifest.config_fingerprint,runtime_checkpoint_manifest.condition_id});}
 catch(const std::invalid_argument&){incompatible_restore=true;}
 require(incompatible_restore&&fresh_temporal.state().time==0.0,
         "incompatible checkpoint was applied before compatibility rejection");
 store.restore_learning_disabled(runtime_checkpoint_manifest,fresh_orchestrator,*reconstructed_processor,history_index,
  {runtime_checkpoint_manifest.architecture_version,runtime_checkpoint_manifest.config_fingerprint,
   runtime_checkpoint_manifest.condition_id});
 const auto expected_runtime=ana::runtime::parse_checkpoint_json(store.read_payload(runtime_checkpoint_manifest,"soe_runtime"));
 require(fresh_temporal.state().time==expected_runtime.temporal.state.time&&
         fresh_orchestrator.checkpoint().last_processing_time==expected_runtime.last_processing_time&&
         fresh_orchestrator.checkpoint().last_trace.cycle_id==expected_runtime.last_trace.cycle_id&&
         fresh_orchestrator.checkpoint().last_trace.semantic_projection==expected_runtime.last_trace.semantic_projection&&
         fresh_orchestrator.checkpoint().relational.facts.size()==expected_runtime.relational.facts.size()&&
         fresh_relations.Retrieve().size()==1,
         "clean runtime/model reconstruction did not restore actual ANA-0.6 SOE/orchestrator state");
 std::cout<<"ANA WP-20 developmental checkpoint store tests passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
