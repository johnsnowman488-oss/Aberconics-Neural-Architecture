#include "ana_checkpoint.hpp"
#include "ana_protocol.hpp"
#include "ana_temporal.hpp"
#include "ana_relational.hpp"
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
ana::neural::ResidualMlpParameters numeric_parameters(){
 ana::neural::ResidualMlpParameters p;p.input_dim=2;p.hidden_dim=2;p.output_dim=2;p.version="wp20-fixed-v1";
 p.w1={0.1,0.2,-0.3,0.4};p.b1={0.01,-0.02};p.w2={0.5,-0.6,0.7,0.8};
 p.b2={0.03,-0.04};p.residual_projection={1,0,0,1};return p;
}
ana::runtime::DevelopmentalCheckpointManifest manifest(const std::string& id){
 ana::runtime::DevelopmentalCheckpointManifest m;m.checkpoint_id=id;m.source_revision="test-source-sha";
 m.architecture_version="ana-0.7-test";m.parameter_version="wp20-fixed-v1";
 m.config_fingerprint="config-sha";m.condition_id="full_learning_disabled_ana";
 m.experience_ledger_digest=ana::protocol::sha256_hex("experience-ledger");
 m.integration_ledger_digest=ana::protocol::sha256_hex("integration-ledger");
 m.history_index_digest=ana::protocol::sha256_hex("history-index");m.hlg_source_revision="hlg-source-pin";return m;
}
std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> payloads(bool incomplete=false){
 using A=ana::runtime::CheckpointSectionAvailability;
 std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> p;
 for(const auto& name:ana::runtime::DevelopmentalCheckpointStore::required_sections()){
  const auto availability=(incomplete&&name=="hlg_context_manifest")?A::Unavailable:A::Available;
  p.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{availability,"payload:"+name+":v1"});
 }
 p["optimizer_state"].availability=A::NotApplicable;
 p["optimizer_state"].payload="{\"status\":\"NOT_PRESENT_LEARNING_DISABLED\"}";
 return p;
}
void verify_runtime_in_fresh_process(const std::filesystem::path& root) {
 ana::runtime::DevelopmentalCheckpointStore store(root);
 const auto manifest=store.load_manifest("runtime-capture");
 auto processor=ana::runtime::parse_neural_processor_checkpoint_json(
  store.read_payload(manifest,"neural_parameters"));
 ana::Config config{1,1,0.01,0.2,ana::Mode::InputDriven};
 ana::Kernel kernel{{2.0},{0.5}};ana::State state{{0.0},{0.0},0.0};
 ana::temporal::SoeTemporalAdapter temporal(config,kernel,state);
 ana::relational::Store relations;
 ana::runtime::LearningDisabledOrchestrator orchestrator(temporal,relations,*processor,1);
 store.restore_learning_disabled(manifest,orchestrator,*processor,
  {"ana-0.7-test","config-sha","full_learning_disabled_ana"});
 require(temporal.state().time==0.0&&orchestrator.checkpoint().last_processing_time==-1.0,
         "separate process failed to restore runtime checkpoint and model parameters");
}
}
int main(int argc,char**argv){try{
 if(argc==3&&std::string(argv[1])=="--restore"){verify_runtime_in_fresh_process(argv[2]);return 0;}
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
 auto input_sections=payloads();
 input_sections["neural_parameters"].payload=neural_json;
 auto committed=store.commit(manifest("checkpoint-parent"),input_sections);
 require(committed.restorable(),"complete checkpoint incorrectly marked non-restorable");
 store.verify(committed);
 const auto loaded=store.load_manifest("checkpoint-parent");
 require(loaded.integrity_sha256==committed.integrity_sha256,"manifest did not survive disk round-trip");
 const auto restored_payloads=store.restore_payloads(loaded);
 require(restored_payloads.at("neural_parameters")==neural_json,"neural parameter payload changed");
 require(restored_payloads.at("optimizer_state").find("NOT_PRESENT_LEARNING_DISABLED")!=std::string::npos,
         "learning-disabled optimizer absence was not explicit");
 const auto child=store.fork("checkpoint-parent","checkpoint-child","child-source-sha");
 require(child.parent_checkpoint_id=="checkpoint-parent","fork did not preserve exact parent lineage");
 require(store.restore_payloads(child).at("neural_parameters")==neural_json,"fork changed checkpoint payload");

 bool duplicate_id=false;try{(void)store.commit(manifest("checkpoint-parent"),input_sections);}
 catch(const std::invalid_argument&){duplicate_id=true;}
 require(duplicate_id,"immutable checkpoint manifest was overwritten");

 auto partial=store.commit(manifest("checkpoint-incomplete"),payloads(true));
 require(!partial.restorable(),"checkpoint with unavailable HLG payload marked restorable");
 bool partial_restore=false;try{(void)store.restore_payloads(partial);}
 catch(const std::invalid_argument&){partial_restore=true;}
 require(partial_restore,"incomplete checkpoint restore was not rejected");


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
 ana::neural::ResidualMlpParameters rp;rp.input_dim=4;rp.hidden_dim=2;rp.output_dim=2;rp.version="runtime-fixed-v1";
 rp.w1.assign(8,0.1);rp.b1.assign(2,0.0);rp.w2.assign(4,0.2);rp.b2.assign(2,0.0);
 rp.residual_projection={1,0,0,0,0,1,0,0};
 ana::neural::ResidualMlp runtime_processor(rp);
 ana::Config config{1,1,0.01,0.2,ana::Mode::InputDriven};
 ana::Kernel kernel{{2.0},{0.5}};ana::State state{{0.0},{0.0},0.0};
 ana::temporal::SoeTemporalAdapter temporal(config,kernel,state);
 ana::relational::Store relations;
 ana::runtime::LearningDisabledOrchestrator orchestrator(temporal,relations,runtime_processor,1);
 std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> auxiliary;
 for(const auto& name:{"soe_tail_manifest","hlg_context_manifest","hlg_trajectory_manifest",
                       "experience_lineage","rng_continuation","run_provenance"})
  auxiliary.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{
   ana::runtime::CheckpointSectionAvailability::Available,std::string("{\"fixture\":\"")+name+"\"}"});
 auto captured=ana::runtime::capture_learning_disabled_sections(
  orchestrator.checkpoint(),runtime_processor,auxiliary);
 auto runtime_manifest=manifest("runtime-capture");
 runtime_manifest.parameter_version=runtime_processor.parameter_version();
 auto runtime_saved=store.commit(runtime_manifest,captured);
 require(runtime_saved.restorable(),"complete runtime fixture was not restorable");
 const auto child_command="\""+std::string(argv[0])+"\" --restore \"" + root.string() + "\"";
 const int child_status=std::system(child_command.c_str());
 require(child_status==0,"fresh-process checkpoint restore failed");
 orchestrator.process({"runtime-cycle",{{0.0},1.0,1.0},"runtime-config",17},
                       {"runtime-observation","runtime-source",{{0.0},1.0,1.0},{0.25}});
 require(temporal.state().time>0.0,"runtime fixture did not advance before restore");
 auto reconstructed_processor=ana::runtime::parse_neural_processor_checkpoint_json(
  store.read_payload(store.load_manifest("runtime-capture"),"neural_parameters"));
 ana::temporal::SoeTemporalAdapter fresh_temporal(config,kernel,state);
 ana::relational::Store fresh_relations;
 ana::runtime::LearningDisabledOrchestrator fresh_orchestrator(
  fresh_temporal,fresh_relations,*reconstructed_processor,1);
 bool incompatible_restore=false;
 try{store.restore_learning_disabled(store.load_manifest("runtime-capture"),fresh_orchestrator,*reconstructed_processor,
  {"wrong-architecture","config-sha","full_learning_disabled_ana"});}
 catch(const std::invalid_argument&){incompatible_restore=true;}
 require(incompatible_restore&&fresh_temporal.state().time==0.0,
         "incompatible checkpoint was applied before compatibility rejection");
 store.restore_learning_disabled(store.load_manifest("runtime-capture"),fresh_orchestrator,*reconstructed_processor,
  {"ana-0.7-test","config-sha","full_learning_disabled_ana"});
 require(fresh_temporal.state().time==0.0&&fresh_orchestrator.checkpoint().last_processing_time==-1.0,
         "clean runtime/model reconstruction did not restore actual SOE/orchestrator state");
 std::cout<<"ANA WP-20 developmental checkpoint store tests passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
