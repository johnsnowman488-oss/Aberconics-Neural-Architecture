#include "ana_checkpoint.hpp"
#include "ana_protocol.hpp"
#include <cmath>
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
 m.experience_ledger_digest="experience-ledger-sha";m.integration_ledger_digest="integration-ledger-sha";
 m.history_index_digest="history-index-sha";m.hlg_source_revision="hlg-source-pin";return m;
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
}
int main(int argc,char**argv){try{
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

 const auto& section=loaded.sections.front();
 const auto object=root/"objects"/section.digest_sha256.substr(0,2)/section.digest_sha256;
 {std::ofstream out(object,std::ios::binary|std::ios::trunc);out<<"tampered";}
 bool corruption=false;try{store.verify(loaded);}catch(const std::invalid_argument&){corruption=true;}
 require(corruption,"corrupted checkpoint payload passed integrity verification");
 std::cout<<"ANA WP-20 developmental checkpoint store tests passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
