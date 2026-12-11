#include "ana_experience.hpp"

#include "ana_portable.hpp"
#include "ana_json_internal.hpp"
#include "ana_protocol.hpp"

#include <fstream>
#include <sstream>
#include <cerrno>
#include <cstring>
#include <system_error>
#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <unistd.h>
#elif defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif
#include <set>
#include <stdexcept>
#include <utility>

namespace ana::experience {
namespace {
void durable_sync_file(const std::filesystem::path& path) {
#if defined(__unix__) || defined(__APPLE__)
    const int fd=::open(path.c_str(),O_WRONLY);
    if(fd<0)throw std::runtime_error("cannot open experience journal for fsync");
    const int result=::fsync(fd);const int saved_errno=errno;::close(fd);
    if(result!=0)throw std::runtime_error("experience journal fsync failed: "+std::string(std::strerror(saved_errno)));
#elif defined(_WIN32)
    const int fd=::_open(path.string().c_str(),_O_WRONLY|_O_BINARY);
    if(fd<0)throw std::runtime_error("cannot open experience journal for durable commit");
    const int result=::_commit(fd);const int saved_errno=errno;::_close(fd);
    if(result!=0)throw std::runtime_error("experience journal durable commit failed: "+std::string(std::strerror(saved_errno)));
#else
    (void)path;
    throw std::runtime_error("durable experience journal commit is unsupported on this platform");
#endif
}
void durable_sync_directory(const std::filesystem::path& path) {
#if defined(__unix__) || defined(__APPLE__)
    const auto directory=path.has_parent_path()?path.parent_path():std::filesystem::path(".");
    const int fd=::open(directory.c_str(),O_RDONLY);
    if(fd<0)throw std::runtime_error("cannot open experience journal directory for fsync");
    const int result=::fsync(fd);const int saved_errno=errno;::close(fd);
    if(result!=0)throw std::runtime_error("experience journal directory fsync failed: "+std::string(std::strerror(saved_errno)));
#else
    (void)path;
#endif
}
std::string quote(const std::string& value) {
    std::string out="\"";
    for (unsigned char c : value) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b"; break;
        case '\f': out += "\\f"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default:
            if (c < 0x20) {
                static const char hex[] = "0123456789abcdef";
                out += "\\u00";
                out.push_back(hex[c >> 4]);
                out.push_back(hex[c & 15]);
            } else out.push_back(static_cast<char>(c));
        }
    }
    out.push_back('"');
    return out;
}
std::string answers_json(const std::vector<ana::task::AnswerElement>& answers) {
    std::string out="[";
    for (std::size_t i=0;i<answers.size();++i) {
        if(i) out+=",";
        out+="{\"slot\":"+quote(answers[i].slot)+",\"value\":"+quote(answers[i].value)+"}";
    }
    return out+"]";
}
std::string strings_json(const std::vector<std::string>& values) {
    std::string out="[";
    for(std::size_t i=0;i<values.size();++i){if(i)out+=",";out+=quote(values[i]);}
    return out+"]";
}
std::string feedback_json(const FeedbackItem& f) {
    return "{\"feedback_id\":"+quote(f.feedback_id)+
      ",\"source_id\":"+quote(f.source_id)+
      ",\"content_json\":"+quote(f.content_json)+
      ",\"available_sequence\":"+std::to_string(f.available_sequence)+
      ",\"verification_status\":"+quote(f.verification_status)+
      ",\"policy_id\":"+quote(f.policy_id)+"}";
}
std::string access_name(AccessEligibility value) {
    switch(value){case AccessEligibility::Eligible:return "ELIGIBLE";case AccessEligibility::Deferred:return "DEFERRED";case AccessEligibility::Excluded:return "EXCLUDED";}
    throw std::invalid_argument("unknown access eligibility");
}
std::string integrity_name(IntegrityEligibility value) {
    switch(value){case IntegrityEligibility::Valid:return "VALID";case IntegrityEligibility::Invalid:return "INVALID";case IntegrityEligibility::Incomplete:return "INCOMPLETE";}
    throw std::invalid_argument("unknown integrity eligibility");
}
std::string event_signature(const LifecycleEvent& e) {
    return "{\"experience_id\":"+quote(e.experience_id)+
      ",\"stream_id\":"+quote(e.stream_id)+
      ",\"encounter_sequence\":"+std::to_string(e.encounter_sequence)+
      ",\"event_type\":"+quote(event_type_name(e.type))+
      ",\"payload_json\":"+quote(e.payload_json)+
      ",\"actor_id\":"+quote(e.actor_id)+
      ",\"policy_id\":"+quote(e.policy_id)+"}";
}

std::string json_string_field(const std::string& json,const std::string& key) {
    const auto marker="\""+key+"\":\"";
    const auto start=json.find(marker);
    if(start==std::string::npos||json.find(marker,start+marker.size())!=std::string::npos)
        throw std::invalid_argument("journal event missing or duplicates string field: "+key);
    std::size_t p=start+marker.size();std::string out;
    while(p<json.size()){
        const char c=json[p++];
        if(c=='"')return out;
        if(c!='\\'){out.push_back(c);continue;}
        if(p>=json.size())throw std::invalid_argument("truncated journal JSON escape");
        const char e=json[p++];
        switch(e){
        case '"':out.push_back('"');break;
        case '\\':out.push_back('\\');break;
        case '/':out.push_back('/');break;
        case 'b':out.push_back('\b');break;
        case 'f':out.push_back('\f');break;
        case 'n':out.push_back('\n');break;
        case 'r':out.push_back('\r');break;
        case 't':out.push_back('\t');break;
        case 'u':{
            if(p+4>json.size())throw std::invalid_argument("truncated journal unicode escape");
            unsigned cp=0;
            for(int i=0;i<4;++i){const char h=json[p++];cp<<=4;
                if(h>='0'&&h<='9')cp|=static_cast<unsigned>(h-'0');
                else if(h>='a'&&h<='f')cp|=static_cast<unsigned>(h-'a'+10);
                else if(h>='A'&&h<='F')cp|=static_cast<unsigned>(h-'A'+10);
                else throw std::invalid_argument("invalid journal unicode escape");
            }
            if(cp>0x7f)throw std::invalid_argument("non-ASCII escaped code point is not canonical in journal");
            out.push_back(static_cast<char>(cp));break;
        }
        default:throw std::invalid_argument("invalid journal JSON escape");
        }
    }
    throw std::invalid_argument("unterminated journal JSON string");
}
std::uint64_t json_u64_field(const std::string& json,const std::string& key) {
    const auto marker="\""+key+"\":";
    const auto start=json.find(marker);
    if(start==std::string::npos||json.find(marker,start+marker.size())!=std::string::npos)
        throw std::invalid_argument("journal event missing or duplicates numeric field: "+key);
    const auto begin=start+marker.size();auto end=begin;
    while(end<json.size()&&json[end]>='0'&&json[end]<='9')++end;
    if(end==begin)throw std::invalid_argument("journal numeric field is malformed: "+key);
    std::size_t consumed=0;const auto value=std::stoull(json.substr(begin,end-begin),&consumed);
    if(consumed!=end-begin)throw std::invalid_argument("journal numeric field is malformed: "+key);
    return value;
}
EventType event_type_from_name(const std::string& value) {
    if(value=="RECEIVED")return EventType::Received;
    if(value=="EVIDENCE_SEALED")return EventType::EvidenceSealed;
    if(value=="PREDICTION_COMMITTED")return EventType::PredictionCommitted;
    if(value=="FEEDBACK_RECORDED")return EventType::FeedbackRecorded;
    if(value=="EXECUTION_FAILED")return EventType::ExecutionFailed;
    if(value=="EXPERIENCE_COMMITTED")return EventType::ExperienceCommitted;
    if(value=="ELIGIBILITY_REVIEW")return EventType::EligibilityReview;
    if(value=="CORRECTION_RECORDED")return EventType::CorrectionRecorded;
    throw std::invalid_argument("unknown journal event type");
}

ExecutionStatus execution_status_from_name(const std::string& value) {
    for (const auto status : {ExecutionStatus::Pending, ExecutionStatus::PredictionCommitted,
         ExecutionStatus::Completed, ExecutionStatus::FailedBeforePrediction,
         ExecutionStatus::FailedAfterPrediction, ExecutionStatus::InterruptedBeforePrediction,
         ExecutionStatus::InterruptedAfterPrediction, ExecutionStatus::Invalid})
        if (value == execution_status_name(status)) return status;
    throw std::invalid_argument("unknown execution status in experience journal");
}
ana::task::AnswerStatus answer_status_from_name(const std::string& value) {
    for (const auto status : {ana::task::AnswerStatus::Resolved, ana::task::AnswerStatus::Ambiguous,
         ana::task::AnswerStatus::Conflict, ana::task::AnswerStatus::InsufficientEvidence,
         ana::task::AnswerStatus::NoMatch})
        if (value == ana::task::answer_status_name(status)) return status;
    throw std::invalid_argument("unknown prediction answer status in experience journal");
}
AccessEligibility access_from_name(const std::string& value) {
    if (value == "ELIGIBLE") return AccessEligibility::Eligible;
    if (value == "DEFERRED") return AccessEligibility::Deferred;
    if (value == "EXCLUDED") return AccessEligibility::Excluded;
    throw std::invalid_argument("unknown access eligibility in experience journal");
}
IntegrityEligibility integrity_from_name(const std::string& value) {
    if (value == "VALID") return IntegrityEligibility::Valid;
    if (value == "INVALID") return IntegrityEligibility::Invalid;
    if (value == "INCOMPLETE") return IntegrityEligibility::Incomplete;
    throw std::invalid_argument("unknown integrity eligibility in experience journal");
}
ExecutionProvenance parse_execution_provenance(const ana::detail::JsonValue& value) {
    ExecutionProvenance out;
    out.run_id=value.at("run_id").string();
    out.condition_id=value.at("condition_id").string();
    out.source_commit=value.at("source_commit").string();
    out.compiler_id=value.at("compiler_id").string();
    out.compiler_version=value.at("compiler_version").string();
    out.cmake_version=value.at("cmake_version").string();
    out.build_type=value.at("build_type").string();
    out.platform=value.at("platform").string();
    out.task_provider_id=value.at("task_provider_id").string();
    out.evaluator_id=value.at("evaluator_id").string();
    out.config_fingerprint=value.at("config_fingerprint").string();
    out.dataset_fingerprint=value.at("dataset_fingerprint").string();
    out.architecture_version=value.at("architecture_version").string();
    out.parameter_version=value.at("parameter_version").string();
    const auto* checkpoint=value.find("checkpoint_ref");
    if (checkpoint && !checkpoint->is_null()) out.checkpoint_ref=checkpoint->string();
    out.validate();
    return out;
}
PredictionData parse_prediction_payload(const std::string& payload) {
    const auto root=ana::detail::parse_json_value(payload);
    PredictionData out;
    out.prediction_id=root.at("prediction_id").string();
    out.answer_status=answer_status_from_name(root.at("answer_status").string());
    for (const auto& value : root.at("answers").array) {
        out.answers.push_back({value.at("slot").string(),value.at("value").string()});
    }
    for (const auto& value : root.at("cited_witness_ids").array)
        out.cited_witness_ids.push_back(value.string());
    out.validate();
    return out;
}
FeedbackItem parse_feedback_payload(const std::string& payload) {
    const auto root=ana::detail::parse_json_value(payload);
    FeedbackItem out;
    out.feedback_id=root.at("feedback_id").string();
    out.source_id=root.at("source_id").string();
    out.content_json=root.at("content_json").string();
    out.available_sequence=root.at("available_sequence").u64();
    out.verification_status=root.at("verification_status").string();
    out.policy_id=root.at("policy_id").string();
    out.validate();
    return out;
}
CorrectionItem parse_correction_payload(const std::string& payload,const std::string& policy_id) {
    const auto root=ana::detail::parse_json_value(payload);
    CorrectionItem out;
    out.correction_id=root.at("correction_id").string();
    out.target_event_id=root.at("target_event_id").string();
    out.operation=root.at("operation").string();
    out.source_id=root.at("source_id").string();
    out.reason=root.at("reason").string();
    out.content_json=root.at("content_json").string();
    out.policy_id=policy_id;
    out.validate();
    return out;
}

}

const char* event_type_name(EventType value) noexcept {
    switch(value){
    case EventType::Received:return "RECEIVED";
    case EventType::EvidenceSealed:return "EVIDENCE_SEALED";
    case EventType::PredictionCommitted:return "PREDICTION_COMMITTED";
    case EventType::FeedbackRecorded:return "FEEDBACK_RECORDED";
    case EventType::ExecutionFailed:return "EXECUTION_FAILED";
    case EventType::ExperienceCommitted:return "EXPERIENCE_COMMITTED";
    case EventType::EligibilityReview:return "ELIGIBILITY_REVIEW";
    case EventType::CorrectionRecorded:return "CORRECTION_RECORDED";
    }
    return "UNKNOWN";
}
const char* execution_status_name(ExecutionStatus value) noexcept {
    switch(value){
    case ExecutionStatus::Pending:return "pending";
    case ExecutionStatus::PredictionCommitted:return "prediction_committed";
    case ExecutionStatus::Completed:return "completed";
    case ExecutionStatus::FailedBeforePrediction:return "failed_before_prediction";
    case ExecutionStatus::FailedAfterPrediction:return "failed_after_prediction";
    case ExecutionStatus::InterruptedBeforePrediction:return "interrupted_before_prediction";
    case ExecutionStatus::InterruptedAfterPrediction:return "interrupted_after_prediction";
    case ExecutionStatus::Invalid:return "invalid";
    }
    return "unknown";
}

void ExecutionProvenance::validate() const {
    if(run_id.empty()||condition_id.empty()||source_commit.empty()||compiler_id.empty()||
       compiler_version.empty()||cmake_version.empty()||build_type.empty()||platform.empty()||
       task_provider_id.empty()||evaluator_id.empty()||config_fingerprint.empty()||
       dataset_fingerprint.empty()||architecture_version.empty()||parameter_version.empty())
        throw std::invalid_argument("experience execution provenance is incomplete");
    if(checkpoint_ref&&checkpoint_ref->empty())
        throw std::invalid_argument("checkpoint reference cannot be empty when present");
}
void FeedbackItem::validate() const {
    if(feedback_id.empty()||source_id.empty()||content_json.empty()||available_sequence==0||
       verification_status.empty()||policy_id.empty())
        throw std::invalid_argument("feedback identity, content, availability, verification and policy are required");
}
void EligibilityDecision::validate() const {
    if(reason.empty()||policy_id.empty())throw std::invalid_argument("eligibility decision requires reason and policy identity");
}
void CorrectionItem::validate() const {
    if(correction_id.empty()||target_event_id.empty()||operation.empty()||source_id.empty()||
       reason.empty()||content_json.empty()||policy_id.empty())
        throw std::invalid_argument("correction identity, target, operation, source, reason, content and policy are required");
}
void PredictionData::validate() const {
    if(prediction_id.empty())throw std::invalid_argument("prediction identity is required");
    if(std::string(ana::task::answer_status_name(answer_status))=="unknown")
        throw std::invalid_argument("prediction answer status is unknown");
    for(const auto& a:answers)if(a.slot.empty()||a.value.empty())
        throw std::invalid_argument("prediction answer elements must be complete");
    for(const auto& id:cited_witness_ids)if(id.empty())
        throw std::invalid_argument("prediction witness identity cannot be empty");
}

std::string LifecycleEvent::canonical_json(bool include_digest) const {
    std::ostringstream out;
    out<<"{\"event_id\":"<<quote(event_id)
       <<",\"experience_id\":"<<quote(experience_id)
       <<",\"stream_id\":"<<quote(stream_id)
       <<",\"encounter_sequence\":"<<encounter_sequence
       <<",\"event_sequence\":"<<event_sequence
       <<",\"event_type\":"<<quote(event_type_name(type))
       <<",\"payload_json\":"<<quote(payload_json)
       <<",\"actor_id\":"<<quote(actor_id)
       <<",\"policy_id\":"<<quote(policy_id)
       <<",\"previous_event_id\":"<<quote(previous_event_id);
    if(include_digest)out<<",\"digest_sha256\":"<<quote(digest_sha256);
    out<<"}";
    return out.str();
}
void LifecycleEvent::seal() {
    if(event_id.empty()||experience_id.empty()||stream_id.empty()||encounter_sequence==0||
       event_sequence==0||actor_id.empty()||payload_json.empty())
        throw std::invalid_argument("lifecycle event identity, sequence, actor and payload are required");
    digest_sha256=ana::protocol::sha256_hex(canonical_json(false));
}
void LifecycleEvent::verify() const {
    if(digest_sha256.size()!=64||ana::protocol::sha256_hex(canonical_json(false))!=digest_sha256)
        throw std::invalid_argument("lifecycle event SHA-256 integrity check failed");
}

std::string LearnerProjection::canonical_json() const {
    execution.validate();
    if(experience_id.empty()||stream_id.empty()||encounter_sequence==0||
       task_instance_json.empty()||evidence_fingerprint.empty()||evidence_policy_id.empty())
        throw std::invalid_argument("learner projection identity/evidence is incomplete");
    std::ostringstream out;
    out<<"{\"schema_version\":1,\"experience_id\":"<<quote(experience_id)
       <<",\"stream_id\":"<<quote(stream_id)
       <<",\"encounter_sequence\":"<<encounter_sequence
       <<",\"task_instance\":"<<task_instance_json
       <<",\"execution\":{\"run_id\":"<<quote(execution.run_id)
       <<",\"condition_id\":"<<quote(execution.condition_id)
       <<",\"config_fingerprint\":"<<quote(execution.config_fingerprint)
       <<",\"architecture_version\":"<<quote(execution.architecture_version)
       <<",\"parameter_version\":"<<quote(execution.parameter_version)
       <<",\"checkpoint_ref\":"<<(execution.checkpoint_ref?quote(*execution.checkpoint_ref):"null")<<"}"
       <<",\"evidence_fingerprint\":"<<quote(evidence_fingerprint)
       <<",\"evidence_policy_id\":"<<quote(evidence_policy_id)
       <<",\"prediction\":";
    if(prediction){
        prediction->validate();
        out<<"{\"prediction_id\":"<<quote(prediction->prediction_id)
           <<",\"answer_status\":"<<quote(ana::task::answer_status_name(prediction->answer_status))
           <<",\"answers\":"<<answers_json(prediction->answers)
           <<",\"cited_witness_ids\":"<<strings_json(prediction->cited_witness_ids)<<"}";
    } else out<<"null";
    out<<",\"authorised_feedback\":[";
    for(std::size_t i=0;i<authorised_feedback.size();++i){if(i)out<<",";authorised_feedback[i].validate();out<<feedback_json(authorised_feedback[i]);}
    out<<"],\"execution_status\":"<<quote(execution_status_name(execution_status))<<"}";
    return out.str();
}

ExperienceLedger::ExperienceLedger(std::filesystem::path path,std::string stream_id,JournalOpenMode mode)
    :path_(std::move(path)),stream_id_(std::move(stream_id)) {
    if(path_.empty()||stream_id_.empty())throw std::invalid_argument("experience journal path and stream identity are required");
    if(path_.has_parent_path())std::filesystem::create_directories(path_.parent_path());
    writer_lock_path_=path_;writer_lock_path_ += ".writer-lock";
    std::error_code lock_error;
    if(!std::filesystem::create_directory(writer_lock_path_,lock_error))
        throw std::runtime_error("experience journal writer lock is already held or could not be acquired");
    try {
        if(mode==JournalOpenMode::CreateNew) {
            if(std::filesystem::exists(path_)&&std::filesystem::file_size(path_)!=0)
                throw std::invalid_argument("non-empty experience journal requires explicit Resume mode");
            std::ofstream create(path_,std::ios::binary|std::ios::app);
            if(!create)throw std::runtime_error("cannot create experience journal");
            create.close();if(!create)throw std::runtime_error("cannot close newly created experience journal");
            durable_sync_file(path_);durable_sync_directory(path_);
        } else {
            if(!std::filesystem::exists(path_))
                throw std::invalid_argument("cannot resume a missing experience journal");
            const auto recovered=read_verified_journal(path_);
            restore_from_events(recovered);
        }
    } catch(...) {
        std::error_code cleanup_error;
        std::filesystem::remove_all(writer_lock_path_,cleanup_error);
        throw;
    }
}
ExperienceLedger::~ExperienceLedger() {
    if(!writer_lock_path_.empty()) {
        std::error_code ignored;
        std::filesystem::remove_all(writer_lock_path_,ignored);
    }
}


void ExperienceLedger::restore_from_events(const std::vector<LifecycleEvent>& recovered) {
    events_.clear();event_id_content_.clear();experience_id_content_.clear();
    experience_sequence_.clear();event_owner_.clear();prediction_id_content_.clear();
    feedback_id_content_.clear();correction_id_content_.clear();
    active_=false;evidence_sealed_=false;experience_committed_=false;
    std::uint64_t last_encounter=0;
    for(const auto& event : recovered) {
        event.verify();
        const auto payload=ana::detail::parse_json_value(event.payload_json);
        if(event.stream_id!=stream_id_)
            throw std::invalid_argument("resumed experience journal stream ID does not match requested stream");
        if(event.type==EventType::Received) {
            if(active_)throw std::invalid_argument("journal begins a new encounter before prior eligibility review");
            if(event.encounter_sequence!=last_encounter+1)
                throw std::invalid_argument("resumed experience encounter sequence is not contiguous");
            if(payload.at("encounter_schema_version").u64()!=2)
                throw std::invalid_argument("legacy WP-18A encounter schema is read-only and cannot be resumed losslessly");
            const auto task_json=payload.at("task_json").string();
            const auto packet_json=payload.at("evidence_packet_json").string();
            task_=ana::portable::import_task_instance(task_json);
            const auto packet=ana::portable::import_evidence_packet(packet_json);
            if(task_.id!=payload.at("task_instance_id").string() ||
               task_.spec.id!=payload.at("task_spec_id").string() ||
               task_.fingerprint()!=payload.at("task_fingerprint").string() ||
               packet.fingerprint()!=payload.at("evidence_fingerprint").string() ||
               task_.permitted_input.fingerprint()!=packet.fingerprint())
                throw std::invalid_argument("WP-18A RECEIVED payload task/evidence identity is inconsistent");
            execution_=parse_execution_provenance(payload.at("execution"));
            evidence_fingerprint_=payload.at("evidence_fingerprint").string();
            evidence_policy_id_=task_.spec.evidence_policy_id;
            if(evidence_fingerprint_!=task_.permitted_input.fingerprint())
                throw std::invalid_argument("WP-18A RECEIVED evidence fingerprint differs from task input");
            experience_id_=event.experience_id;
            encounter_sequence_=event.encounter_sequence;
            if(experience_id_.empty()||experience_id_content_.count(experience_id_))
                throw std::invalid_argument("resumed WP-18A encounter identity is empty or duplicated");
            experience_id_content_.emplace(experience_id_,
                task_.fingerprint()+"|"+execution_.condition_id+"|"+execution_.run_id);
            experience_sequence_[experience_id_]=encounter_sequence_;
            prediction_.reset();feedback_.clear();execution_status_=ExecutionStatus::Pending;
            evidence_sealed_=false;experience_committed_=false;active_=true;
            last_encounter=event.encounter_sequence;
        } else if(event.type==EventType::CorrectionRecorded) {
            const auto correction=parse_correction_payload(event.payload_json,event.policy_id);
            const auto target=event_owner_.find(correction.target_event_id);
            const auto sequence=experience_sequence_.find(event.experience_id);
            if(target==event_owner_.end()||target->second!=event.experience_id||
               sequence==experience_sequence_.end()||sequence->second!=event.encounter_sequence||
               correction.policy_id!=event.policy_id||
               correction_id_content_.count(correction.correction_id))
                throw std::invalid_argument("WP-18A correction cannot be reconciled to its original encounter");
            correction_id_content_.emplace(correction.correction_id,event.event_id);
        } else {
            if(!active_||event.experience_id!=experience_id_||
               event.encounter_sequence!=encounter_sequence_)
                throw std::invalid_argument("WP-18A event does not match the active encounter projection");
            if(event.type==EventType::EvidenceSealed) {
                if(evidence_sealed_||experience_committed_||
                   payload.at("evidence_fingerprint").string()!=evidence_fingerprint_||
                   payload.at("evidence_policy_id").string()!=evidence_policy_id_||
                   payload.at("task_instance_id").string()!=task_.id)
                    throw std::invalid_argument("WP-18A evidence seal cannot be replayed against current task projection");
                evidence_sealed_=true;
            } else if(event.type==EventType::PredictionCommitted) {
                if(!evidence_sealed_||prediction_||experience_committed_||
                   execution_status_!=ExecutionStatus::Pending)
                    throw std::invalid_argument("WP-18A prediction violates lifecycle order during replay");
                auto prediction=parse_prediction_payload(event.payload_json);
                const auto prediction_json="{\"prediction_id\":"+quote(prediction.prediction_id)+
                    ",\"answer_status\":"+quote(ana::task::answer_status_name(prediction.answer_status))+
                    ",\"answers\":"+answers_json(prediction.answers)+
                    ",\"cited_witness_ids\":"+strings_json(prediction.cited_witness_ids)+"}";
                if(prediction_id_content_.count(prediction.prediction_id))
                    throw std::invalid_argument("WP-18A prediction ID is duplicated during replay");
                prediction_id_content_.emplace(prediction.prediction_id,prediction_json);
                prediction_=std::move(prediction);
                execution_status_=ExecutionStatus::PredictionCommitted;
            } else if(event.type==EventType::FeedbackRecorded) {
                if(!prediction_||experience_committed_||execution_status_!=ExecutionStatus::PredictionCommitted)
                    throw std::invalid_argument("WP-18A feedback violates prediction/commit ordering during replay");
                auto feedback=parse_feedback_payload(event.payload_json);
                if(feedback.available_sequence<encounter_sequence_||feedback.policy_id!=event.policy_id||
                   feedback_id_content_.count(feedback.feedback_id))
                    throw std::invalid_argument("WP-18A feedback identity/availability/policy is invalid during replay");
                feedback_id_content_.emplace(feedback.feedback_id,feedback_json(feedback));
                feedback_.push_back(std::move(feedback));
            } else if(event.type==EventType::ExecutionFailed) {
                if(experience_committed_)throw std::invalid_argument("WP-18A failure follows committed experience");
                const auto status=execution_status_from_name(payload.at("execution_status").string());
                const auto reason=payload.at("reason").string();
                const bool before=status==ExecutionStatus::FailedBeforePrediction||
                                  status==ExecutionStatus::InterruptedBeforePrediction;
                const bool after=status==ExecutionStatus::FailedAfterPrediction||
                                 status==ExecutionStatus::InterruptedAfterPrediction;
                if(reason.empty()||(!before&&!after)||(before&&prediction_)||(after&&!prediction_)||
                   (execution_status_!=ExecutionStatus::Pending&&execution_status_!=ExecutionStatus::PredictionCommitted))
                    throw std::invalid_argument("WP-18A failure state is inconsistent during replay");
                execution_status_=status;
            } else if(event.type==EventType::ExperienceCommitted) {
                if(experience_committed_||!evidence_sealed_)
                    throw std::invalid_argument("WP-18A experience commit is duplicated or lacks sealed evidence");
                const bool prediction_present=payload.at("prediction_present").boolean();
                if(prediction_present!=prediction_.has_value()||
                   payload.at("feedback_count").u64()!=feedback_.size())
                    throw std::invalid_argument("WP-18A experience commit payload differs from replayed projection");
                const auto recorded=execution_status_from_name(payload.at("execution_status").string());
                if(prediction_) {
                    if(execution_status_==ExecutionStatus::PredictionCommitted)
                        execution_status_=ExecutionStatus::Completed;
                    else if(execution_status_!=ExecutionStatus::FailedAfterPrediction&&
                            execution_status_!=ExecutionStatus::InterruptedAfterPrediction)
                        throw std::invalid_argument("WP-18A committed prediction has invalid execution status");
                } else if(execution_status_!=ExecutionStatus::FailedBeforePrediction&&
                          execution_status_!=ExecutionStatus::InterruptedBeforePrediction)
                    throw std::invalid_argument("WP-18A commit without prediction has no pre-prediction failure");
                if(recorded!=execution_status_)
                    throw std::invalid_argument("WP-18A commit status differs from reconstructed projection");
                experience_committed_=true;
            } else if(event.type==EventType::EligibilityReview) {
                if(!experience_committed_||payload.at("reason").string().empty()||
                   payload.at("policy_id").string().empty()||
                   payload.at("policy_id").string()!=event.policy_id)
                    throw std::invalid_argument("WP-18A eligibility review cannot be reconciled");
                (void)integrity_from_name(payload.at("integrity").string());
                (void)access_from_name(payload.at("retrieval").string());
                const auto learning=access_from_name(payload.at("learning").string());
                if(learning==AccessEligibility::Eligible)
                    throw std::invalid_argument("WP-18A replay cannot authorize learning eligibility");
                active_=false;
            } else {
                throw std::invalid_argument("unknown WP-18A event type during projection replay");
            }
        }
        const auto signature=event_signature(event);
        if(event_id_content_.count(event.event_id))
            throw std::invalid_argument("WP-18A event ID is duplicated during projection replay");
        event_id_content_.emplace(event.event_id,signature);
        event_owner_[event.event_id]=event.experience_id;
        events_.push_back(event);
    }
    if(active_)
        throw std::invalid_argument("incomplete WP-18A encounter is read-only after restart; same-identity resume is forbidden by lifecycle policy");
    next_event_sequence_=static_cast<std::uint64_t>(events_.size())+1;
    encounter_sequence_=last_encounter;
}

void ExperienceLedger::require_active() const {
    if(!active_||experience_id_.empty())throw std::logic_error("no active experience encounter");
}
LifecycleEvent ExperienceLedger::append(const std::string& event_id,EventType type,
                                         const std::string& payload,const std::string& actor,
                                         const std::string& policy) {
    require_active();
    if(event_id.empty()||actor.empty()||payload.empty())throw std::invalid_argument("event ID, actor and payload are required");
    LifecycleEvent event;event.event_id=event_id;event.experience_id=experience_id_;
    event.stream_id=stream_id_;event.encounter_sequence=encounter_sequence_;
    event.event_sequence=next_event_sequence_;event.type=type;event.payload_json=payload;
    event.actor_id=actor;event.policy_id=policy;
    if(!events_.empty())event.previous_event_id=events_.back().event_id;
    const auto signature=event_signature(event);
    const auto duplicate=event_id_content_.find(event_id);
    if(duplicate!=event_id_content_.end()){
        if(duplicate->second!=signature)throw std::invalid_argument("event ID reused with different content");
        for(const auto& old:events_)if(old.event_id==event_id)return old;
        throw std::logic_error("event identity index is inconsistent");
    }
    event.seal();
    std::ofstream out(path_,std::ios::binary|std::ios::app);
    if(!out)throw std::runtime_error("cannot open experience journal for append");
    out<<event.canonical_json()<<'\n';out.flush();
    if(!out)throw std::runtime_error("experience event append/flush failed");
    out.close();if(!out)throw std::runtime_error("experience event close failed");
    durable_sync_file(path_);
    events_.push_back(event);event_id_content_.emplace(event_id,signature);event_owner_[event_id]=experience_id_;++next_event_sequence_;
    return event;
}

std::uint64_t ExperienceLedger::begin(const std::string& experience_id,const std::string& event_id,
                                      const ana::task::TaskInstance& task,
                                      const ExecutionProvenance& execution,const std::string& actor) {
    if(active_)throw std::logic_error("previous experience has not completed eligibility review");
    if(experience_id.empty()||experience_id_content_.count(experience_id))
        throw std::invalid_argument("experience ID is empty or already used in this stream");
    execution.validate();
    const auto task_json=ana::portable::export_task_instance(task);
    const auto packet_json=ana::portable::export_evidence_packet(task.permitted_input);
    if(task.id.empty()||task.world_id.empty()||task.spec.id.empty()||task.spec.evidence_policy_id.empty())
        throw std::invalid_argument("task/spec/evidence identity is incomplete");
    experience_id_=experience_id;task_=task;execution_=execution;
    evidence_fingerprint_=task.permitted_input.fingerprint();
    evidence_policy_id_=task.spec.evidence_policy_id;
    prediction_.reset();feedback_.clear();execution_status_=ExecutionStatus::Pending;
    evidence_sealed_=false;experience_committed_=false;active_=true;
    ++encounter_sequence_;
    const std::string payload="{\"encounter_schema_version\":2,\"task_instance_id\":"+quote(task.id)+
       ",\"task_spec_id\":"+quote(task.spec.id)+
       ",\"task_fingerprint\":"+quote(task.fingerprint())+
       ",\"evidence_fingerprint\":"+quote(evidence_fingerprint_)+
       ",\"execution\":{\"run_id\":"+quote(execution.run_id)+
       ",\"condition_id\":"+quote(execution.condition_id)+
       ",\"source_commit\":"+quote(execution.source_commit)+
       ",\"compiler_id\":"+quote(execution.compiler_id)+
       ",\"compiler_version\":"+quote(execution.compiler_version)+
       ",\"cmake_version\":"+quote(execution.cmake_version)+
       ",\"build_type\":"+quote(execution.build_type)+
       ",\"platform\":"+quote(execution.platform)+
       ",\"task_provider_id\":"+quote(execution.task_provider_id)+
       ",\"evaluator_id\":"+quote(execution.evaluator_id)+
       ",\"config_fingerprint\":"+quote(execution.config_fingerprint)+
       ",\"dataset_fingerprint\":"+quote(execution.dataset_fingerprint)+
       ",\"architecture_version\":"+quote(execution.architecture_version)+
       ",\"parameter_version\":"+quote(execution.parameter_version)+
       ",\"checkpoint_ref\":"+(execution.checkpoint_ref?quote(*execution.checkpoint_ref):"null")+"},\"task_json\":"+quote(task_json)+
       ",\"evidence_packet_json\":"+quote(packet_json)+"}";
    try { append(event_id,EventType::Received,payload,actor); }
    catch(...) { active_=false;--encounter_sequence_;throw; }
    experience_id_content_.emplace(experience_id_,task.fingerprint()+"|"+execution.condition_id+"|"+execution.run_id);
    experience_sequence_[experience_id_]=encounter_sequence_;
    return encounter_sequence_;
}
void ExperienceLedger::seal_evidence(const std::string& event_id,const std::string& actor) {
    require_active();if(evidence_sealed_||experience_committed_||execution_status_!=ExecutionStatus::Pending)throw std::logic_error("evidence cannot be sealed in the current lifecycle state");
    const auto payload="{\"evidence_fingerprint\":"+quote(evidence_fingerprint_)+
      ",\"evidence_policy_id\":"+quote(evidence_policy_id_)+
      ",\"task_instance_id\":"+quote(task_.id)+"}";
    append(event_id,EventType::EvidenceSealed,payload,actor);evidence_sealed_=true;
}
void ExperienceLedger::commit_prediction(const std::string& event_id,const PredictionData& prediction,const std::string& actor) {
    require_active();if(!evidence_sealed_)throw std::logic_error("prediction cannot precede evidence seal");
    if(prediction_||experience_committed_||execution_status_!=ExecutionStatus::Pending)throw std::logic_error("prediction is immutable or execution is no longer active");
    prediction.validate();
    if(prediction_id_content_.count(prediction.prediction_id))throw std::invalid_argument("prediction ID is already used in this stream");
    const auto payload="{\"prediction_id\":"+quote(prediction.prediction_id)+
      ",\"answer_status\":"+quote(ana::task::answer_status_name(prediction.answer_status))+
      ",\"answers\":"+answers_json(prediction.answers)+
      ",\"cited_witness_ids\":"+strings_json(prediction.cited_witness_ids)+"}";
    append(event_id,EventType::PredictionCommitted,payload,actor);
    prediction_id_content_.emplace(prediction.prediction_id,payload);
    prediction_=prediction;execution_status_=ExecutionStatus::PredictionCommitted;
}
PredictionData ExperienceLedger::execute_prediction_barrier(
    const std::string& event_id,const std::string& actor,
    const std::function<PredictionData(const ana::task::TaskInstance&)>& architecture,
    const std::function<void(const PredictionData&)>& evaluator) {
    require_active();
    if(!architecture||!evaluator)throw std::invalid_argument("architecture and evaluator callbacks are required");
    const auto prediction=architecture(task_);
    commit_prediction(event_id,prediction,actor);
    // commit_prediction returns only after the JSONL append and flush succeed.
    evaluator(prediction);
    return prediction;
}
void ExperienceLedger::append_feedback(const std::string& event_id,const FeedbackItem& feedback,
                                       bool authorised,const std::string& actor) {
    require_active();if(!prediction_)throw std::logic_error("feedback is forbidden before prediction commitment");
    if(experience_committed_||execution_status_!=ExecutionStatus::PredictionCommitted)throw std::logic_error("feedback is closed after failure or experience commit");
    if(!authorised)throw std::invalid_argument("feedback is disabled unless explicitly authorised by protocol");
    feedback.validate();
    if(feedback.available_sequence<encounter_sequence_)
        throw std::invalid_argument("feedback availability sequence predates the encounter");
    if(feedback_id_content_.count(feedback.feedback_id))throw std::invalid_argument("feedback ID is already used in this stream");
    append(event_id,EventType::FeedbackRecorded,feedback_json(feedback),actor,feedback.policy_id);
    feedback_id_content_.emplace(feedback.feedback_id,feedback_json(feedback));
    feedback_.push_back(feedback);
}
void ExperienceLedger::record_failure(const std::string& event_id,ExecutionStatus status,
                                      const std::string& reason,const std::string& actor) {
    require_active();
    if(experience_committed_||(execution_status_!=ExecutionStatus::Pending&&execution_status_!=ExecutionStatus::PredictionCommitted))
        throw std::logic_error("execution failure is already terminal or experience is committed");
    const bool before=status==ExecutionStatus::FailedBeforePrediction||status==ExecutionStatus::InterruptedBeforePrediction;
    const bool after=status==ExecutionStatus::FailedAfterPrediction||status==ExecutionStatus::InterruptedAfterPrediction;
    if(reason.empty()||(!before&&!after)||(before&&prediction_)||(after&&!prediction_))
        throw std::invalid_argument("failure status does not match prediction state or has no reason");
    append(event_id,EventType::ExecutionFailed,
           "{\"execution_status\":"+quote(execution_status_name(status))+",\"reason\":"+quote(reason)+"}",actor);
    execution_status_=status;
}
void ExperienceLedger::commit_experience(const std::string& event_id,const std::string& actor) {
    require_active();if(!evidence_sealed_||experience_committed_)
        throw std::logic_error("experience requires sealed evidence and may be committed only once");
    if(!prediction_&&execution_status_!=ExecutionStatus::FailedBeforePrediction&&
       execution_status_!=ExecutionStatus::InterruptedBeforePrediction)
        throw std::logic_error("experience requires a prediction or an explicit pre-prediction failure");
    if(prediction_&&execution_status_!=ExecutionStatus::PredictionCommitted&&
       execution_status_!=ExecutionStatus::FailedAfterPrediction&&execution_status_!=ExecutionStatus::InterruptedAfterPrediction)
        throw std::logic_error("prediction exists but execution status is inconsistent");
    if(prediction_&&execution_status_==ExecutionStatus::PredictionCommitted)
        execution_status_=ExecutionStatus::Completed;
    append(event_id,EventType::ExperienceCommitted,
           "{\"execution_status\":"+quote(execution_status_name(execution_status_))+
           ",\"prediction_present\":"+(prediction_?"true":"false")+
           ",\"feedback_count\":"+std::to_string(feedback_.size())+"}",actor);
    experience_committed_=true;
}
void ExperienceLedger::review_eligibility(const std::string& event_id,const EligibilityDecision& decision,
                                          const std::string& actor) {
    require_active();if(!experience_committed_)throw std::logic_error("eligibility review requires committed experience");
    decision.validate();
    const auto payload="{\"integrity\":"+quote(integrity_name(decision.integrity))+
      ",\"retrieval\":"+quote(access_name(decision.retrieval))+
      ",\"learning\":"+quote(access_name(decision.learning))+
      ",\"reason\":"+quote(decision.reason)+",\"policy_id\":"+quote(decision.policy_id)+"}";
    append(event_id,EventType::EligibilityReview,payload,actor,decision.policy_id);
    active_=false;
}
void ExperienceLedger::append_correction(const std::string& event_id,const CorrectionItem& correction,
                                         const std::string& actor) {
    correction.validate();
    if(correction_id_content_.count(correction.correction_id))throw std::invalid_argument("correction ID is already used in this stream");
    if(event_id.empty()||actor.empty())throw std::invalid_argument("correction event ID and actor are required");
    const auto target=event_owner_.find(correction.target_event_id);
    if(target==event_owner_.end())throw std::invalid_argument("correction target event is not present in this stream");
    const auto sequence=experience_sequence_.find(target->second);
    if(sequence==experience_sequence_.end())throw std::logic_error("correction target experience sequence is missing");
    LifecycleEvent event;event.event_id=event_id;event.experience_id=target->second;
    event.stream_id=stream_id_;event.encounter_sequence=sequence->second;
    event.event_sequence=next_event_sequence_;event.type=EventType::CorrectionRecorded;
    event.actor_id=actor;event.policy_id=correction.policy_id;
    event.payload_json="{\"correction_id\":"+quote(correction.correction_id)+
      ",\"target_event_id\":"+quote(correction.target_event_id)+
      ",\"operation\":"+quote(correction.operation)+
      ",\"source_id\":"+quote(correction.source_id)+
      ",\"reason\":"+quote(correction.reason)+
      ",\"content_json\":"+quote(correction.content_json)+"}";
    if(!events_.empty())event.previous_event_id=events_.back().event_id;
    const auto signature=event_signature(event);
    const auto duplicate=event_id_content_.find(event_id);
    if(duplicate!=event_id_content_.end()){
        if(duplicate->second!=signature)throw std::invalid_argument("correction event ID reused with different content");
        return;
    }
    event.seal();
    std::ofstream out(path_,std::ios::binary|std::ios::app);
    if(!out)throw std::runtime_error("cannot open experience journal for correction append");
    out<<event.canonical_json()<<'\n';out.flush();
    if(!out)throw std::runtime_error("experience correction append/flush failed");
    out.close();if(!out)throw std::runtime_error("experience correction close failed");
    durable_sync_file(path_);
    events_.push_back(event);event_id_content_.emplace(event_id,signature);
    event_owner_[event_id]=target->second;correction_id_content_.emplace(correction.correction_id,event_id);++next_event_sequence_;
}
LearnerProjection ExperienceLedger::learner_projection() const {
    require_active();
    LearnerProjection p;p.experience_id=experience_id_;p.stream_id=stream_id_;
    p.encounter_sequence=encounter_sequence_;p.task_instance_json=ana::portable::export_task_instance(task_);
    p.execution=execution_;p.evidence_fingerprint=evidence_fingerprint_;p.evidence_policy_id=evidence_policy_id_;
    p.prediction=prediction_;p.authorised_feedback=feedback_;p.execution_status=execution_status_;return p;
}
LearnerProjection ExperienceLedger::committed_projection() const {
    if(active_||!experience_committed_)
        throw std::logic_error("committed projection is available only after the encounter is closed");
    LearnerProjection p;p.experience_id=experience_id_;p.stream_id=stream_id_;
    p.encounter_sequence=encounter_sequence_;p.task_instance_json=ana::portable::export_task_instance(task_);
    p.execution=execution_;p.evidence_fingerprint=evidence_fingerprint_;p.evidence_policy_id=evidence_policy_id_;
    p.prediction=prediction_;p.authorised_feedback=feedback_;p.execution_status=execution_status_;return p;
}
void ExperienceLedger::verify_journal() const {
    verify_journal_file(path_);
    std::ifstream in(path_,std::ios::binary);if(!in)throw std::runtime_error("cannot read experience journal");
    std::string line;std::size_t index=0;
    while(std::getline(in,line)){
        if(index>=events_.size())throw std::invalid_argument("journal contains an untracked event");
        const auto& event=events_[index];event.verify();
        if(line!=event.canonical_json())throw std::invalid_argument("journal bytes differ from sealed event");
        ++index;
    }
    if(!in.eof()||index!=events_.size())throw std::invalid_argument("journal is truncated or incomplete");
}

namespace {
std::vector<LifecycleEvent> read_verified_experience_journal(
    const std::filesystem::path& path,bool collect_events) {
    std::ifstream lines(path,std::ios::binary);
    if(!lines)throw std::runtime_error("cannot read experience journal file");
    std::string line,stream_id,previous_id;
    std::map<std::string,std::uint64_t> encounter_sequences;
    std::set<std::string> event_ids;
    std::uint64_t expected_event_sequence=1,expected_encounter_sequence=1;
    std::vector<LifecycleEvent> recovered;
    while(std::getline(lines,line)){
        if(lines.eof())throw std::invalid_argument("experience journal has a truncated final line");
        if(line.empty())throw std::invalid_argument("experience journal contains a blank line");
        LifecycleEvent event;
        event.event_id=json_string_field(line,"event_id");
        event.experience_id=json_string_field(line,"experience_id");
        event.stream_id=json_string_field(line,"stream_id");
        event.encounter_sequence=json_u64_field(line,"encounter_sequence");
        event.event_sequence=json_u64_field(line,"event_sequence");
        event.type=event_type_from_name(json_string_field(line,"event_type"));
        event.payload_json=json_string_field(line,"payload_json");
        event.actor_id=json_string_field(line,"actor_id");
        event.policy_id=json_string_field(line,"policy_id");
        event.previous_event_id=json_string_field(line,"previous_event_id");
        event.digest_sha256=json_string_field(line,"digest_sha256");
        if(event.event_sequence!=expected_event_sequence++)
            throw std::invalid_argument("experience journal event sequence is not contiguous");
        if(stream_id.empty())stream_id=event.stream_id;
        if(event.stream_id!=stream_id)throw std::invalid_argument("experience journal mixes stream identities");
        if(event.previous_event_id!=previous_id)
            throw std::invalid_argument("experience journal previous-event chain is broken");
        if(event.event_id.empty()||!event_ids.insert(event.event_id).second)
            throw std::invalid_argument("experience journal has an empty or duplicate event ID");
        if(event.type==EventType::Received){
            if(encounter_sequences.count(event.experience_id)||
               event.encounter_sequence!=expected_encounter_sequence++)
                throw std::invalid_argument("experience journal encounter sequence/identity is invalid");
            encounter_sequences.emplace(event.experience_id,event.encounter_sequence);
        }else{
            const auto found=encounter_sequences.find(event.experience_id);
            if(found==encounter_sequences.end()||found->second!=event.encounter_sequence)
                throw std::invalid_argument("journal event references an unknown experience or wrong encounter sequence");
        }
        event.verify();
        if(event.canonical_json()!=line)
            throw std::invalid_argument("journal event is not in canonical schema form");
        previous_id=event.event_id;
        if(collect_events)recovered.push_back(std::move(event));
    }
    if(lines.bad())throw std::runtime_error("I/O error while reading experience journal");
    return recovered;
}
}
std::vector<LifecycleEvent> ExperienceLedger::read_verified_journal(const std::filesystem::path& path) {
    return read_verified_experience_journal(path,true);
}
void ExperienceLedger::verify_journal_file(const std::filesystem::path& path) {
    (void)read_verified_experience_journal(path,false);
}
} // namespace ana::experience
