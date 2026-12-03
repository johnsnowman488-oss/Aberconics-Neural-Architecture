#include "ana_portable.hpp"
#include "ana_task_generators.hpp"
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void require(bool v,const char*m){if(!v)throw std::runtime_error(m);}
}
int main(){
 try{
  auto generated=ana::task::generators::make_f1_relational(701,"portable-f1");
  const auto packet_json=ana::portable::export_evidence_packet(generated.instance.permitted_input);
  auto packet=ana::portable::import_evidence_packet(packet_json);
  require(packet.fingerprint()==generated.instance.permitted_input.fingerprint(),"evidence packet round trip changed fingerprint");
  const auto task_json=ana::portable::export_task_instance(generated.instance);
  auto instance=ana::portable::import_task_instance(task_json);
  require(instance.fingerprint()==generated.instance.fingerprint(),"task instance round trip changed fingerprint");
  const auto truth_json=ana::portable::export_ground_truth(generated.ground_truth);
  auto truth=ana::portable::import_ground_truth(truth_json,instance);
  require(truth.fingerprint()==generated.ground_truth.fingerprint(),"ground truth round trip changed fingerprint");

  ana::task::DatasetManifest manifest;
  manifest.id="portable-dataset";manifest.dataset_version="0.6-test";
  manifest.development.push_back({generated.source_world.id(),generated.source_world.fingerprint()});
  auto manifest_copy=ana::portable::import_dataset_manifest(ana::portable::export_dataset_manifest(manifest));
  require(manifest_copy.fingerprint()==manifest.fingerprint(),"dataset manifest round trip changed fingerprint");

  bool rejected=false;
  try{(void)ana::portable::import_evidence_packet("{\"world_id\":\"w\",\"entities\":[],\"facts\":[],\"events\":[],\"revisions\":[],\"evidence\":[],\"unknown\":1}");}
  catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"typed importer accepted an unknown field");
  rejected=false;
  try{auto bad=truth_json;bad.insert(1,"\"task_instance_id\":\"duplicate\",");(void)ana::portable::import_ground_truth(bad);}
  catch(const std::exception&){rejected=true;}
  require(rejected,"typed importer accepted duplicate/malformed fields");
  std::cout<<"ANA-0.6 typed portable codecs passed\n";
  return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
