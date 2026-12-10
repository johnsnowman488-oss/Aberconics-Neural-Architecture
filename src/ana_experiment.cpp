#include "ana_experiment.hpp"
#include "ana_protocol.hpp"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <stdexcept>
#include <utility>
#include <cerrno>
#include <cstring>
#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <unistd.h>
#elif defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif
#if defined(__unix__) || defined(__APPLE__)
#include <sys/resource.h>
#endif

namespace ana::experiment {
namespace {
using Clock = std::chrono::steady_clock;
std::uint64_t elapsed_ns(Clock::time_point a, Clock::time_point b) {
    return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count());
}
std::string json_quote(const std::string& value) {
    std::string out="\"";
    for (const unsigned char c : value) {
        switch(c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if(c < 0x20) {
                static const char hex[]="0123456789abcdef";
                out += "\\u00"; out.push_back(hex[(c>>4)&15]); out.push_back(hex[c&15]);
            } else out.push_back(static_cast<char>(c));
        }
    }
    out.push_back('"'); return out;
}
void require_nonempty(const std::string& value, const char* field) {
    if(value.empty()) throw std::invalid_argument(std::string("experiment config missing ")+field);
}
void durable_sync_continuation_file(const std::filesystem::path& path) {
#if defined(__unix__) || defined(__APPLE__)
    const int fd=::open(path.c_str(),O_WRONLY);
    if(fd<0)throw std::runtime_error("cannot open scheduler continuation for fsync");
    const int result=::fsync(fd);const int saved_errno=errno;::close(fd);
    if(result!=0)throw std::runtime_error("scheduler continuation fsync failed: "+std::string(std::strerror(saved_errno)));
#elif defined(_WIN32)
    const int fd=::_open(path.string().c_str(),_O_WRONLY|_O_BINARY);
    if(fd<0)throw std::runtime_error("cannot open scheduler continuation for durable commit");
    const int result=::_commit(fd);const int saved_errno=errno;::_close(fd);
    if(result!=0)throw std::runtime_error("scheduler continuation durable commit failed: "+std::string(std::strerror(saved_errno)));
#else
    (void)path;
    throw std::runtime_error("durable scheduler continuation commit is unsupported on this platform");
#endif
}
void durable_sync_continuation_directory(const std::filesystem::path& path) {
#if defined(__unix__) || defined(__APPLE__)
    const auto directory=path.has_parent_path()?path.parent_path():std::filesystem::path(".");
    const int fd=::open(directory.c_str(),O_RDONLY);
    if(fd<0)throw std::runtime_error("cannot open scheduler continuation directory for fsync");
    const int result=::fsync(fd);const int saved_errno=errno;::close(fd);
    if(result!=0)throw std::runtime_error("scheduler continuation directory fsync failed: "+std::string(std::strerror(saved_errno)));
#else
    (void)path;
#endif
}
std::uint64_t process_peak_rss_bytes() {
#if defined(__unix__) || defined(__APPLE__)
    rusage usage{};
    if(getrusage(RUSAGE_SELF,&usage)!=0) return 0;
#if defined(__APPLE__)
    return static_cast<std::uint64_t>(usage.ru_maxrss);
#else
    return static_cast<std::uint64_t>(usage.ru_maxrss)*1024u;
#endif
#else
    return 0;
#endif
}
void write_manifest(const std::filesystem::path& path, const ExperimentConfig& c,
                    const RunContext& x, const RunResult& r) {
    const auto temporary=path.string()+".tmp";
    {
        std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
        if(!out) throw std::runtime_error("cannot open run manifest");
        out << "{\n"
            << "  \"schema_version\": " << c.schema_version << ",\n"
            << "  \"run_id\": " << json_quote(c.run_id) << ",\n"
            << "  \"status\": " << json_quote(run_status_name(r.status)) << ",\n"
            << "  \"source_revision\": " << json_quote(x.source_revision) << ",\n"
            << "  \"compiler_id\": " << json_quote(x.compiler_id) << ",\n"
            << "  \"compiler_version\": " << json_quote(x.compiler_version) << ",\n"
            << "  \"cmake_version\": " << json_quote(x.cmake_version) << ",\n"
            << "  \"build_type\": " << json_quote(x.build_type) << ",\n"
            << "  \"platform\": " << json_quote(x.platform) << ",\n"
            << "  \"seed\": " << c.seed << ",\n"
            << "  \"config_fingerprint\": " << json_quote(x.config_fingerprint) << ",\n"
            << "  \"dataset_fingerprint\": " << json_quote(x.dataset_fingerprint) << ",\n"
            << "  \"task_provider\": " << json_quote(c.task_provider_id) << ",\n"
            << "  \"architecture_condition\": " << json_quote(c.architecture_condition_id) << ",\n"
            << "  \"evaluator\": " << json_quote(c.evaluator_id) << ",\n"
            << "  \"expected_examples\": " << c.expected_examples << ",\n"
            << "  \"examples_completed\": " << r.examples_completed << ",\n"
            << "  \"predictions_written\": " << r.predictions_written << ",\n"
            << "  \"evaluations_written\": " << r.evaluations_written << ",\n"
            << "  \"generation_nanoseconds\": " << r.generation_nanoseconds << ",\n"
            << "  \"setup_nanoseconds\": " << r.setup_nanoseconds << ",\n"
            << "  \"inference_nanoseconds\": " << r.inference_nanoseconds << ",\n"
            << "  \"evaluation_nanoseconds\": " << r.evaluation_nanoseconds << ",\n"
            << "  \"serialization_nanoseconds\": " << r.serialization_nanoseconds << ",\n"
            << "  \"wall_nanoseconds\": " << r.wall_nanoseconds << ",\n"
            << "  \"process_cpu_nanoseconds\": " << r.process_cpu_nanoseconds << ",\n"
            << "  \"process_peak_rss_bytes\": " << r.process_peak_rss_bytes << ",\n"
            << "  \"error\": " << json_quote(r.error) << "\n}\n";
        out.flush(); if(!out) throw std::runtime_error("failed writing run manifest");
    }
    std::error_code ec; std::filesystem::rename(temporary,path,ec);
    if(ec) { std::filesystem::remove(path,ec); ec.clear(); std::filesystem::rename(temporary,path,ec); }
    if(ec) throw std::runtime_error("cannot atomically replace run manifest: "+ec.message());
}
}
const char* run_status_name(RunStatus s) noexcept {
    switch(s) {
    case RunStatus::Created:return "created"; case RunStatus::Validated:return "validated";
    case RunStatus::Running:return "running"; case RunStatus::Completed:return "completed";
    case RunStatus::Failed:return "failed"; case RunStatus::Interrupted:return "interrupted";
    } return "unknown";
}
void ExperimentConfig::validate() const {
    if(schema_version!=1) throw std::invalid_argument("unsupported experiment config schema_version");
    require_nonempty(run_id,"run_id"); require_nonempty(output_directory,"output_directory");
    require_nonempty(task_provider_id,"task_provider_id");
    require_nonempty(architecture_condition_id,"architecture_condition_id");
    require_nonempty(evaluator_id,"evaluator_id");
    if(expected_examples==0) throw std::invalid_argument("expected_examples must be greater than zero");
}
JsonlArtifactSink::JsonlArtifactSink(std::filesystem::path p):output_directory_(std::move(p)){}
JsonlArtifactSink::~JsonlArtifactSink(){ if(predictions_.is_open())predictions_.close(); if(evaluations_.is_open())evaluations_.close(); }
void JsonlArtifactSink::begin(const ExperimentConfig& c,const RunContext& x) {
    if(output_directory_.lexically_normal()!=std::filesystem::path(c.output_directory).lexically_normal())
        throw std::invalid_argument("artifact sink directory does not match experiment config");
    std::filesystem::create_directories(output_directory_);
    if(std::filesystem::exists(output_directory_/"run_manifest.json") ||
       std::filesystem::exists(output_directory_/"predictions.jsonl") ||
       std::filesystem::exists(output_directory_/"evaluations.jsonl") ||
       std::filesystem::exists(output_directory_/"scheduler_continuation.json"))
        throw std::runtime_error("run output already exists; use a fresh run_id/output directory (resume is unsupported)");
    predictions_.open(output_directory_/"predictions.jsonl",std::ios::binary|std::ios::trunc);
    evaluations_.open(output_directory_/"evaluations.jsonl",std::ios::binary|std::ios::trunc);
    if(!predictions_||!evaluations_) throw std::runtime_error("cannot open per-example artifact streams");
    started_=true; RunResult initial; initial.status=RunStatus::Running;
    write_manifest(output_directory_/"run_manifest.json",c,x,initial);
}
void JsonlArtifactSink::write_prediction(const Prediction& p) {
    if(!started_)throw std::logic_error("artifact sink has not begun");
    predictions_<<"{\"instance_id\":"<<json_quote(p.instance_id)<<",\"status\":"<<json_quote(p.status)
                <<",\"payload\":"<<json_quote(p.payload)<<"}\n"; predictions_.flush();
    if(!predictions_)throw std::runtime_error("failed writing prediction artifact");
    durable_sync_continuation_file(output_directory_/"predictions.jsonl");
}
void JsonlArtifactSink::write_evaluation(const Evaluation& e) {
    if(!started_)throw std::logic_error("artifact sink has not begun");
    evaluations_<<"{\"instance_id\":"<<json_quote(e.instance_id)<<",\"payload\":"<<json_quote(e.payload)<<"}\n";
    evaluations_.flush(); if(!evaluations_)throw std::runtime_error("failed writing evaluation artifact");
    durable_sync_continuation_file(output_directory_/"evaluations.jsonl");
}
void JsonlArtifactSink::write_continuation(const std::string& canonical_metadata) {
    if(!started_)throw std::logic_error("artifact sink has not begun");
    const auto parsed=ana::runtime::parse_checkpoint_continuation_json(canonical_metadata);
    if(parsed.canonical_json()!=canonical_metadata)
        throw std::invalid_argument("scheduler continuation metadata is not canonical");
    const auto path=output_directory_/"scheduler_continuation.json";
    const auto temporary=path.string()+".tmp";
    {
        std::ofstream out(temporary,std::ios::binary|std::ios::trunc);
        if(!out)throw std::runtime_error("cannot open scheduler continuation artifact");
        out<<canonical_metadata<<'\n';out.flush();
        if(!out)throw std::runtime_error("failed writing scheduler continuation artifact");
    }
    durable_sync_continuation_file(temporary);
    std::error_code ec;std::filesystem::rename(temporary,path,ec);
    if(ec)throw std::runtime_error("cannot atomically replace scheduler continuation artifact; previous checkpoint preserved: "+ec.message());
    durable_sync_continuation_directory(path);
}
void JsonlArtifactSink::finish(const ExperimentConfig& c,const RunContext& x,const RunResult& r) {
    if (predictions_.is_open()) predictions_.close();
    if (evaluations_.is_open()) evaluations_.close();
    if(started_)write_manifest(output_directory_/"run_manifest.json",c,x,r);
}
RunResult ExperimentRunner::run(const ExperimentConfig& c,const RunContext& x,TaskProvider& tasks,
    ArchitectureAdapter& architecture,Evaluator& evaluator,ArtifactSink& artifacts,
    const std::function<bool()>& should_interrupt) const {
    RunResult r; const auto wall_start=Clock::now(); const auto cpu_start=std::clock(); bool sink_started=false;
    auto record_resources=[&]() {
        r.wall_nanoseconds=elapsed_ns(wall_start,Clock::now());
        const auto cpu_end=std::clock();
        if(cpu_start!=static_cast<std::clock_t>(-1)&&cpu_end!=static_cast<std::clock_t>(-1))
            r.process_cpu_nanoseconds=static_cast<std::uint64_t>((static_cast<double>(cpu_end-cpu_start)/CLOCKS_PER_SEC)*1e9);
        r.process_peak_rss_bytes=process_peak_rss_bytes();
    };
    try {
        const auto setup=Clock::now(); c.validate();
        if(tasks.expected_examples()!=c.expected_examples)throw std::invalid_argument("task provider count does not match experiment config");
        if(x.seed!=c.seed)throw std::invalid_argument("run context seed does not match experiment config");
        if(x.config_fingerprint!=c.fingerprint())
            throw std::invalid_argument("run context config fingerprint does not match experiment config");
        if(x.dataset_fingerprint.empty())throw std::invalid_argument("run context dataset fingerprint is empty");
        if(x.source_revision.empty() || x.source_revision == "unknown" ||
           x.compiler_id.empty() || x.compiler_id == "unknown" ||
           x.compiler_version.empty() || x.compiler_version == "unknown" ||
           x.cmake_version.empty() || x.cmake_version == "unknown" ||
           x.build_type.empty() || x.platform.empty() || x.platform == "unknown")
            throw std::invalid_argument("run context build provenance is incomplete");
        r.status=RunStatus::Validated; artifacts.begin(c,x); sink_started=true;
        r.status=RunStatus::Running; r.setup_nanoseconds=elapsed_ns(setup,Clock::now());
        TaskInput input;
        while(r.examples_completed<c.expected_examples) {
            if(should_interrupt && should_interrupt()) { r.status=RunStatus::Interrupted; r.error="interrupted at example boundary; partial records retained; resume unsupported"; break; }
            const auto gen=Clock::now(); const bool available=tasks.next(input); r.generation_nanoseconds+=elapsed_ns(gen,Clock::now());
            if(!available)throw std::runtime_error("task provider ended before expected example count");
            if(input.instance_id.empty())throw std::runtime_error("task provider emitted empty instance_id");
            const auto inf=Clock::now(); Prediction p=architecture.execute(input); r.inference_nanoseconds+=elapsed_ns(inf,Clock::now());
            if(p.instance_id!=input.instance_id)throw std::runtime_error("architecture prediction instance_id mismatch");
            if(p.status.empty())throw std::runtime_error("architecture prediction status is empty");
            const auto ps=Clock::now(); artifacts.write_prediction(p); ++r.predictions_written; r.serialization_nanoseconds+=elapsed_ns(ps,Clock::now());
            const auto ev=Clock::now(); Evaluation e=evaluator.evaluate(input.instance_id,p); r.evaluation_nanoseconds+=elapsed_ns(ev,Clock::now());
            if(e.instance_id!=input.instance_id)throw std::runtime_error("evaluator result instance_id mismatch");
            const auto es=Clock::now(); artifacts.write_evaluation(e); ++r.evaluations_written; ++r.examples_completed;
            r.serialization_nanoseconds+=elapsed_ns(es,Clock::now());
        }
        if(r.status!=RunStatus::Interrupted) {
            const auto overflow=Clock::now(); const bool extra=tasks.next(input); r.generation_nanoseconds+=elapsed_ns(overflow,Clock::now());
            if(extra)throw std::runtime_error("task provider emitted more examples than declared");
            r.status=RunStatus::Completed;
        }
        record_resources(); artifacts.finish(c,x,r);
    } catch(const std::exception& e) {
        r.status=RunStatus::Failed; r.error=e.what(); record_resources();
        if(sink_started) { try{artifacts.finish(c,x,r);}catch(...){} }
    } catch(...) {
        r.status=RunStatus::Failed; r.error="non-standard exception"; record_resources();
        if(sink_started) { try{artifacts.finish(c,x,r);}catch(...){} }
    }
    return r;
}
} // namespace ana::experiment
