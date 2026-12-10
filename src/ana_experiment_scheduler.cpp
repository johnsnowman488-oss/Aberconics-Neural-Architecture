#include "ana_experiment_scheduler.hpp"

#include "ana_json_internal.hpp"
#include "ana_portable.hpp"
#include "ana_protocol.hpp"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <limits>
#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif
#include <stdexcept>
#include <utility>

namespace ana::experiment {
namespace {
std::string json_quote(const std::string& value) {
    std::string out="\"";
    for(const unsigned char c:value) {
        switch(c) {
        case '"':out+="\\\"";break;
        case '\\':out+="\\\\";break;
        case '\b':out+="\\b";break;
        case '\f':out+="\\f";break;
        case '\n':out+="\\n";break;
        case '\r':out+="\\r";break;
        case '\t':out+="\\t";break;
        default:
            if(c<0x20) {
                static const char hex[]="0123456789abcdef";
                out+="\\u00";out.push_back(hex[c>>4]);out.push_back(hex[c&15]);
            } else out.push_back(static_cast<char>(c));
        }
    }
    out.push_back('"');return out;
}
const std::vector<ana::task::WorldPartition>& partitions_for(
    const ana::task::DatasetManifest& manifest,ana::task::Split split) {
    switch(split) {
    case ana::task::Split::Development:return manifest.development;
    case ana::task::Split::Validation:return manifest.validation;
    case ana::task::Split::HeldOut:return manifest.held_out;
    }
    throw std::invalid_argument("unknown task split");
}
std::string split_fingerprint(const ana::task::DatasetManifest& manifest,ana::task::Split split) {
    auto partitions=partitions_for(manifest,split);
    std::sort(partitions.begin(),partitions.end(),[](const auto& a,const auto& b) {
        return a.world_id==b.world_id?a.world_fingerprint<b.world_fingerprint:a.world_id<b.world_id;
    });
    std::string canonical="ANA_SPLIT_MANIFEST_V1\n";
    canonical+=ana::task::split_name(split);canonical.push_back('\n');
    for(const auto& partition:partitions) {
        canonical+=partition.world_id;canonical.push_back('\t');
        canonical+=partition.world_fingerprint;canonical.push_back('\n');
    }
    return ana::protocol::sha256_hex(canonical);
}
std::string json_string(const ana::detail::JsonValue& root,const char* key) {
    return root.at(key).string();
}
std::uint64_t json_u64(const ana::detail::JsonValue& root,const char* key) {
    return root.at(key).u64();
}
}
GeneratedTaskProvider::GeneratedTaskProvider(std::string stream_id,std::string source_revision,
    std::uint64_t master_seed,ana::task::DatasetManifest dataset_manifest,ana::task::Split split,
    std::vector<GeneratedTaskScheduleEntry> schedule,std::string provider_id)
    :stream_id_(std::move(stream_id)),source_revision_(std::move(source_revision)),
     provider_id_(std::move(provider_id)),master_seed_(master_seed),
     dataset_manifest_(std::move(dataset_manifest)),split_(split),schedule_(std::move(schedule)) {
    if(stream_id_.empty()||source_revision_.empty()||provider_id_.empty()||schedule_.empty())
        throw std::invalid_argument("generated task provider requires stream/source/provider identity and a non-empty schedule");
    dataset_manifest_.validate();
    auto sort_partitions=[](std::vector<ana::task::WorldPartition>& values) {
        std::sort(values.begin(),values.end(),[](const auto& a,const auto& b) {
            return a.world_id==b.world_id?a.world_fingerprint<b.world_fingerprint:a.world_id<b.world_id;
        });
    };
    sort_partitions(dataset_manifest_.development);
    sort_partitions(dataset_manifest_.validation);
    sort_partitions(dataset_manifest_.held_out);
    dataset_manifest_digest_=ana::protocol::sha256_hex(
        ana::portable::export_dataset_manifest(dataset_manifest_));
    split_manifest_digest_=split_fingerprint(dataset_manifest_,split_);
    for(std::size_t i=0;i<schedule_.size();++i) {
        const auto& entry=schedule_[i];
        if(entry.world_id.empty())throw std::invalid_argument("generated task schedule contains an empty world ID");
        const auto& partitions=partitions_for(dataset_manifest_,split_);
        const auto found=std::find_if(partitions.begin(),partitions.end(),[&](const auto& item) {
            return item.world_id==entry.world_id;
        });
        if(found==partitions.end())
            throw std::invalid_argument("generated task schedule references a world outside the selected dataset split");
        // Validate each descriptor against the actual deterministic generator output.
        const auto generated=materialize(i);
        validate_schedule_entry(i,generated);
    }
    schedule_digest_=schedule_fingerprint();
}
std::uint64_t GeneratedTaskProvider::derive_encounter_seed(std::uint64_t master_seed,
    std::uint64_t encounter_sequence,ana::task::TaskFamily family,const std::string& world_id,
    ana::world::RevisionOperation revision_scenario) {
    if(encounter_sequence==0||world_id.empty())
        throw std::invalid_argument("deterministic task seed requires an encounter sequence and world identity");
    std::uint64_t hash=14695981039346656037ull;
    const auto add=[&](const std::string& value) {
        for(const unsigned char c:value) {hash^=c;hash*=1099511628211ull;}
        hash^=0xffu;hash*=1099511628211ull;
    };
    add(std::to_string(master_seed));
    add(std::to_string(encounter_sequence));
    add(ana::task::task_family_name(family));
    add(world_id);
    add(std::to_string(static_cast<unsigned>(revision_scenario)));
    return hash;
}
std::uint64_t GeneratedTaskProvider::derive_seed(std::size_t index) const {
    const auto& entry=schedule_.at(index);
    return derive_encounter_seed(master_seed_,static_cast<std::uint64_t>(index)+1,
                                 entry.family,entry.world_id,entry.revision_scenario);
}
std::string GeneratedTaskProvider::schedule_fingerprint() const {
    std::string canonical="ANA_GENERATED_TASK_SCHEDULE_V1\n";
    for(const auto& entry:schedule_) {
        canonical+=ana::task::task_family_name(entry.family);canonical.push_back('\t');
        canonical+=entry.world_id;canonical.push_back('\t');
        canonical+=std::to_string(static_cast<unsigned>(entry.revision_scenario));canonical.push_back('\n');
    }
    return ana::protocol::sha256_hex(canonical);
}
ana::task::generators::GeneratedTask GeneratedTaskProvider::materialize(std::size_t index) const {
    if(index>=schedule_.size())throw std::out_of_range("generated task schedule index is out of range");
    const auto& entry=schedule_[index];const auto seed=derive_seed(index);
    switch(entry.family) {
    case ana::task::TaskFamily::F1Relational:
        return ana::task::generators::make_f1_relational(seed,entry.world_id);
    case ana::task::TaskFamily::F2Temporal:
        return ana::task::generators::make_f2_temporal(seed,entry.world_id);
    case ana::task::TaskFamily::F3Revision:
        return ana::task::generators::make_f3_revision(seed,entry.world_id,entry.revision_scenario);
    case ana::task::TaskFamily::F4Combined:
        return ana::task::generators::make_f4_combined(seed,entry.world_id);
    }
    throw std::invalid_argument("unknown task family in generated task schedule");
}
void GeneratedTaskProvider::validate_schedule_entry(
    std::size_t index,const ana::task::generators::GeneratedTask& generated) const {
    const auto& entry=schedule_.at(index);
    if(generated.source_world.id()!=entry.world_id)
        throw std::invalid_argument("task generator returned a different world identity than the schedule");
    dataset_manifest_.validate_task(generated.instance,generated.source_world);
    if(dataset_manifest_.split_for_world(entry.world_id)!=split_)
        throw std::invalid_argument("task provider generated a task outside the selected split");
    const auto& partitions=partitions_for(dataset_manifest_,split_);
    const auto found=std::find_if(partitions.begin(),partitions.end(),[&](const auto& item) {
        return item.world_id==entry.world_id;
    });
    if(found==partitions.end()||found->world_fingerprint!=generated.source_world.fingerprint())
        throw std::invalid_argument("generated world fingerprint differs from the selected split manifest");
}
bool GeneratedTaskProvider::next(TaskInput& input) {
    if(pending_) {input=*pending_;return true;}
    if(cursor_>=schedule_.size())return false;
    auto generated=materialize(static_cast<std::size_t>(cursor_));
    validate_schedule_entry(static_cast<std::size_t>(cursor_),generated);
    const auto payload=ana::portable::export_task_instance(generated.instance);
    TaskInput candidate;
    candidate.instance_id=generated.instance.id;
    candidate.payload=payload;
    candidate.dispatch_seed=derive_seed(static_cast<std::size_t>(cursor_));
    candidate.input_fingerprint=ana::protocol::sha256_hex(payload);
    pending_=candidate;
    input=candidate;
    return true;
}
void GeneratedTaskProvider::acknowledge_completed(const TaskInput& input) {
    if(!pending_||input.instance_id!=pending_->instance_id||
       input.dispatch_seed!=pending_->dispatch_seed||
       input.input_fingerprint!=pending_->input_fingerprint||
       ana::protocol::sha256_hex(input.payload)!=input.input_fingerprint)
        throw std::invalid_argument("task acknowledgement does not match the pending deterministic dispatch");
    encounter_seeds_.push_back({cursor_+1,pending_->instance_id,pending_->dispatch_seed});
    ++cursor_;pending_.reset();
}
std::string GeneratedTaskProvider::scheduler_state_payload() const {
    return "{\"schema_version\":1,\"stream_id\":"+json_quote(stream_id_)+
       ",\"provider_id\":"+json_quote(provider_id_)+
       ",\"generator_version\":"+json_quote(generator_version())+
       ",\"source_revision\":"+json_quote(source_revision_)+
       ",\"dataset_manifest_digest\":"+json_quote(dataset_manifest_digest_)+
       ",\"split_manifest_digest\":"+json_quote(split_manifest_digest_)+
       ",\"schedule_digest\":"+json_quote(schedule_digest_)+
       ",\"split\":"+json_quote(ana::task::split_name(split_))+
       ",\"master_seed\":"+std::to_string(master_seed_)+
       ",\"cursor\":"+std::to_string(cursor_)+"}";
}
void GeneratedTaskProvider::restore_scheduler_state(
    const std::string& payload,
    const std::vector<ana::runtime::CheckpointEncounterSeed>& encounter_seeds) {
    const auto root=ana::detail::parse_json_value(payload);
    static const std::vector<std::string> keys={
        "schema_version","stream_id","provider_id","generator_version","source_revision",
        "dataset_manifest_digest","split_manifest_digest","schedule_digest","split","master_seed","cursor"};
    if(root.type!=ana::detail::JsonValue::Type::Object||root.object.size()!=keys.size())
        throw std::invalid_argument("scheduler continuation payload has an unexpected schema");
    for(const auto& key:keys)if(root.find(key)==nullptr)
        throw std::invalid_argument("scheduler continuation payload is missing "+key);
    if(json_u64(root,"schema_version")!=1||
       json_string(root,"stream_id")!=stream_id_||
       json_string(root,"provider_id")!=provider_id_||
       json_string(root,"generator_version")!=generator_version()||
       json_string(root,"source_revision")!=source_revision_||
       json_string(root,"dataset_manifest_digest")!=dataset_manifest_digest_||
       json_string(root,"split_manifest_digest")!=split_manifest_digest_||
       json_string(root,"schedule_digest")!=schedule_digest_||
       json_string(root,"split")!=ana::task::split_name(split_)||
       json_u64(root,"master_seed")!=master_seed_)
        throw std::invalid_argument("scheduler continuation identities differ from the active task provider");
    const auto cursor=json_u64(root,"cursor");
    if(cursor>schedule_.size()||cursor!=encounter_seeds.size())
        throw std::invalid_argument("scheduler cursor does not match the deterministic encounter seed ledger");
    for(std::size_t i=0;i<encounter_seeds.size();++i) {
        const auto generated=materialize(i);
        validate_schedule_entry(i,generated);
        const auto& recorded=encounter_seeds[i];
        if(recorded.encounter_sequence!=i+1||
           recorded.task_id!=generated.instance.id||
           recorded.seed!=derive_seed(i))
            throw std::invalid_argument("checkpoint encounter seed lineage differs from regenerated task schedule");
    }
    cursor_=cursor;encounter_seeds_=encounter_seeds;pending_.reset();
}

namespace {
using SchedulerClock=std::chrono::steady_clock;
std::uint64_t scheduler_elapsed_ns(SchedulerClock::time_point start,SchedulerClock::time_point end) {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(end-start).count());
}
std::uint64_t scheduler_process_peak_rss_bytes() {
#if defined(__unix__) || defined(__APPLE__)
    rusage usage{};
    if(getrusage(RUSAGE_SELF,&usage)!=0)return 0;
#if defined(__APPLE__)
    return static_cast<std::uint64_t>(usage.ru_maxrss);
#else
    return static_cast<std::uint64_t>(usage.ru_maxrss)*1024u;
#endif
#else
    return 0;
#endif
}
}

RunResult ExperimentRunner::run_resumable(const ExperimentConfig& config,const RunContext& context,
    CheckpointableTaskProvider& tasks,ArchitectureAdapter& architecture,Evaluator& evaluator,
    ArtifactSink& artifacts,
    const std::optional<ana::runtime::CheckpointContinuationMetadata>& resume_state,
    const std::function<bool()>& should_interrupt) const {
    RunResult result;
    const auto wall_start=SchedulerClock::now();
    const auto cpu_start=std::clock();
    bool sink_started=false;
    std::optional<ana::runtime::CheckpointContinuationMetadata> last_safe_state;
    auto record_resources=[&]() {
        result.wall_nanoseconds=scheduler_elapsed_ns(wall_start,SchedulerClock::now());
        const auto cpu_end=std::clock();
        if(cpu_start!=static_cast<std::clock_t>(-1)&&cpu_end!=static_cast<std::clock_t>(-1))
            result.process_cpu_nanoseconds=static_cast<std::uint64_t>(
                (static_cast<double>(cpu_end-cpu_start)/CLOCKS_PER_SEC)*1e9);
        result.process_peak_rss_bytes=scheduler_process_peak_rss_bytes();
    };
    const auto capture_state=[&]() {
        if(tasks.next_dispatch_index()==std::numeric_limits<std::uint64_t>::max())
            throw std::overflow_error("scheduler encounter sequence overflow");
        ana::runtime::CheckpointContinuationMetadata metadata;
        metadata.experiment_id=config.run_id;
        metadata.stream_id=tasks.stream_id();
        metadata.next_encounter_sequence=tasks.next_dispatch_index()+1;
        metadata.task_provider_id=tasks.provider_id();
        metadata.generator_version=tasks.generator_version();
        metadata.dataset_manifest_digest=tasks.dataset_manifest_digest();
        metadata.split_manifest_digest=tasks.split_manifest_digest();
        metadata.source_revision=tasks.source_revision();
        metadata.config_fingerprint=context.config_fingerprint;
        metadata.condition_id=config.architecture_condition_id;
        metadata.global_rng_state_available=false;
        metadata.global_rng_not_applicable_reason=
            "scheduler uses deterministic per-encounter seeds; process-global RNG state is not applicable";
        metadata.encounter_seeds=tasks.completed_encounter_seeds();
        metadata.scheduler_state_payload=tasks.scheduler_state_payload();
        metadata.scheduler_state_digest=ana::protocol::sha256_hex(metadata.scheduler_state_payload);
        metadata.validate();
        return metadata;
    };
    try {
        const auto setup_start=SchedulerClock::now();
        config.validate();
        if(tasks.expected_examples()!=config.expected_examples)
            throw std::invalid_argument("checkpointable task provider count does not match experiment config");
        if(context.seed!=config.seed||context.config_fingerprint!=config.fingerprint()||
           context.dataset_fingerprint.empty()||context.dataset_fingerprint!=tasks.dataset_manifest_digest())
            throw std::invalid_argument("run context seed/config/dataset identity does not match resumable provider");
        if(context.source_revision.empty()||context.source_revision=="unknown"||
           context.compiler_id.empty()||context.compiler_id=="unknown"||
           context.compiler_version.empty()||context.compiler_version=="unknown"||
           context.cmake_version.empty()||context.cmake_version=="unknown"||
           context.build_type.empty()||context.platform.empty()||context.platform=="unknown")
            throw std::invalid_argument("resumable run build provenance is incomplete");
        if(tasks.stream_id().empty()||tasks.provider_id()!=config.task_provider_id||
           tasks.generator_version().empty()||tasks.source_revision()!=context.source_revision)
            throw std::invalid_argument("resumable provider identity differs from run config/build provenance");

        if(resume_state) {
            resume_state->validate();
            if(resume_state->experiment_id!=config.run_id||
               resume_state->stream_id!=tasks.stream_id()||
               resume_state->task_provider_id!=tasks.provider_id()||
               resume_state->generator_version!=tasks.generator_version()||
               resume_state->dataset_manifest_digest!=tasks.dataset_manifest_digest()||
               resume_state->split_manifest_digest!=tasks.split_manifest_digest()||
               resume_state->source_revision!=context.source_revision||
               resume_state->config_fingerprint!=context.config_fingerprint||
               resume_state->condition_id!=config.architecture_condition_id)
                throw std::invalid_argument("checkpoint continuation identity is incompatible with this run/provider");
            tasks.restore_scheduler_state(resume_state->scheduler_state_payload,resume_state->encounter_seeds);
            if(tasks.next_dispatch_index()+1!=resume_state->next_encounter_sequence||
               tasks.completed_encounter_seeds()!=resume_state->encounter_seeds||
               tasks.scheduler_state_payload()!=resume_state->scheduler_state_payload)
                throw std::invalid_argument("task provider did not restore the exact checkpoint scheduler cursor");
        } else if(tasks.next_dispatch_index()!=0||!tasks.completed_encounter_seeds().empty()) {
            throw std::invalid_argument("fresh resumable run requires a provider at dispatch cursor zero");
        }

        last_safe_state=capture_state();
        result.continuation_metadata_json=last_safe_state->canonical_json();
        result.examples_completed=tasks.next_dispatch_index();
        result.status=RunStatus::Validated;
        artifacts.begin(config,context);sink_started=true;
        artifacts.write_continuation(result.continuation_metadata_json);
        result.status=RunStatus::Running;
        result.setup_nanoseconds=scheduler_elapsed_ns(setup_start,SchedulerClock::now());

        while(tasks.next_dispatch_index()<config.expected_examples) {
            if(should_interrupt&&should_interrupt()) {
                result.status=RunStatus::Interrupted;
                result.error="interrupted at a committed task boundary; scheduler continuation persisted";
                break;
            }
            TaskInput input;
            const auto generation_start=SchedulerClock::now();
            const bool available=tasks.next(input);
            result.generation_nanoseconds+=scheduler_elapsed_ns(generation_start,SchedulerClock::now());
            if(!available)throw std::runtime_error("checkpointable provider ended before the declared schedule");
            if(input.instance_id.empty()||input.payload.empty()||input.input_fingerprint.empty()||
               ana::protocol::sha256_hex(input.payload)!=input.input_fingerprint)
                throw std::runtime_error("checkpointable provider emitted an invalid task identity/payload fingerprint");

            const auto inference_start=SchedulerClock::now();
            Prediction prediction=architecture.execute(input);
            result.inference_nanoseconds+=scheduler_elapsed_ns(inference_start,SchedulerClock::now());
            if(prediction.instance_id!=input.instance_id||prediction.status.empty())
                throw std::runtime_error("architecture prediction identity/status differs from scheduled task");
            const auto prediction_write_start=SchedulerClock::now();
            artifacts.write_prediction(prediction);
            ++result.predictions_written;
            result.serialization_nanoseconds+=scheduler_elapsed_ns(prediction_write_start,SchedulerClock::now());

            const auto evaluation_start=SchedulerClock::now();
            Evaluation evaluation=evaluator.evaluate(input.instance_id,prediction);
            result.evaluation_nanoseconds+=scheduler_elapsed_ns(evaluation_start,SchedulerClock::now());
            if(evaluation.instance_id!=input.instance_id)
                throw std::runtime_error("evaluator result identity differs from scheduled task");
            const auto evaluation_write_start=SchedulerClock::now();
            artifacts.write_evaluation(evaluation);
            ++result.evaluations_written;
            result.serialization_nanoseconds+=scheduler_elapsed_ns(evaluation_write_start,SchedulerClock::now());

            // The provider cursor moves only after both prediction and evaluation artifacts
            // have been accepted by the sink. The serialized cursor is the next dispatch.
            tasks.acknowledge_completed(input);
            result.examples_completed=tasks.next_dispatch_index();
            auto candidate_state=capture_state();
            const auto candidate_json=candidate_state.canonical_json();
            // Do not advance the in-memory safe point until the continuation artifact
            // has been durably replaced. A failed write restores the prior cursor.
            artifacts.write_continuation(candidate_json);
            last_safe_state=std::move(candidate_state);
            result.continuation_metadata_json=candidate_json;
        }
        if(result.status!=RunStatus::Interrupted) {
            TaskInput extra;
            const auto overflow_start=SchedulerClock::now();
            const bool has_extra=tasks.next(extra);
            result.generation_nanoseconds+=scheduler_elapsed_ns(overflow_start,SchedulerClock::now());
            if(has_extra)throw std::runtime_error("checkpointable provider emitted an item beyond its declared schedule");
            result.status=RunStatus::Completed;
            result.error.clear();
        }
        record_resources();
        artifacts.finish(config,context,result);
    } catch(const std::exception& error) {
        result.status=RunStatus::Failed;result.error=error.what();record_resources();
        if(last_safe_state) {
            try {
                tasks.restore_scheduler_state(last_safe_state->scheduler_state_payload,last_safe_state->encounter_seeds);
                result.examples_completed=tasks.next_dispatch_index();
                result.continuation_metadata_json=last_safe_state->canonical_json();
            } catch(...) {
                result.error+="; failed to restore provider to last verified continuation boundary";
            }
        }
        if(sink_started) {try{artifacts.finish(config,context,result);}catch(...){}}
    } catch(...) {
        result.status=RunStatus::Failed;result.error="non-standard exception";record_resources();
        if(last_safe_state) {
            try {
                tasks.restore_scheduler_state(last_safe_state->scheduler_state_payload,last_safe_state->encounter_seeds);
                result.examples_completed=tasks.next_dispatch_index();
                result.continuation_metadata_json=last_safe_state->canonical_json();
            } catch(...) {
                result.error+="; failed to restore provider to last verified continuation boundary";
            }
        }
        if(sink_started) {try{artifacts.finish(config,context,result);}catch(...){}}
    }
    return result;
}

} // namespace ana::experiment
