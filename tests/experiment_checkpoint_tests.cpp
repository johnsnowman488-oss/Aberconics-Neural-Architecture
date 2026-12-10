#include "ana_experiment_scheduler.hpp"

#include "ana_portable.hpp"
#include "ana_protocol.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
void require(bool condition,const char* message) {
    if(!condition)throw std::runtime_error(message);
}
std::string read_all(const std::filesystem::path& path) {
    std::ifstream input(path,std::ios::binary);
    if(!input)throw std::runtime_error("cannot read test output artifact");
    std::ostringstream out;out<<input.rdbuf();return out.str();
}
class EchoArchitecture final : public ana::experiment::ArchitectureAdapter {
public:
    ana::experiment::Prediction execute(const ana::experiment::TaskInput& input) override {
        return {input.instance_id,"resolved","{\"input_fingerprint\":\""+
            input.input_fingerprint+"\",\"dispatch_seed\":"+std::to_string(input.dispatch_seed)+"}"};
    }
};
class FixtureEvaluator final : public ana::experiment::Evaluator {
public:
    ana::experiment::Evaluation evaluate(const std::string& id,
        const ana::experiment::Prediction& prediction) override {
        return {id,"{\"accepted\":"+std::string(prediction.status=="resolved"?"true":"false")+"}"};
    }
};
std::vector<ana::experiment::GeneratedTaskScheduleEntry> schedule() {
    return {
        {ana::task::TaskFamily::F1Relational,"scheduler-world-1"},
        {ana::task::TaskFamily::F2Temporal,"scheduler-world-2"}
    };
}
ana::task::DatasetManifest make_manifest(std::uint64_t master_seed,
    const std::vector<ana::experiment::GeneratedTaskScheduleEntry>& requests) {
    ana::task::DatasetManifest manifest;
    manifest.id="wp20-scheduler-dataset";
    manifest.dataset_version="1";
    for(std::size_t index=0;index<requests.size();++index) {
        const auto& request=requests[index];
        const auto seed=ana::experiment::GeneratedTaskProvider::derive_encounter_seed(
            master_seed,index+1,request.family,request.world_id,request.revision_scenario);
        std::string fingerprint;
        switch(request.family) {
        case ana::task::TaskFamily::F1Relational:
            fingerprint=ana::task::generators::make_f1_relational(seed,request.world_id).source_world.fingerprint();break;
        case ana::task::TaskFamily::F2Temporal:
            fingerprint=ana::task::generators::make_f2_temporal(seed,request.world_id).source_world.fingerprint();break;
        case ana::task::TaskFamily::F3Revision:
            fingerprint=ana::task::generators::make_f3_revision(seed,request.world_id,request.revision_scenario).source_world.fingerprint();break;
        case ana::task::TaskFamily::F4Combined:
            fingerprint=ana::task::generators::make_f4_combined(seed,request.world_id).source_world.fingerprint();break;
        }
        manifest.development.push_back({request.world_id,fingerprint});
    }
    std::sort(manifest.development.begin(),manifest.development.end(),
        [](const auto& a,const auto& b){return a.world_id<b.world_id;});
    manifest.validate();
    return manifest;
}
ana::experiment::ExperimentConfig make_config(const std::filesystem::path& output) {
    ana::experiment::ExperimentConfig config;
    config.run_id="wp20-generated-scheduler-run";
    config.output_directory=output.string();
    config.task_provider_id="ana-generated-task-provider-v1";
    config.architecture_condition_id="semantic-aware-fixed-weight-condition";
    config.evaluator_id="independent-scheduler-fixture-evaluator";
    config.seed=93017;
    config.expected_examples=2;
    return config;
}
}

ana::runtime::DevelopmentalCheckpointManifest persist_scheduler_checkpoint(
    const std::filesystem::path& root,
    const ana::experiment::RunContext& context,
    const std::string& continuation_json) {
    const auto continuation=ana::runtime::parse_checkpoint_continuation_json(continuation_json);
    ana::runtime::DevelopmentalCheckpointManifest manifest;
    manifest.checkpoint_id="wp20-scheduler-checkpoint-1";
    manifest.source_revision=context.source_revision;
    manifest.architecture_version="ana-0.7-scheduler-fixture-v1";
    manifest.parameter_version="ana-0.6-fixed-weights-v1";
    manifest.config_fingerprint=context.config_fingerprint;
    manifest.condition_id=continuation.condition_id;
    manifest.experience_ledger_digest=ana::protocol::sha256_hex("scheduler-fixture-experience-lineage");
    manifest.integration_ledger_digest=ana::protocol::sha256_hex("scheduler-fixture-integration-lineage");
    manifest.history_index_digest=ana::protocol::sha256_hex("scheduler-fixture-history-index");
    manifest.hlg_source_revision="scheduler-fixture-hlg-source";
    std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput> sections;
    for(const auto& name:ana::runtime::DevelopmentalCheckpointStore::required_sections()) {
        if(name=="optimizer_state") {
            sections.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{
                ana::runtime::CheckpointSectionAvailability::NotApplicable,
                "{\"status\":\"NOT_PRESENT_LEARNING_DISABLED\"}"});
        } else if(name=="rng_continuation") {
            sections.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{
                ana::runtime::CheckpointSectionAvailability::Available,continuation_json});
        } else {
            sections.emplace(name,ana::runtime::DevelopmentalCheckpointSectionInput{
                ana::runtime::CheckpointSectionAvailability::Unavailable,
                std::string("NOT_CAPTURED_BY_SCHEDULER_FIXTURE:")+name});
        }
    }
    ana::runtime::DevelopmentalCheckpointStore store(root/"checkpoint-store");
    return store.commit(std::move(manifest),sections);
}

int resume_child(const std::filesystem::path& root) {
    try {
        ana::runtime::DevelopmentalCheckpointStore checkpoint_store(root/"checkpoint-store");
        const auto checkpoint_manifest=checkpoint_store.load_manifest("wp20-scheduler-checkpoint-1");
        const auto continuation=ana::runtime::parse_checkpoint_continuation_json(
            checkpoint_store.read_payload(checkpoint_manifest,"rng_continuation"));
        constexpr std::uint64_t master_seed=93017;
        const auto requests=schedule();
        const auto manifest=make_manifest(master_seed,requests);
        const auto manifest_digest=ana::protocol::sha256_hex(
            ana::portable::export_dataset_manifest(manifest));
        auto config=make_config(root/"child-resumed-run");
        const auto context=ana::experiment::RunContext::capture(config,manifest_digest);
        ana::experiment::GeneratedTaskProvider provider(
            "wp20-scheduler-stream",context.source_revision,master_seed,manifest,
            ana::task::Split::Development,requests);
        EchoArchitecture architecture;
        FixtureEvaluator evaluator;
        ana::experiment::JsonlArtifactSink sink(config.output_directory);
        const auto result=ana::experiment::ExperimentRunner{}.run_resumable(
            config,context,provider,architecture,evaluator,sink,continuation);
        std::ofstream report(root/"child-result.txt",std::ios::binary|std::ios::trunc);
        if(!report)throw std::runtime_error("cannot write child continuation report");
        report<<ana::experiment::run_status_name(result.status)<<'\n'
              <<result.examples_completed<<'\n'<<result.predictions_written<<'\n'
              <<result.evaluations_written<<'\n'<<provider.next_dispatch_index()<<'\n';
        report.close();
        if(!report)throw std::runtime_error("failed writing child continuation report");
        return result.status==ana::experiment::RunStatus::Completed?0:1;
    } catch(const std::exception& error) {
        std::cerr<<"scheduler child process: "<<error.what()<<'\n';
        return 1;
    }
}

int main(int argc,char** argv) {
    if(argc==3&&std::string(argv[1])=="--resume-child")
        return resume_child(std::filesystem::path(argv[2]));
    try {
        const std::filesystem::path root=argc>1?argv[1]:"wp20-scheduler-test";
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);
        constexpr std::uint64_t master_seed=93017;
        const auto requests=schedule();
        auto manifest=make_manifest(master_seed,requests);
        const auto manifest_digest=ana::protocol::sha256_hex(
            ana::portable::export_dataset_manifest(manifest));
        auto config=make_config(root/"first-run");
        const auto context=ana::experiment::RunContext::capture(config,manifest_digest);

        ana::experiment::GeneratedTaskProvider interrupted_provider(
            "wp20-scheduler-stream",context.source_revision,master_seed,manifest,
            ana::task::Split::Development,requests);
        EchoArchitecture architecture;
        FixtureEvaluator evaluator;
        ana::experiment::JsonlArtifactSink first_sink(config.output_directory);
        const auto interrupted=ana::experiment::ExperimentRunner{}.run_resumable(
            config,context,interrupted_provider,architecture,evaluator,first_sink,
            std::nullopt,[&]{return interrupted_provider.next_dispatch_index()>=1;});
        require(interrupted.status==ana::experiment::RunStatus::Interrupted,
                "scheduler did not stop at the requested committed boundary");
        require(interrupted.examples_completed==1&&interrupted.predictions_written==1&&
                interrupted.evaluations_written==1,
                "scheduler did not persist exactly one completed encounter before interruption");
        require(!interrupted.continuation_metadata_json.empty(),
                "runner did not return canonical continuation metadata");
        const auto continuation=ana::runtime::parse_checkpoint_continuation_json(
            interrupted.continuation_metadata_json);
        require(continuation.next_encounter_sequence==2&&continuation.encounter_seeds.size()==1&&
                continuation.encounter_seeds.front().encounter_sequence==1&&
                continuation.global_rng_state_available==false,
                "continuation metadata does not bind next dispatch and deterministic seed lineage");
        auto saved_continuation=read_all(root/"first-run"/"scheduler_continuation.json");
        if(!saved_continuation.empty()&&saved_continuation.back()=='\n')saved_continuation.pop_back();
        require(saved_continuation==interrupted.continuation_metadata_json,
                "artifact sink did not durably write the same continuation metadata returned by runner");

        // Compare a cleanly restored provider's next dispatch with an uninterrupted control.
        ana::experiment::GeneratedTaskProvider control_provider(
            "wp20-scheduler-stream",context.source_revision,master_seed,manifest,
            ana::task::Split::Development,requests);
        ana::experiment::TaskInput control_first,control_next;
        require(control_provider.next(control_first),"control provider omitted first task");
        control_provider.acknowledge_completed(control_first);
        require(control_provider.next(control_next),"control provider omitted second task");
        ana::experiment::GeneratedTaskProvider restored_probe(
            "wp20-scheduler-stream",context.source_revision,master_seed,manifest,
            ana::task::Split::Development,requests);
        restored_probe.restore_scheduler_state(
            continuation.scheduler_state_payload,continuation.encounter_seeds);
        ana::experiment::TaskInput restored_next;
        require(restored_probe.next(restored_next),"restored provider omitted next scheduled task");
        require(restored_next.instance_id==control_next.instance_id&&
                restored_next.payload==control_next.payload&&
                restored_next.input_fingerprint==control_next.input_fingerprint&&
                restored_next.dispatch_seed==control_next.dispatch_seed,
                "clean-process scheduler restore diverged from uninterrupted task/input/seed");

        // Commit the runner-produced cursor inside an immutable WP-20 checkpoint.
        // The child process must retrieve the rng_continuation payload through the store API.
        const auto scheduler_checkpoint=persist_scheduler_checkpoint(
            root,context,interrupted.continuation_metadata_json);
        ana::runtime::DevelopmentalCheckpointStore checkpoint_store(root/"checkpoint-store");
        checkpoint_store.verify(scheduler_checkpoint);
        require(!scheduler_checkpoint.restorable(),
                "scheduler-only checkpoint fixture incorrectly claims all production sections are available");
        require(checkpoint_store.read_payload(scheduler_checkpoint,"rng_continuation")==
                    interrupted.continuation_metadata_json,
                "WP-20 checkpoint store did not preserve the exact runner continuation payload");
        const auto executable=std::filesystem::absolute(argv[0]).string();
        const auto child_root=std::filesystem::absolute(root).string();
        const std::string child_command="\""+executable+"\" --resume-child \""+child_root+"\"";
        require(std::system(child_command.c_str())==0,
                "clean child process failed to restore and run production scheduler continuation");
        std::ifstream report(root/"child-result.txt",std::ios::binary);
        std::string child_status,examples_text,predictions_text,evaluations_text,cursor_text;
        std::getline(report,child_status);std::getline(report,examples_text);
        std::getline(report,predictions_text);std::getline(report,evaluations_text);
        std::getline(report,cursor_text);
        require(report.good()||report.eof(),"could not read clean-process continuation report");
        require(child_status=="completed"&&examples_text=="2"&&predictions_text=="1"&&
                evaluations_text=="1"&&cursor_text=="2",
                "clean child process did not complete exactly the remaining scheduled task");
        const auto child_predictions=read_all(root/"child-resumed-run"/"predictions.jsonl");
        require(child_predictions.find(control_next.instance_id)!=std::string::npos&&
                child_predictions.find(control_next.input_fingerprint)!=std::string::npos&&
                child_predictions.find(std::to_string(control_next.dispatch_seed))!=std::string::npos,
                "child-process dispatch differs from uninterrupted task identity/input fingerprint/seed");
        auto final_file=read_all(root/"child-resumed-run"/"scheduler_continuation.json");
        if(!final_file.empty()&&final_file.back()=='\n')final_file.pop_back();
        const auto final_state=ana::runtime::parse_checkpoint_continuation_json(final_file);
        require(final_state.next_encounter_sequence==3&&final_state.encounter_seeds.size()==2,
                "completed child-process checkpoint does not describe the terminal provider cursor");

        // A source/split mismatch is rejected before artifacts begin and before task dispatch.
        auto incompatible=continuation;
        incompatible.split_manifest_digest=std::string(64,'0');
        ana::experiment::GeneratedTaskProvider rejected_provider(
            "wp20-scheduler-stream",context.source_revision,master_seed,manifest,
            ana::task::Split::Development,requests);
        auto rejected_config=make_config(root/"rejected-run");
        const auto rejected_context=ana::experiment::RunContext::capture(rejected_config,manifest_digest);
        ana::experiment::JsonlArtifactSink rejected_sink(rejected_config.output_directory);
        const auto rejected=ana::experiment::ExperimentRunner{}.run_resumable(
            rejected_config,rejected_context,rejected_provider,architecture,evaluator,
            rejected_sink,incompatible);
        require(rejected.status==ana::experiment::RunStatus::Failed&&
                rejected_provider.next_dispatch_index()==0&&
                !std::filesystem::exists(root/"rejected-run"/"predictions.jsonl"),
                "scheduler accepted an incompatible split manifest or dispatched before validation");

        // A different ordered schedule must be rejected even with the same dataset and split.
        auto changed_requests=requests;
        std::swap(changed_requests[0].family,changed_requests[1].family);
        auto changed_manifest=make_manifest(master_seed,changed_requests);
        const auto changed_manifest_digest=ana::protocol::sha256_hex(
            ana::portable::export_dataset_manifest(changed_manifest));
        ana::experiment::GeneratedTaskProvider wrong_schedule(
            "wp20-scheduler-stream",context.source_revision,master_seed,changed_manifest,
            ana::task::Split::Development,changed_requests);
        auto changed_state=continuation;
        changed_state.dataset_manifest_digest=changed_manifest_digest;
        changed_state.split_manifest_digest=ana::protocol::sha256_hex(
            "ANA_SPLIT_MANIFEST_V1\ndevelopment\n"+
            changed_manifest.development[0].world_id+"\t"+
            changed_manifest.development[0].world_fingerprint+"\n"+
            changed_manifest.development[1].world_id+"\t"+
            changed_manifest.development[1].world_fingerprint+"\n");
        // Keep the original scheduler payload/digest: its ordered schedule fingerprint
        // must fail closed even when the outer dataset/split identity fields are replaced.
        changed_state.scheduler_state_digest=ana::protocol::sha256_hex(changed_state.scheduler_state_payload);
        ana::experiment::JsonlArtifactSink wrong_schedule_sink(root/"wrong-schedule");
        auto changed_context=ana::experiment::RunContext::capture(rejected_config,changed_manifest_digest);
        const auto wrong_schedule_result=ana::experiment::ExperimentRunner{}.run_resumable(
            rejected_config,changed_context,wrong_schedule,architecture,evaluator,
            wrong_schedule_sink,changed_state);
        require(wrong_schedule_result.status==ana::experiment::RunStatus::Failed&&
                wrong_schedule.next_dispatch_index()==0,
                "scheduler accepted a different ordered task schedule on restore");

        std::filesystem::remove_all(root);
        std::cout<<"ANA-0.7 WP-20 production scheduler continuation tests passed\n";
        return 0;
    } catch(const std::exception& error) {
        std::cerr<<error.what()<<'\n';
        return 1;
    }
}
