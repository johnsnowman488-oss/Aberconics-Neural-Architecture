#include "ana_orchestrator.hpp"
#include "ana_history.hpp"
#include <filesystem>
#include "ana_checkpoint.hpp"
#include "ana_protocol.hpp"
#include <cmath>
#include <iostream>
#include <fstream>
#include <stdexcept>
namespace {
void require(bool b,const char*m){if(!b)throw std::runtime_error(m);}
class ThrowingProcessor final:public ana::neural::NeuralProcessor{
public:ana::neural::NeuralOutput process(const ana::neural::NeuralInput&)const override{throw std::runtime_error("deliberate downstream failure");}
 std::size_t input_dimension()const noexcept override{return 4;}std::size_t output_dimension()const noexcept override{return 1;} const std::string& parameter_version()const noexcept override{static const std::string v="throw-v1";return v;}
};
ana::neural::ResidualMlp mlp(){ana::neural::ResidualMlpParameters p;p.input_dim=4;p.hidden_dim=2;p.output_dim=2;p.version="ana-0.5-fixed-test-v1";p.w1.assign(8,0);p.b1.assign(2,0);p.w2.assign(4,0);p.b2.assign(2,0);p.residual_projection={1,0,0,0,0,1,0,0};return ana::neural::ResidualMlp(std::move(p));}
}
int main(){try{
 ana::Config c{1,1,0.01,0.2,ana::Mode::InputDriven};ana::Kernel k{{2.0},{0.5}};ana::State s{{0.0},{0.0},0.0};
 ana::temporal::SoeTemporalAdapter memory(c,k,s);const auto initial=memory.snapshot();memory.advance({1.0});require(memory.state().time>0,"adapter did not advance");memory.restore(initial);require(memory.state().time==0&&memory.state().u[0]==0,"snapshot restore mismatch");require(std::fabs(memory.reference_horizon()-2.5)<1e-12,"reference horizon mismatch");
 bool guard=false;try{ana::temporal::SoeTemporalAdapter bad({1,1,0.1,0.2,ana::Mode::InputDriven},k,s);}catch(const std::invalid_argument&){guard=true;}require(guard,"dt*gamma guardrail not enforced");
 ana::relational::RelationSchema schema;schema.inverses["knows"]="known_by";schema.compositions[{"knows","knows"}]="connected_by";schema.functional_predicates={"born_in"};
 ana::relational::Store store(schema);store.insert({"f1","entity-a","knows","entity-b","evidence-1",0,0,10.0,std::nullopt});auto processor=mlp();
 ana::runtime::LearningDisabledOrchestrator orchestrator(memory,store,processor,1);
 ana::runtime::ExecutionContext ctx{"cycle-1",{{0.0},1.0,1.0},"cfg-v1",7};ana::runtime::Observation obs{"obs-1","source-1",{{0.0},1.0,1.0},{0.25}};ana::relational::RetrievalQuery q;q.subject="entity-a";
 auto initial_checkpoint=orchestrator.checkpoint();
 auto result=orchestrator.process(ctx,obs,q);require(result.cycle_id=="cycle-1"&&result.retrieved_facts.size()==1,"orchestrator result mismatch");require(result.neural_output.parameter_version=="ana-0.5-fixed-test-v1","neural version missing");
 require(result.trace.cycle_id=="cycle-1"&&result.trace.observation_id=="obs-1"&&result.trace.seed==7,"cycle trace identity missing");
 require(result.trace.observation_features.size()==1&&result.trace.temporal_readout.size()==1&&result.trace.neural_input.size()==4&&result.trace.neural_output.size()==2,"cycle trace component values missing");
 require(result.trace.retrieved_fact_ids.size()==1&&result.trace.retrieved_fact_ids[0]=="f1","cycle trace evidence IDs missing");require(result.retrieval_status==ana::relational::RetrievalStatus::Unique,"orchestrator did not preserve unique retrieval status");require(result.trace.relational_query.subject&&*result.trace.relational_query.subject=="entity-a","cycle trace omitted relational query input");
 require(result.trace.semantic_relations.records.size()==1&&result.trace.semantic_relations.records[0].subject=="entity-a","orchestrator omitted typed semantic relation record");
 auto final_checkpoint=orchestrator.checkpoint();require(final_checkpoint.has_last_trace,"checkpoint omitted last cycle trace");const auto final_bytes=ana::runtime::canonical_checkpoint(final_checkpoint);
 require(final_bytes.find("\"valid_until\":10")!=std::string::npos&&final_bytes.find("\"known_by\"")!=std::string::npos,"canonical checkpoint omitted relation validity/schema");
 require(final_bytes.find("\"semantic_relations\"")!=std::string::npos&&final_bytes.find("\"evidence_id\":\"evidence-1\"")!=std::string::npos,"canonical checkpoint omitted semantic relation/provenance");
 const auto final_hash=ana::runtime::checkpoint_hash(final_checkpoint);require(final_hash.size()==16&&final_hash==ana::runtime::checkpoint_hash(final_checkpoint),"checkpoint hash is not deterministic or malformed");require(final_bytes.find("\"relational_query\":{\"subject\":\"entity-a\"")!=std::string::npos,"canonical checkpoint omitted relational query trace");
 std::ofstream checkpoint_file("ana_checkpoint.json");require(bool(checkpoint_file),"cannot open checkpoint artifact");checkpoint_file<<final_bytes<<"\n";checkpoint_file.flush();require(bool(checkpoint_file),"checkpoint artifact write failed");
 std::ofstream hash_file("ana_checkpoint.hash");require(bool(hash_file),"cannot open checkpoint hash artifact");hash_file<<final_hash<<"\n";hash_file.flush();require(bool(hash_file),"checkpoint hash artifact write failed");
 store.insert({"f2","entity-c","knows","entity-d","evidence-2",0,0,std::nullopt,std::nullopt});
 const auto decoded_checkpoint=ana::runtime::parse_checkpoint_json(final_bytes);
 require(ana::runtime::canonical_checkpoint(decoded_checkpoint)==final_bytes,"typed checkpoint decoder changed canonical state");
 std::string legacy_checkpoint=final_bytes;const auto schema_tag=legacy_checkpoint.find("\"schema_version\":1,");
 require(schema_tag!=std::string::npos,"checkpoint schema version missing");
 legacy_checkpoint.erase(schema_tag,std::string("\"schema_version\":1,").size());
 require(ana::runtime::canonical_checkpoint(ana::runtime::parse_checkpoint_json(legacy_checkpoint))==final_bytes,
         "legacy checkpoint schema did not migrate to current canonical form");
 bool unknown_checkpoint_field=false;
 try{auto malformed=final_bytes;malformed.insert(1,"\"unexpected\":true,");(void)ana::runtime::parse_checkpoint_json(malformed);}
 catch(const std::invalid_argument&){unknown_checkpoint_field=true;}
 require(unknown_checkpoint_field,"checkpoint importer accepted an unknown field");
 ana::protocol::PortableRunArtifact portable_artifact;
 portable_artifact.run_id="runtime-restore";portable_artifact.source_revision="source-sha";
 portable_artifact.config_fingerprint="config-fp";portable_artifact.dataset_fingerprint="dataset-fp";
 portable_artifact.condition_id="full_learning_disabled_ana";portable_artifact.evaluator_version="ana-evaluator-v2";
 portable_artifact.checkpoint_json=final_bytes;portable_artifact.seal();
 const auto imported_artifact=ana::protocol::PortableRunArtifact::parse(portable_artifact.canonical_json());
 ana::runtime::restore_checkpoint_json(imported_artifact.checkpoint_json,orchestrator);
 require(ana::runtime::canonical_checkpoint(orchestrator.checkpoint())==final_bytes,"portable run artifact did not restore actual runtime state");
 orchestrator.restore(initial_checkpoint);require(store.Inspect().fact_count==1,"relational checkpoint did not restore store");
 auto replay=orchestrator.process(ctx,obs,q);require(replay.neural_output.representation==result.neural_output.representation,"replay output mismatch");
 require(ana::runtime::canonical_checkpoint(orchestrator.checkpoint())==final_bytes,"canonical replay checkpoint mismatch");

 require(ana::runtime::checkpoint_hash(orchestrator.checkpoint())==final_hash,"replay checkpoint hash mismatch");

 // WP-16 integration: the orchestrator captures exact pre/post SOE state and its
 // CycleTrace through the optional history hook; failed cycles retain a diagnostic trace.
 const auto history_root=std::filesystem::temp_directory_path()/"ana-runtime-history-capture";
 std::filesystem::remove_all(history_root);
 ana::Config history_config{1,1,0.01,0.2,ana::Mode::InputDriven};
 ana::Kernel history_kernel{{2.0},{0.5}};ana::State history_state{{0.0},{0.0},0.0};
 ana::temporal::SoeTemporalAdapter history_memory(history_config,history_kernel,history_state);
 ana::relational::Store history_relations(schema);
 ana::history::SnapshotStore history_snapshots(history_root/"snapshots");
 ana::history::HistoryPayloadStore history_payloads(history_root/"payloads");
 ana::history::HistoryIndex history_index(history_root/"index.bin");
 ana::history::HistoryCycleCaptureHook history_hook(history_snapshots,history_payloads,history_index);
 ana::runtime::LearningDisabledOrchestrator history_orchestrator(history_memory,history_relations,processor,1,&history_hook);
 ana::runtime::CycleCaptureIdentity capture_id{"capture-stream","capture-experience","capture-cycle-1",1,1,
   "snapshot-before-1","snapshot-after-1","trace-success-1","trace-failure-1","capture-commit","capture-config"};
 ana::runtime::ExecutionContext capture_context{"capture-cycle-1",{{0.0},1.0,1.0},"capture-config",77};
 ana::runtime::Observation capture_observation{"capture-observation-1","capture-source",{{0.0},1.0,1.0},{0.25}};
 auto captured_cycle=history_orchestrator.process(capture_context,capture_observation,{}, {},&capture_id);
 require(captured_cycle.trace.cycle_id=="capture-cycle-1"&&history_index.size()==3,
         "successful cycle did not persist before/after snapshots and exact trace");
 ana::history::RetrievalRequest snapshot_request;snapshot_request.request_id="capture-snapshots";
 snapshot_request.stream_id="capture-stream";snapshot_request.current_experience_id="capture-experience";
 snapshot_request.current_sequence=1;snapshot_request.first_sequence=1;snapshot_request.last_sequence=1;
 snapshot_request.query_identity="capture-query";snapshot_request.allowed_kinds={ana::history::RecordKind::SoeStateSnapshot};
 snapshot_request.access_policy_id="ANA_WP16_DEFAULT";snapshot_request.retrieval_policy_id="capture-policy-v1";
 snapshot_request.max_candidates=10;snapshot_request.max_reference_bytes=10000;snapshot_request.max_work_units=100;
 auto snapshot_receipt=history_index.retrieve(snapshot_request);snapshot_receipt.verify();
 require(snapshot_receipt.selected.size()==2,"cycle capture did not index both exact SOE boundaries");
 auto trace_request=snapshot_request;trace_request.request_id="capture-trace";
 trace_request.allowed_kinds={ana::history::RecordKind::SoeCycleTrace};trace_request.access_policy_id="ANA_WP16_AUDIT_ONLY";
 auto trace_receipt=history_index.retrieve(trace_request);trace_receipt.verify();
 require(trace_receipt.selected.size()==1,"cycle capture did not index its audit-only trace");
 const auto trace_json=history_index.read_payload(trace_receipt.selected.front(),history_payloads,"ANA_WP16_AUDIT_ONLY");
 require(trace_json.find("\\"cycle_id\\":\\"capture-cycle-1\\"")!=std::string::npos,
         "cycle capture trace did not preserve exact cycle identity");

 ThrowingProcessor history_throwing;
 ana::runtime::LearningDisabledOrchestrator failing_history_orchestrator(history_memory,history_relations,history_throwing,1,&history_hook);
 ana::runtime::CycleCaptureIdentity failed_capture_id{"capture-stream","capture-experience-2","capture-cycle-2",2,2,
   "snapshot-before-2","snapshot-after-2","trace-success-2","trace-failure-2","capture-commit","capture-config"};
 bool history_cycle_failed=false;
 try{failing_history_orchestrator.process({"capture-cycle-2",{{0.0},2.0,2.0},"capture-config",78},
      {"capture-observation-2","capture-source",{{0.0},2.0,2.0},{0.5}}, {}, {},&failed_capture_id);}
 catch(const std::runtime_error&){history_cycle_failed=true;}
 require(history_cycle_failed&&history_index.size()==5,
         "failed cycle did not retain its before snapshot and failure trace");
 auto failed_trace_request=trace_request;failed_trace_request.request_id="capture-failed-trace";
 failed_trace_request.current_sequence=2;failed_trace_request.first_sequence=2;failed_trace_request.last_sequence=2;
 auto failed_trace_receipt=history_index.retrieve(failed_trace_request);failed_trace_receipt.verify();
 require(failed_trace_receipt.selected.size()==1,"failed-cycle diagnostic trace was not retrievable");
 const auto failed_trace_json=history_index.read_payload(failed_trace_receipt.selected.front(),history_payloads,"ANA_WP16_AUDIT_ONLY");
 require(failed_trace_json.find("deliberate downstream failure")!=std::string::npos,
         "failed-cycle trace omitted its execution diagnostic");

 bool bad_dimension=false;try{ana::runtime::LearningDisabledOrchestrator invalid(memory,store,processor,2);}catch(const ana::runtime::Error&){bad_dimension=true;}require(bad_dimension,"orchestrator accepted mismatched feature dimension");
 const auto before_bad_clock=memory.snapshot();bool bad_clock=false;try{orchestrator.process({"cycle-backwards",{{0.0},0.8,0.9},"cfg-v1",7},{"obs-backwards","source-1",{{0.0},0.8,0.8},{0.25}},q);}catch(const ana::runtime::Error&){bad_clock=true;}require(bad_clock,"orchestrator accepted a backwards processing clock");require(memory.state().time==before_bad_clock.state.time,"invalid clock changed temporal state");
 bool bad_observation_dimension=false;try{orchestrator.process({"cycle-bad-dim",{{0.0},1.5,1.5},"cfg-v1",7},{"obs-bad-dim","source-1",{{0.0},1.5,1.5},{0.25,0.5}},q);}catch(const ana::runtime::Error&){bad_observation_dimension=true;}require(bad_observation_dimension,"orchestrator accepted mismatched observation features");require(memory.state().time==before_bad_clock.state.time,"invalid observation dimension changed temporal state");
 store.insert({"f3","entity-z","born_in","accra","evidence-3",1,1,std::nullopt,std::nullopt});
 store.insert({"f4","entity-z","born_in","kumasi","evidence-4",2,2,std::nullopt,std::nullopt});
 const auto before_conflict=memory.snapshot();ana::relational::RetrievalQuery conflict_query;conflict_query.subject="entity-z";conflict_query.predicate="born_in";conflict_query.as_of=3.0;
 bool conflict_failed=false;try{orchestrator.process({"cycle-conflict",{{1.0},2.0,2.0},"cfg-v1",7},{"obs-conflict","source-1",{{1.0},2.0,2.0},{0.5}},conflict_query);}catch(const ana::runtime::Error&){conflict_failed=true;}
 require(conflict_failed,"orchestrator silently accepted a relational conflict");require(memory.state().time==before_conflict.state.time,"conflicting cycle did not roll back temporal state");
 const auto conflict_checkpoint=orchestrator.checkpoint();require(conflict_checkpoint.has_last_trace&&conflict_checkpoint.last_trace.retrieval_status==ana::relational::RetrievalStatus::Conflict&&conflict_checkpoint.last_trace.relational_conflicts.size()==1,"conflict status was not retained in cycle trace");require(ana::runtime::canonical_checkpoint(conflict_checkpoint).find("\"retrieval_status\":3")!=std::string::npos,"canonical checkpoint omitted relational conflict status");
 std::ofstream conflict_file("ana_conflict_checkpoint.json");require(bool(conflict_file),"cannot open conflict checkpoint artifact");conflict_file<<ana::runtime::canonical_checkpoint(conflict_checkpoint)<<"\n";conflict_file.flush();require(bool(conflict_file),"conflict checkpoint artifact write failed");
 const auto before=memory.snapshot();ThrowingProcessor throwing;ana::runtime::LearningDisabledOrchestrator failing(memory,store,throwing,1);bool failed=false;
 try{failing.process({"cycle-fail",{{0.0},2.0,2.0},"cfg-v1",7},{"obs-fail","source-1",{{0.0},2.0,2.0},{0.5}},q);}catch(const std::runtime_error&){failed=true;}
 require(failed,"expected downstream failure not raised");require(memory.state().time==before.state.time&&memory.state().u==before.state.u&&memory.state().chi==before.state.chi,"failed cycle did not roll back temporal state");
 const auto failed_checkpoint=failing.checkpoint();require(failed_checkpoint.has_last_trace&&!failed_checkpoint.last_trace.error.empty(),"failed cycle diagnostic trace missing");require(ana::runtime::canonical_checkpoint(failed_checkpoint).find("deliberate downstream failure")!=std::string::npos,"canonical checkpoint omitted failure diagnostic");
 const auto failed_bytes=ana::runtime::canonical_checkpoint(failed_checkpoint);
 require(ana::runtime::canonical_checkpoint(ana::runtime::parse_checkpoint_json(failed_bytes))==failed_bytes,"failed-cycle trace did not survive typed checkpoint import");
 std::ofstream failed_file("ana_failed_checkpoint.json");require(bool(failed_file),"cannot open failed checkpoint artifact");failed_file<<ana::runtime::canonical_checkpoint(failed_checkpoint)<<"\n";failed_file.flush();require(bool(failed_file),"failed checkpoint artifact write failed");
 std::cout<<"ANA runtime contracts passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
