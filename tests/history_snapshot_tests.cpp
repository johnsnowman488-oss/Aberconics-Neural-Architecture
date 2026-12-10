#include "ana_history.hpp"
#include "ana_experience.hpp"
#include "ana_orchestrator.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
namespace {void req(bool b,const char*m){if(!b)throw std::runtime_error(m);}bool eq(double a,double b){return std::fabs(a-b)<1e-14*(1+std::fabs(a)+std::fabs(b));}}
int main(){try{
 const auto root=std::filesystem::temp_directory_path()/"ana-wp16-snapshot-test";std::filesystem::remove_all(root);
 ana::Config c{2,2,0.01,0.2,ana::Mode::NegativeFeedback};ana::Kernel k{{0.5,2.0},{0.3,0.2}};ana::State s{{0.2,-0.1},{0.01,0.02,-0.03,0.04},12.5};
 ana::temporal::Snapshot snap{c,k,s};ana::history::SnapshotIdentity id{"snap-1","stream-1","experience-1",7,"cycle-7",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"};
 ana::history::SnapshotStore store(root);ana::history::HistoryOperationMetrics snapshot_write_metrics;auto ref=store.put(id,snap,&snapshot_write_metrics);store.verify(ref);ana::history::HistoryOperationMetrics snapshot_read_metrics;auto got=store.read(ref,&snapshot_read_metrics);
 req(got.config.dimension==2&&got.config.channels==2&&got.config.mode==ana::Mode::NegativeFeedback,"config round trip");
 req(snapshot_write_metrics.bytes_processed==ref.payload_bytes&&snapshot_write_metrics.work_units==1&&snapshot_write_metrics.working_set_bytes_estimate>=ref.payload_bytes,"snapshot write resource metrics");
 req(snapshot_read_metrics.bytes_processed==ref.payload_bytes&&snapshot_read_metrics.work_units==1&&snapshot_read_metrics.working_set_bytes_estimate>=ref.payload_bytes,"snapshot read resource metrics");
 req(eq(got.config.dt,c.dt)&&eq(got.config.leak,c.leak)&&eq(got.kernel.gamma[1],k.gamma[1])&&eq(got.kernel.weights[0],k.weights[0]),"kernel/config values");
 req(eq(got.state.time,s.time)&&got.state.u==s.u&&got.state.chi==s.chi,"state round trip");
 auto same=store.put(id,snap);req(same.digest_sha256==ref.digest_sha256,"idempotent content-addressed put");
 auto bad=ref;bad.encounter_sequence++;bool rejected=false;try{(void)store.read(bad);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"reference identity mismatch rejected");
 auto changed=snap;changed.state.time+=1.0;rejected=false;try{(void)store.put(id,changed);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"snapshot ID cannot be rebound to different content");
 auto unsafe=ref;unsafe.digest_sha256="../../etc/passwd";rejected=false;try{(void)store.read(unsafe);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unsafe digest path rejected");
 auto invalid_mode=snap;invalid_mode.config.mode=static_cast<ana::Mode>(99);rejected=false;try{(void)store.put({"snap-invalid","stream-1","experience-1",8,"cycle-8",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"},invalid_mode);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unknown SOE mode rejected");
 auto bad_dimensions=snap;bad_dimensions.config.dimension=0;rejected=false;try{(void)store.put({"snap-bad-dim","stream-1","experience-1",8,"cycle-8",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"},bad_dimensions);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"invalid snapshot dimensions rejected");
 auto bad_arrays=snap;bad_arrays.kernel.gamma.pop_back();rejected=false;try{(void)store.put({"snap-bad-arrays","stream-1","experience-1",8,"cycle-8",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"},bad_arrays);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"mismatched snapshot arrays rejected");
 auto bad_values=snap;bad_values.state.u[0]=std::numeric_limits<double>::quiet_NaN();rejected=false;try{(void)store.put({"snap-bad-values","stream-1","experience-1",8,"cycle-8",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"},bad_values);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"non-finite snapshot values rejected");
 auto unsupported=ref;unsupported.schema_version=99;rejected=false;try{(void)store.read(unsupported);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unsupported snapshot reference schema rejected");
 ana::history::HistoryPayloadStore payload_store(root/"opaque");
  ana::runtime::CycleTrace cycle;cycle.cycle_id="cycle-6";cycle.observation_id="obs-6";cycle.source_id="source-6";cycle.config_hash="config-hash";cycle.seed=77;cycle.event_time=4.5;cycle.observed_time=5.0;cycle.processing_time=5.25;cycle.observation_features={0.25,-0.5};cycle.temporal_readout={0.1,0.2};cycle.neural_input={0.3};cycle.neural_output={0.4};cycle.semantic_projection={0.5};cycle.semantic_projection_token_count=2;cycle.semantic_projection_collision_count=1;cycle.semantic_projection_version="projection-v1";cycle.retrieved_fact_ids={"fact-1"};cycle.relational_query.subject="entity-1";cycle.retrieval_status=ana::relational::RetrievalStatus::Unique;cycle.relational_conflicts={{"fact-a","fact-b"}};cycle.semantic_relations.retrieval_status="Unique";cycle.semantic_relations.total_count=1;cycle.semantic_relations.records.push_back({"fact-1","entity-1","likes","entity-2","evidence-1",1.0,2.0,3.0,"",true,false,true,true});cycle.temporal_executed=true;cycle.relational_executed=true;cycle.neural_executed=true;
 const std::string trace_payload=ana::history::serialize_cycle_trace(cycle);
 ana::history::HistoryOperationMetrics trace_write_metrics;auto trace=payload_store.put_cycle_trace("trace-6","stream-1","experience-1",6,2,cycle,&trace_write_metrics);
 ana::history::HistoryOperationMetrics trace_read_metrics;req(payload_store.read(trace,&trace_read_metrics)==trace_payload,"full CycleTrace exact payload round trip");req(trace_write_metrics.bytes_processed==trace.payload_bytes&&trace_read_metrics.bytes_processed==trace.payload_bytes,"CycleTrace storage/read metrics");
 req(trace.access_policy_id=="ANA_WP16_AUDIT_ONLY"&&trace_payload.find("\"seed\":77")!=std::string::npos&&trace_payload.find("\"semantic_relations\"")!=std::string::npos,"CycleTrace seed and relational provenance retained under audit-only policy");
  ana::experience::LifecycleEvent event;event.event_id="event-9";event.experience_id="experience-1";event.stream_id="stream-1";event.encounter_sequence=9;event.event_sequence=1;event.type=ana::experience::EventType::PredictionCommitted;event.payload_json="{\"prediction_id\":\"prediction-9\"}";event.actor_id="orchestrator";event.policy_id="prediction-commit-v1";event.seal();
 auto event_payload=event.canonical_json();
 ana::history::HistoryOperationMetrics event_write_metrics;auto future=payload_store.put_experience_event(event,"ANA_WP16_DEFAULT",&event_write_metrics);
 ana::history::HistoryOperationMetrics event_read_metrics;req(payload_store.read(future,&event_read_metrics)==event_payload,"verified WP-18A event payload round trip");req(event_write_metrics.bytes_processed==future.payload_bytes&&event_read_metrics.bytes_processed==future.payload_bytes,"lifecycle event storage/read metrics");
 const std::string audit_payload="{\"audit\":true}";
 auto audit_event=payload_store.put(ana::history::RecordKind::ExperienceEvent,"event-7-audit","stream-1","experience-1",7,2,"","ANA_WP16_AUDIT_ONLY",audit_payload);
 bool payload_rebind_rejected=false;try{(void)payload_store.put(ana::history::RecordKind::SoeCycleTrace,"trace-6","stream-1","experience-1",6,2,"cycle-6","ANA_WP16_DEFAULT",trace_payload+" ");}catch(const std::invalid_argument&){payload_rebind_rejected=true;}req(payload_rebind_rejected,"opaque record ID cannot be rebound");
 ana::history::HistoryIndex index(root/"history-index.bin");index.add(ana::history::reference_for_snapshot(ref));index.add(trace);index.add(future);index.add(audit_event);
 auto indexed_ref=ana::history::reference_for_snapshot(ref);req(indexed_ref.capture_point=="AFTER_CYCLE"&&indexed_ref.source_commit=="commit-abc"&&indexed_ref.config_fingerprint=="config-fp","snapshot reference preserves exact capture/provenance identity");
 auto altered_ref=indexed_ref;altered_ref.capture_point="BEFORE_CYCLE";rejected=false;try{index.require_available(altered_ref);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"snapshot capture boundary tampering rejected");
 index.tombstone("trace-6","retention-test","ana-wp16-retention-v1",1);
 index.require_available(ana::history::reference_for_snapshot(ref));rejected=false;try{index.require_available(trace);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"tombstoned record cannot be resolved through history index");
 auto indexed_snapshot=index.read_snapshot(ref,store,"ANA_WP16_DEFAULT");req(indexed_snapshot.state.u==snap.state.u,"snapshot resolution passes through history index");
 req(index.read_payload(future,payload_store,"ANA_WP16_DEFAULT")==event_payload,"event resolution passes through history index");
 rejected=false;try{(void)index.read_payload(trace,payload_store,"ANA_WP16_AUDIT_ONLY");}catch(const std::invalid_argument&){rejected=true;}req(rejected,"tombstoned payload cannot be resolved through history index");
 ana::history::RetrievalRequest request;request.request_id="request-1";request.stream_id="stream-1";request.current_experience_id="experience-current";request.current_sequence=8;request.first_sequence=6;request.last_sequence=8;request.query_identity="query-fingerprint";request.allowed_kinds={ana::history::RecordKind::SoeStateSnapshot,ana::history::RecordKind::SoeCycleTrace,ana::history::RecordKind::ExperienceEvent};request.access_policy_id="ANA_WP16_DEFAULT";request.retrieval_policy_id="bounded-sequence-v1";request.max_candidates=10;request.max_reference_bytes=10000;request.max_work_units=100;
 ana::history::HistoryOperationMetrics retrieval_metrics;auto receipt=index.retrieve(request,&retrieval_metrics);receipt.verify();req(receipt.selected.size()==1&&receipt.selected[0].record_id=="snap-1","bounded retrieval selected exact snapshot");
 req(receipt.excluded.size()==2&&receipt.candidate_count==3&&receipt.future_excluded_count==1&&receipt.candidate_manifest_complete,"tombstone, access-policy and future encounter exclusions recorded");
 const auto index_stats=index.resource_stats();req(index_stats.record_count==4&&index_stats.tombstone_count==1&&index_stats.journal_bytes>0&&index_stats.estimated_index_bytes>0,"history index resource statistics");
 req(index_stats.records_by_kind.at(ana::history::RecordKind::SoeStateSnapshot)==1&&index_stats.records_by_kind.at(ana::history::RecordKind::SoeCycleTrace)==1&&index_stats.records_by_kind.at(ana::history::RecordKind::ExperienceEvent)==2&&index_stats.live_payload_bytes_by_retention_class.count("EXACT_TRACE")==0&&index_stats.indexed_payload_bytes_by_retention_class.at("EXACT_TRACE")==trace.payload_bytes,"resource statistics by record kind");
 req(retrieval_metrics.bytes_processed==receipt.bytes_inspected&&retrieval_metrics.work_units==receipt.work_units&&retrieval_metrics.working_set_bytes_estimate>0,"retrieval latency and working-set metrics are reported separately");
 req(receipt.gaps.size()==1&&receipt.gaps[0].first_sequence==8&&receipt.gaps[0].last_sequence==8,"missing encounter sequence recorded as gap");
 rejected=false;try{(void)index.read_payload(audit_event,payload_store,"ANA_WP16_DEFAULT");}catch(const std::invalid_argument&){rejected=true;}req(rejected,"audit-only payload blocked by learner access policy");
 req(index.read_payload(audit_event,payload_store,"ANA_WP16_AUDIT_ONLY")==audit_payload,"audit policy can resolve its own payload");
 auto receipt_again=index.retrieve(request);req(receipt.digest_sha256==receipt_again.digest_sha256,"retrieval receipt is deterministic");
 index.verify_journal();ana::history::HistoryIndex reopened(root/"history-index.bin");reopened.verify_journal();req(reopened.size()==4,"durable history index reload");
 auto reopened_receipt=reopened.retrieve(request);req(reopened_receipt.digest_sha256==receipt.digest_sha256,"reopened index preserves deterministic retrieval and tombstones");
 auto candidate_limited=request;candidate_limited.max_candidates=1;
 rejected=false;try{(void)reopened.make_tail_manifest("partial-tail",candidate_limited,reopened.retrieve(candidate_limited));}catch(const std::invalid_argument&){rejected=true;}req(rejected,"incomplete candidate scan cannot be sealed as an exact tail");auto limited_receipt=reopened.retrieve(candidate_limited);req(limited_receipt.truncated&&limited_receipt.candidates_inspected==1&&limited_receipt.uninspected_candidates==2&&!limited_receipt.candidate_manifest_complete,"candidate budget bounds inspected records");
 auto byte_limited=request;byte_limited.max_reference_bytes=1;auto byte_receipt=reopened.retrieve(byte_limited);req(byte_receipt.truncated&&byte_receipt.selected.empty(),"reference-byte budget enforced");
 auto work_limited=request;work_limited.max_work_units=1;auto work_receipt=reopened.retrieve(work_limited);req(work_receipt.truncated&&work_receipt.selected.empty()&&work_receipt.uninspected_candidates==3,"work budget bounds candidate scan");
 const auto corrupt_index=root/"corrupt-history-index.bin";std::filesystem::copy_file(root/"history-index.bin",corrupt_index);{std::ofstream out(corrupt_index,std::ios::binary|std::ios::app);out.put('x');}
 rejected=false;try{ana::history::HistoryIndex::verify_journal_file(corrupt_index);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"truncated history index journal rejected");
 const auto writer_path=root/"writer-fence.bin";ana::history::HistoryIndex writer_a(writer_path);ana::history::HistoryIndex stale_writer(writer_path);writer_a.add(ana::history::reference_for_snapshot(ref));
 rejected=false;try{stale_writer.add(trace);}catch(const std::runtime_error&){rejected=true;}req(rejected,"stale history-index writer is fenced");
 ana::history::HistoryIndex recovered_writer(writer_path);recovered_writer.add(trace);recovered_writer.verify_journal();req(recovered_writer.size()==2,"history index can recover by reopening after stale writer rejection");
 auto manifest=index.make_tail_manifest("tail-1",request,receipt);manifest.verify();req(manifest.members.size()==1&&manifest.gaps.size()==1&&manifest.tombstones.size()==1&&manifest.tombstones[0].reason=="retention-test","exact-tail manifest preserves members, gaps and tombstones");
 const auto receipt_path=root/"receipts"/"receipt-1.json";receipt.persist(receipt_path);receipt.verify_persisted(receipt_path);
 const auto manifest_path=root/"tails"/"tail-1.json";manifest.persist(manifest_path);manifest.verify_persisted(manifest_path);
 {std::ofstream out(manifest_path,std::ios::binary|std::ios::app);out.put(' ');}rejected=false;try{manifest.verify_persisted(manifest_path);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"persisted manifest mutation rejected");
 index.pin_checkpoint("checkpoint-pin-test",{"snap-1"});
 req(index.is_checkpoint_pinned("checkpoint-pin-test","snap-1")&&
     index.resource_stats().checkpoint_pin_count==1&&
     index.resource_stats().checkpoint_pinned_payload_bytes==ref.payload_bytes,
     "checkpoint retention pin was not reflected in history index accounting");
 ana::history::HistoryIndex pinned_reopen(root/"history-index.bin");
 req(pinned_reopen.is_checkpoint_pinned("checkpoint-pin-test","snap-1"),
     "checkpoint retention pin did not survive history-index restart");
 rejected=false;try{index.tombstone("snap-1","retention expired","ana-wp16-retention-v1",1);}
 catch(const std::invalid_argument&){rejected=true;}
 req(rejected&&store.collect_garbage(index)==0&&index.is_payload_live(ref.digest_sha256),
     "checkpoint-pinned SOE snapshot was tombstoned or garbage-collected");
 index.release_checkpoint("checkpoint-pin-test","checkpoint-retirement-decision",
                          "ana-wp20-checkpoint-retention-v1",1);
 req(!index.is_checkpoint_pinned("checkpoint-pin-test","snap-1")&&
     index.resource_stats().checkpoint_pin_count==0,
     "audited checkpoint retirement did not release its WP-16 history pin");
 index.verify_journal();
 auto corrupt_receipt=receipt;corrupt_receipt.bytes_inspected++;rejected=false;try{corrupt_receipt.verify();}catch(const std::invalid_argument&){rejected=true;}req(rejected,"receipt tampering rejected");
 auto corrupt_manifest=manifest;corrupt_manifest.last_sequence++;rejected=false;try{corrupt_manifest.verify();}catch(const std::invalid_argument&){rejected=true;}req(rejected,"tail manifest tampering rejected");
 auto no_budget=request;no_budget.max_work_units=0;rejected=false;try{(void)index.retrieve(no_budget);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unbounded retrieval request rejected");
 index.tombstone("event-7-audit","audit retention expired","ana-wp16-retention-v1",1);
 index.tombstone("snap-1","snapshot retention expired","ana-wp16-retention-v1",1);
 ana::history::HistoryOperationMetrics blob_gc_metrics,snapshot_gc_metrics;const auto removed_blobs=payload_store.collect_garbage(index,&blob_gc_metrics);const auto removed_snapshots=store.collect_garbage(index,&snapshot_gc_metrics);
 req(removed_blobs==trace_payload.size()+audit_payload.size(),"garbage collection removes only tombstoned opaque payloads");
 req(removed_snapshots==ref.payload_bytes&&store.stored_payload_bytes()==0,"garbage collection removes tombstoned snapshot payload");
 req(blob_gc_metrics.bytes_processed==removed_blobs&&snapshot_gc_metrics.bytes_processed==removed_snapshots&&blob_gc_metrics.work_units==3&&snapshot_gc_metrics.work_units==1,"garbage collection resource metrics");
 req(payload_store.stored_payload_bytes()==event_payload.size(),"live event payload retained during garbage collection");
 rejected=false;try{(void)index.read_snapshot(ref,store,"ANA_WP16_DEFAULT");}catch(const std::invalid_argument&){rejected=true;}req(rejected,"tombstoned snapshot cannot be resolved after garbage collection");
 req(index.read_payload(future,payload_store,"ANA_WP16_DEFAULT")==event_payload,"live event remains resolvable after garbage collection");
 index.verify_journal();
 auto path=root/"objects"/(ref.digest_sha256+".snap");{std::ofstream out(path,std::ios::binary|std::ios::app);out.put('x');}
 rejected=false;try{store.verify(ref);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"corruption rejected");
 req(store.stored_payload_bytes()>0,"storage accounting");
 ana::history::HistoryPayloadStore dedup_store(root/"dedup-opaque");const std::string shared_payload="shared-exact-payload";
 auto shared_a=dedup_store.put(ana::history::RecordKind::SoeCycleTrace,"shared-a","dedup-stream","dedup-exp",1,1,"dedup-cycle","ANA_WP16_AUDIT_ONLY",shared_payload);
 auto shared_b=dedup_store.put(ana::history::RecordKind::SoeCycleTrace,"shared-b","dedup-stream","dedup-exp",1,2,"dedup-cycle","ANA_WP16_AUDIT_ONLY",shared_payload);
 ana::history::HistoryIndex dedup_index(root/"dedup-index.bin");dedup_index.add(shared_a);dedup_index.add(shared_b);
 dedup_index.tombstone("shared-a","one reference expired","ana-wp16-retention-v1",1);
 req(dedup_store.collect_garbage(dedup_index)==0&&dedup_store.stored_payload_bytes()==shared_payload.size(),"shared blob retained while any live reference remains");
 dedup_index.tombstone("shared-b","last reference expired","ana-wp16-retention-v1",1);
 req(dedup_store.collect_garbage(dedup_index)==shared_payload.size()&&dedup_store.stored_payload_bytes()==0,"shared blob collected after last reference tombstoned");

 // Registered access policies enforce split-derived access classes without placing
 // split membership in TaskInstance, CycleTrace or the learner-visible payload.
 auto policies=ana::history::HistoryAccessPolicyRegistry::ana07_defaults();
 req(ana::history::history_record_access_class_for_split(ana::task::Split::Development)=="ANA_WP16_DEFAULT",
    "development split did not map to learner access class");
 req(ana::history::history_record_access_class_for_split(ana::task::Split::Validation)=="ANA_WP16_VALIDATION_AUDIT",
    "validation split did not map to audit access class");
 req(ana::history::history_record_access_class_for_split(ana::task::Split::HeldOut)=="ANA_WP16_HELDOUT_AUDIT",
    "held-out split did not map to audit access class");
 ana::task::DatasetManifest split_manifest;split_manifest.id="policy-dataset";split_manifest.dataset_version="v1";
 split_manifest.development.push_back({"world-development","development-fingerprint"});
 split_manifest.validation.push_back({"world-validation","validation-fingerprint"});
 split_manifest.held_out.push_back({"world-heldout","heldout-fingerprint"});
 ana::task::TaskInstance split_task;split_task.world_id="world-heldout";
 req(ana::history::history_record_access_class_for_task(split_manifest,split_task)=="ANA_WP16_HELDOUT_AUDIT",
    "task/world split mapping did not derive held-out access from evaluator manifest");

 ana::history::HistoryPayloadStore policy_payloads(root/"policy-payloads");
 ana::history::HistoryIndex policy_index(root/"policy-index.bin");
 const auto dev_event=policy_payloads.put(ana::history::RecordKind::ExperienceEvent,"policy-dev-event","policy-stream","dev-experience",1,1,"",
   ana::history::history_record_access_class_for_split(ana::task::Split::Development),"{\"event\":\"development\"}");
 const auto heldout_event=policy_payloads.put(ana::history::RecordKind::ExperienceEvent,"policy-heldout-event","policy-stream","heldout-experience",1,2,"",
   ana::history::history_record_access_class_for_split(ana::task::Split::HeldOut),"{\"event\":\"heldout\"}");
 policy_index.add(dev_event);policy_index.add(heldout_event);
 ana::history::SnapshotStore policy_snapshots(root/"policy-snapshots");
 const ana::temporal::Snapshot heldout_snapshot=snap;
 const ana::history::SnapshotIdentity heldout_snapshot_identity{"policy-heldout-snapshot","policy-stream","heldout-experience",1,
   "policy-cycle",ana::history::CapturePoint::AfterCycle,"commit-policy","config-policy",
   ana::history::history_record_access_class_for_split(ana::task::Split::HeldOut)};
 const auto heldout_snapshot_ref=policy_snapshots.put(heldout_snapshot_identity,heldout_snapshot);
 policy_index.add(ana::history::reference_for_snapshot(heldout_snapshot_ref));
 ana::history::RetrievalRequest learner_request;
 learner_request.request_id="policy-learner-request";learner_request.stream_id="policy-stream";
 learner_request.current_experience_id="learner-current";learner_request.current_sequence=2;
 learner_request.first_sequence=1;learner_request.last_sequence=2;learner_request.query_identity="policy-query";
 learner_request.allowed_kinds={ana::history::RecordKind::ExperienceEvent,ana::history::RecordKind::SoeStateSnapshot};
 learner_request.access_policy_id="ANA_WP16_LEARNER";learner_request.retrieval_policy_id="policy-test-v1";
 learner_request.max_candidates=10;learner_request.max_reference_bytes=10000;learner_request.max_work_units=100;
 auto learner_receipt=policy_index.retrieve(learner_request,policies);learner_receipt.verify();
 req(learner_receipt.selected.size()==1&&learner_receipt.selected.front().record_id=="policy-dev-event",
    "learner policy exposed held-out event or snapshot");
 req(learner_receipt.excluded.size()==2&&learner_receipt.excluded[0].reason=="ACCESS_POLICY_RESTRICTED"&&
     learner_receipt.excluded[1].reason=="ACCESS_POLICY_RESTRICTED",
    "held-out exclusions were not recorded without revealing split labels");
 req(policy_index.read_payload(dev_event,policy_payloads,"ANA_WP16_LEARNER",policies)=="{\"event\":\"development\"}",
    "registered learner policy could not resolve development experience");
 rejected=false;try{(void)policy_index.read_payload(heldout_event,policy_payloads,"ANA_WP16_LEARNER",policies);}catch(const std::invalid_argument&){rejected=true;}
 req(rejected,"registered learner policy resolved held-out experience payload");
 rejected=false;try{(void)policy_index.read_snapshot(heldout_snapshot_ref,policy_snapshots,"ANA_WP16_LEARNER",policies);}catch(const std::invalid_argument&){rejected=true;}
 req(rejected,"registered learner policy resolved held-out SOE snapshot");
 auto auditor_request=learner_request;auditor_request.request_id="policy-auditor-request";auditor_request.access_policy_id="ANA_WP16_AUDITOR";
 auto auditor_receipt=policy_index.retrieve(auditor_request,policies);auditor_receipt.verify();
 req(auditor_receipt.selected.size()==3,"auditor policy could not inspect all classified records");
 req(policy_index.read_payload(heldout_event,policy_payloads,"ANA_WP16_AUDITOR",policies)=="{\"event\":\"heldout\"}",
    "auditor policy could not resolve held-out audit payload");
 req(policy_index.read_snapshot(heldout_snapshot_ref,policy_snapshots,"ANA_WP16_AUDITOR",policies).state.u==snap.state.u,
    "auditor policy could not resolve held-out SOE snapshot");
 const auto unregistered_role_receipt=policy_index.retrieve(learner_request);
 req(unregistered_role_receipt.selected.empty(),"unregistered role ID must not be treated as a registered access grant");
 rejected=false;try{(void)policies.at("UNKNOWN_POLICY",1);}catch(const std::invalid_argument&){rejected=true;}
 req(rejected,"unknown history access policy did not fail closed");
 std::filesystem::remove_all(root);std::cout<<"WP-16 exact snapshot store tests passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
