#include "ana_protocol.hpp"
#include "ana_portable.hpp"
#include "ana_task_generators.hpp"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace ana::protocol;
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
MatchedInput fixture_input(){
 return {"world-fp","task-fp","query-fp","evidence-fp","development",42,100,64u*1024u*1024u,1000000};
}
PortableRunArtifact fixture_artifact(){
 PortableRunArtifact a;a.run_id="protocol-smoke-001";a.source_revision="source-sha";
 a.config_fingerprint="config-fp";a.dataset_fingerprint="dataset-fp";a.condition_id="full_learning_disabled_ana";
 a.evaluator_version="ana-evaluator-v1";a.predictions_jsonl="{\"instance_id\":\"i1\",\"status\":\"resolved\"}\n";
 a.evaluations_jsonl="{\"instance_id\":\"i1\",\"exact_match\":true}\n";
 a.traces_jsonl="{\"instance_id\":\"i1\",\"trace\":\"trace-data\"}\n";
 a.checkpoint_json="{\"temporal\":{\"dimension\":2,\"state\":[0.25,0.5]}}";a.seal();return a;
}
}
int main(int argc,char**argv){
 try{
  if(argc==3&&std::string(argv[1])=="--verify"){
   auto a=PortableRunArtifact::read(argv[2]);
   a.require_replay_identity({"source-sha","config-fp","dataset-fp","full_learning_disabled_ana","ana-evaluator-v1"});
   require(a.checkpoint_json.find("dimension")!=std::string::npos,"checkpoint payload did not survive cross-process import");
   return 0;
  }
  const auto registry=ConditionRegistry::ana06_defaults();
  require(registry.all().size()==7,"ANA-0.6 registry must expose seven named no-learning conditions");
  require(registry.at("full_learning_disabled_ana").components==7u,"full ANA component mask mismatch");
  require(registry.at("flat_soe_only").applicability.at("f1_relational").find("not_applicable:")==0,
          "task-specific non-applicability rationale missing");
  require(registry.fingerprint()==ConditionRegistry::ana06_defaults().fingerprint(),"registry fingerprint is not stable");

  MatchedConditionSet matched;const auto input=fixture_input();
  for(const auto&entry:registry.all())matched.add(entry.second,input);
  std::vector<std::string> ids;for(const auto&entry:registry.all())ids.push_back(entry.first);
  matched.validate_complete(ids);require(matched.size()==7,"matched condition count mismatch");
  auto changed=input;changed.permitted_evidence_fingerprint="different-evidence";
  bool rejected=false;try{MatchedConditionSet bad;bad.add(registry.at(ids.front()),input);bad.add(registry.at(ids.back()),changed);}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"unequal evidence access was accepted as a matched comparison");
  rejected=false;try{auto learned=registry.at("full_learning_disabled_ana");learned.learning_enabled=true;learned.validate();}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"learning-enabled condition entered ANA-0.6 registry");
  rejected=false;try{auto forged=registry.at("full_learning_disabled_ana");forged.compute_budget+=1;MatchedConditionSet bad;bad.add(forged,input);}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"matched set accepted a registered ID with altered budget/provenance");
  rejected=false;try{auto forged=registry.at("full_learning_disabled_ana");forged.id="unregistered_condition";MatchedConditionSet bad;bad.add(forged,input);}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"matched set accepted an unregistered condition");
  rejected=false;try{auto incomplete=ids;incomplete.pop_back();matched.validate_complete(incomplete);}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"matched set accepted a partial registry as complete");

  rejected=false;try{auto invalid=registry.at("full_learning_disabled_ana");invalid.applicability["f5_unknown"]="applicable";invalid.validate();}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"condition registry accepted an unknown task-family applicability key");
  rejected=false;try{auto invalid=registry.at("full_learning_disabled_ana");invalid.query_budget=0;invalid.validate();}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"condition registry accepted an undeclared/zero query budget");
  rejected=false;try{auto invalid=registry.at("full_learning_disabled_ana");invalid.parameter_count="not_applicable";invalid.validate();}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"neural condition accepted a non-applicable parameter-count declaration");

  ana::task::GroundTruth truth;truth.task_instance_id="i-001";truth.status=ana::task::AnswerStatus::Resolved;
  truth.required_answers={{"project","p1"},{"manager","m1"}};
  truth.acceptable_witness_sets={{"w1","w2"},{"w1","w3"}};
  PredictionRecord p;p.run_id="r1";p.condition_id="full_learning_disabled_ana";p.instance_id="i-001";
  p.status=ana::task::AnswerStatus::Resolved;p.answers={{"project","p1"}};p.witness_ids={"w1","false-witness"};p.latency_nanoseconds=100;
  IndependentEvaluator evaluator;auto partial=evaluator.evaluate(p,truth);
  require(!partial.exact_match&&partial.answer_coverage==0.5,"partial answer coverage is incorrect");
  require(partial.witness_metric_applicable&&partial.witness_recall==0.5&&partial.false_witness_count==1,
          "supporting-witness metrics are incorrect");
  PredictionRecord exact=p;exact.answers=truth.required_answers;exact.witness_ids={"w1","w2"};
  auto complete=evaluator.evaluate(exact,truth);
  auto summary=evaluator.summarize({partial,complete});
  require(summary.examples==2&&summary.exact_matches==1,"exact-match aggregate is not reconstructable");
  require(summary.answer_elements==4&&summary.answer_elements_covered==3&&summary.answer_coverage==0.75,
          "answer-element aggregate denominators are incorrect");
  require(summary.witness_examples==2&&summary.witness_expected==4&&summary.witness_recalled==3&&summary.witness_recall==0.75,
          "witness recall aggregate/denominator is incorrect");
  require(summary.false_witnesses==1&&summary.witness_predictions==4&&summary.false_witness_rate==0.25,
          "false-witness aggregate is incorrect");

  // Family-specific evaluator checks use only the task's permitted packet and evaluator truth.
  auto f1=ana::task::generators::make_f1_relational(11,"metric-f1");
  PredictionRecord f1p;f1p.instance_id=f1.instance.id;f1p.world_id=f1.source_world.id();f1p.seed=11;
  f1p.status=f1.ground_truth.status;f1p.answers=f1.ground_truth.required_answers;
  f1p.witness_ids=f1.ground_truth.acceptable_witness_sets.front();
  auto f1r=evaluator.evaluate(f1p,f1.instance,f1.ground_truth);
  require(f1r.path_metric.applicable&&f1r.path_metric.examples==1&&f1r.path_metric.exact,"F1 typed two-hop path was not validated");
  auto broken_path=f1p;broken_path.witness_ids={f1.instance.permitted_input.evidence.front().id};
  const auto broken_path_record=evaluator.evaluate(broken_path,f1.instance,f1.ground_truth);
  require(!broken_path_record.path_metric.exact,"F1 evaluator accepted an incomplete witness path");

  auto f2=ana::task::generators::make_f2_temporal(12,"metric-f2");
  PredictionRecord f2p;f2p.instance_id=f2.instance.id;f2p.world_id=f2.source_world.id();f2p.seed=12;
  f2p.status=f2.ground_truth.status;f2p.answers=f2.ground_truth.required_answers;
  f2p.witness_ids=f2.ground_truth.acceptable_witness_sets.front();
  auto f2r=evaluator.evaluate(f2p,f2.instance,f2.ground_truth);
  require(f2r.temporal_metric.applicable&&f2r.temporal_metric.exact,"F2 half-open temporal validity was not scored");

  auto f3=ana::task::generators::make_f3_revision(13,"metric-f3",ana::world::RevisionOperation::Correct);
  PredictionRecord f3p;f3p.instance_id=f3.instance.id;f3p.world_id=f3.source_world.id();f3p.seed=13;
  f3p.status=f3.ground_truth.status;f3p.answers=f3.ground_truth.required_answers;
  f3p.witness_ids=f3.ground_truth.acceptable_witness_sets.front();
  auto f3r=evaluator.evaluate(f3p,f3.instance,f3.ground_truth);
  require(f3r.revision_metric.applicable&&f3r.revision_metric.exact,"F3 correction/supersession was not scored");

  auto f3retract=ana::task::generators::make_f3_revision(14,"metric-f3-retract",ana::world::RevisionOperation::Retract);
  PredictionRecord f3rp;f3rp.instance_id=f3retract.instance.id;f3rp.world_id=f3retract.source_world.id();f3rp.seed=14;
  f3rp.status=f3retract.ground_truth.status;
  f3rp.witness_ids={f3retract.instance.permitted_input.revisions.back().evidence_id};
  auto f3rr=evaluator.evaluate(f3rp,f3retract.instance,f3retract.ground_truth);
  require(f3rr.revision_metric.applicable&&f3rr.revision_metric.exact,
          "F3 no-match retraction did not require the decisive revision evidence");
  require(f3rr.false_witness_count==1&&f3rr.predicted_witness_count==1,
          "no-match false witness was not penalized");

  auto f4=ana::task::generators::make_f4_combined(15,"metric-f4");
  PredictionRecord f4p;f4p.instance_id=f4.instance.id;f4p.world_id=f4.source_world.id();f4p.seed=15;
  f4p.status=f4.ground_truth.status;f4p.answers=f4.ground_truth.required_answers;
  f4p.witness_ids=f4.ground_truth.acceptable_witness_sets.front();
  auto f4r=evaluator.evaluate(f4p,f4.instance,f4.ground_truth);
  require(f4r.path_metric.exact&&f4r.temporal_metric.exact&&f4r.revision_metric.exact,
          "F4 combined path/time/revision evidence was not validated");
  require(f4r.ambiguity_metric.applicable&&f4r.conflict_metric.applicable&&
          f4r.ambiguity_metric.examples==1&&f4r.conflict_metric.examples==1,
          "ambiguity/conflict classification metrics were not emitted");
  auto ambiguous_truth=truth;ambiguous_truth.status=ana::task::AnswerStatus::Ambiguous;
  auto ambiguous_prediction=p;ambiguous_prediction.status=ana::task::AnswerStatus::Ambiguous;
  const auto ambiguity=evaluator.evaluate(ambiguous_prediction,ambiguous_truth);
  require(ambiguity.ambiguity_metric.true_positive==1&&ambiguity.ambiguity_metric.recall==1.0,
          "ambiguity precision/recall classification is incorrect");
  auto conflict_truth=truth;conflict_truth.status=ana::task::AnswerStatus::Conflict;
  auto conflict_prediction=p;conflict_prediction.status=ana::task::AnswerStatus::Conflict;
  const auto conflict=evaluator.evaluate(conflict_prediction,conflict_truth);
  require(conflict.conflict_metric.true_positive==1&&conflict.conflict_metric.recall==1.0,
          "conflict precision/recall classification is incorrect");
  const auto classification_summary=evaluator.summarize({ambiguity,conflict});
  require(classification_summary.ambiguity_metric.examples==2&&classification_summary.ambiguity_metric.exact_rate==1.0&&
          classification_summary.conflict_metric.examples==2&&classification_summary.conflict_metric.exact_rate==1.0,
          "ambiguity/conflict aggregate denominators or exact rates are not reconstructable");
  const auto component_summary=evaluator.summarize({f4r});
  require(component_summary.temporal_executions==0&&component_summary.relational_executions==0&&component_summary.neural_executions==0,
          "component execution diagnostics do not preserve actual per-example flags");
  require(component_summary.path_metric.examples==1&&component_summary.temporal_metric.examples==1&&component_summary.revision_metric.examples==1&&
          component_summary.path_metric.exact_rate==1.0&&component_summary.temporal_metric.exact_rate==1.0&&component_summary.revision_metric.exact_rate==1.0,
          "family metric example denominators/exact rates are not reconstructable");
  auto missing_f4=f4p;missing_f4.output_present=false;
  const auto missing_f4_record=evaluator.evaluate(missing_f4,f4.instance,f4.ground_truth);
  require(missing_f4_record.path_metric.exact_rate==0.0&&missing_f4_record.temporal_metric.exact_rate==0.0&&
          missing_f4_record.revision_metric.exact_rate==0.0,
          "missing output received family-specific exact credit");

  auto timeout=f1p;timeout.timed_out=true;
  const auto timeout_record=evaluator.evaluate(timeout,f1.ground_truth);
  require(!timeout_record.exact_match&&timeout_record.timed_out,"timeout was scored as a successful answer");
  auto paired_left=std::vector<EvaluationRecord>{f1r,f2r};
  auto paired_right=paired_left;paired_right[0].exact_match=false;
  const auto paired=evaluator.summarize_paired(paired_left,paired_right);
  require(paired.paired_worlds==2&&paired.mean_exact_match_difference==0.5,
          "paired per-world comparison was not reconstructed");
  rejected=false;try{auto unpaired=paired_right;unpaired[0].instance_id="different-instance";evaluator.summarize_paired(paired_left,unpaired);}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"paired evaluator silently dropped an unmatched instance");

  PredictionRecord missing=p;missing.output_present=false;
  require(evaluator.evaluate(missing,truth).missing_output,"missing output was not explicitly scored");
  ana::task::GroundTruth no_answer;no_answer.task_instance_id="empty-instance";
  no_answer.status=ana::task::AnswerStatus::InsufficientEvidence;no_answer.evaluator_rationale="no admissible evidence";
  PredictionRecord empty_missing;empty_missing.instance_id="empty-instance";empty_missing.output_present=false;
  require(evaluator.evaluate(empty_missing,no_answer).answer_coverage==0.0,
          "missing output received full coverage on an empty-answer task");

  const auto root=argc>1?std::filesystem::path(argv[1]):std::filesystem::temp_directory_path()/"ana-wp11-13-protocol";
  std::filesystem::remove_all(root);std::filesystem::create_directories(root);
  const auto path=root/"portable-run.json";auto artifact=fixture_artifact();artifact.write(path);
  auto imported=PortableRunArtifact::read(path);
  imported.require_replay_identity({"source-sha","config-fp","dataset-fp","full_learning_disabled_ana","ana-evaluator-v1"});
  require(imported.canonical_json()==artifact.canonical_json(),"canonical artifact round trip changed bytes");
  const std::string command=std::string("\"")+argv[0]+"\" --verify \""+path.string()+"\"";
  require(std::system(command.c_str())==0,"separate-process artifact import/replay verification failed");
  rejected=false;try{imported.require_replay_identity({"other-source","config-fp","dataset-fp","full_learning_disabled_ana","ana-evaluator-v1"});}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"replay accepted a source revision mismatch");
  const auto corrupt_path=root/"corrupt.json";std::ofstream corrupt(corrupt_path,std::ios::binary|std::ios::trunc);corrupt<<artifact.canonical_json().substr(0,artifact.canonical_json().size()-12);corrupt.close();
  rejected=false;try{(void)PortableRunArtifact::read(corrupt_path);}catch(const std::exception&){rejected=true;}
  require(rejected,"truncated artifact was accepted");

  ana::task::DatasetManifest manifest;manifest.id="protocol-dataset";manifest.dataset_version="0.6";
  manifest.development.push_back({f1.source_world.id(),f1.source_world.fingerprint()});
  auto typed=fixture_artifact();typed.dataset_fingerprint=manifest.fingerprint();
  typed.dataset_manifest_json=ana::portable::export_dataset_manifest(manifest);
  typed.task_instances_jsonl=ana::portable::export_task_instance(f1.instance)+"\n";
  typed.evidence_packets_jsonl=ana::portable::export_evidence_packet(f1.instance.permitted_input)+"\n";
  typed.ground_truth_jsonl=ana::portable::export_ground_truth(f1.ground_truth)+"\n";
  typed.seal();
  auto typed_imported=PortableRunArtifact::parse(typed.canonical_json());
  require(typed_imported.schema_version==2&&typed_imported.task_instances_jsonl==typed.task_instances_jsonl,
          "typed task payload did not survive sealed artifact import");
  const auto typed_path=root/"portable-task-run.json";typed.write(typed_path);
  const auto typed_file=PortableRunArtifact::read(typed_path);
  require(typed_file.dataset_manifest_json==typed.dataset_manifest_json&&
          typed_file.evidence_packets_jsonl==typed.evidence_packets_jsonl&&typed_file.ground_truth_jsonl==typed.ground_truth_jsonl,
          "typed portable run artifact file import changed payloads");
  rejected=false;try{auto bad_typed=typed;bad_typed.dataset_fingerprint="wrong-manifest-fingerprint";bad_typed.seal();}catch(const std::invalid_argument&){rejected=true;}
  require(rejected,"typed artifact accepted a manifest/run fingerprint mismatch");
  auto legacy=fixture_artifact();legacy.schema_version=1;legacy.seal();
  auto migrated=PortableRunArtifact::parse(legacy.canonical_json());
  require(migrated.schema_version==2&&migrated.checkpoint_json==legacy.checkpoint_json,
          "legacy v1 artifact did not migrate to v2");

  std::cout<<"ANA-0.6 WP-11/12/13 integrated protocol checks passed\n";
  return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}
}
