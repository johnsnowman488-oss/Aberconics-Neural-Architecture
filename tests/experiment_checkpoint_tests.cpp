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

int resume_child(const std::filesystem::path& root) {
    try {
        const auto continuation=ana::runtime::parse_checkpoint_continuation_json(
            read_all(root/"continuation.json"));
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
        auto manifest=make_manifest(master_seed,requests);
        const auto manifest_digest=ana::protocol::sha256_hex(
            ana::portable::export_dataset_manifest(manifest));
        auto config=make_config(root/"first-run");
        const auto context=ana::experiment::RunContext::capture(config,manifest_digest);
        const auto requests=schedule();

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

        // The real runner, not a fixture-authored metadata parser, consumes the continuation.
        config=make_config(root/"resumed-run");
        const auto resumed_context=ana::experiment::RunContext::capture(config,manifest_digest);
        ana::experiment::GeneratedTaskProvider resumed_provider(
            "wp20-scheduler-stream",resumed_context.source_revision,master_seed,manifest,
            ana::task::Split::Development,requests);
        ana::experiment::JsonlArtifactSink resumed_sink(config.output_directory);
        const auto completed=ana::experiment::ExperimentRunner{}.run_resumable(
            config,resumed_context,resumed_provider,architecture,evaluator,resumed_sink,continuation);
        require(completed.status==ana::experiment::RunStatus::Completed&&
                completed.examples_completed==2&&completed.predictions_written==1&&
                completed.evaluations_written==1&&resumed_provider.next_dispatch_index()==2,
                "production ExperimentRunner did not resume and complete the remaining task");
        const auto final_state=ana::runtime::parse_checkpoint_continuation_json(
            completed.continuation_metadata_json);
        require(final_state.next_encounter_sequence==3&&final_state.encounter_seeds.size()==2,
                "completed runner checkpoint does not describe the terminal provider cursor");
        const auto final_file=read_all(root/"resumed-run"/"scheduler_continuation.json");
        std::string final_file_content=final_file;
        if(!final_file_content.empty()&&final_file_content.back()=='\n')final_file_content.pop_back();
        require(final_file_content==completed.continuation_metadata_json,
                "resumed run did not persist its final continuation state");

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
