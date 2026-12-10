#include "ana_experience_integration.hpp"

#include "ana_protocol.hpp"
#include "ana_json_internal.hpp"

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>
#if defined(__unix__) || defined(__APPLE__)
#include <fcntl.h>
#include <unistd.h>
#elif defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#endif

namespace ana::experience {
namespace {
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
std::string strings_json(std::vector<std::string> values) {
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
    std::string out="[";
    for (std::size_t i=0;i<values.size();++i) { if(i) out+=","; out+=quote(values[i]); }
    return out+"]";
}
std::string access_name(AccessEligibility value) {
    switch(value) {
    case AccessEligibility::Eligible:return "ELIGIBLE";
    case AccessEligibility::Deferred:return "DEFERRED";
    case AccessEligibility::Excluded:return "EXCLUDED";
    }
    throw std::invalid_argument("unknown reference eligibility");
}
bool digest_shape(const std::string& value) {
    if(value.size()!=64)return false;
    return std::all_of(value.begin(),value.end(),[](unsigned char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');
    });
}
void require_unique_nonempty(const std::vector<std::string>& values,const char* label) {
    std::set<std::string> seen;
    for(const auto& value:values)
        if(value.empty()||!seen.insert(value).second)
            throw std::invalid_argument(std::string(label)+" contains an empty or duplicate identity");
}
void durable_sync_file(const std::filesystem::path& path) {
#if defined(__unix__) || defined(__APPLE__)
    const int fd=::open(path.c_str(),O_WRONLY);
    if(fd<0)throw std::runtime_error("cannot open WP-18B journal for fsync");
    const int result=::fsync(fd);const int saved=errno;::close(fd);
    if(result!=0)throw std::runtime_error("WP-18B journal fsync failed: "+std::string(std::strerror(saved)));
#elif defined(_WIN32)
    const int fd=::_open(path.string().c_str(),_O_WRONLY|_O_BINARY);
    if(fd<0)throw std::runtime_error("cannot open WP-18B journal for durable commit");
    const int result=::_commit(fd);const int saved=errno;::_close(fd);
    if(result!=0)throw std::runtime_error("WP-18B journal durable commit failed: "+std::string(std::strerror(saved)));
#else
    (void)path;
    throw std::runtime_error("durable WP-18B journal commit is unsupported on this platform");
#endif
}
void durable_sync_directory(const std::filesystem::path& path) {
#if defined(__unix__) || defined(__APPLE__)
    const auto dir=path.has_parent_path()?path.parent_path():std::filesystem::path(".");
    const int fd=::open(dir.c_str(),O_RDONLY);
    if(fd<0)throw std::runtime_error("cannot open WP-18B journal directory for fsync");
    const int result=::fsync(fd);const int saved=errno;::close(fd);
    if(result!=0)throw std::runtime_error("WP-18B directory fsync failed: "+std::string(std::strerror(saved)));
#else
    (void)path;
#endif
}
std::size_t find_unescaped_marker(const std::string& json,const std::string& marker,std::size_t from=0) {
    auto pos=from;
    while((pos=json.find(marker,pos))!=std::string::npos) {
        if(pos==0||json[pos-1]!='\\')return pos;
        ++pos;
    }
    return std::string::npos;
}
std::string json_string_field(const std::string& json,const std::string& key) {
    const auto marker="\""+key+"\":\"";
    const auto start=find_unescaped_marker(json,marker);
    if(start==std::string::npos||find_unescaped_marker(json,marker,start+marker.size())!=std::string::npos)
        throw std::invalid_argument("WP-18B journal missing/duplicate string field: "+key);
    std::size_t p=start+marker.size();std::string out;
    while(p<json.size()) {
        const char c=json[p++];
        if(c=='"')return out;
        if(c!='\\'){out.push_back(c);continue;}
        if(p>=json.size())throw std::invalid_argument("truncated WP-18B JSON escape");
        const char e=json[p++];
        switch(e) {
        case '"':out.push_back('"');break;
        case '\\':out.push_back('\\');break;
        case '/':out.push_back('/');break;
        case 'b':out.push_back('\b');break;
        case 'f':out.push_back('\f');break;
        case 'n':out.push_back('\n');break;
        case 'r':out.push_back('\r');break;
        case 't':out.push_back('\t');break;
        case 'u': {
            if(p+4>json.size())throw std::invalid_argument("truncated WP-18B unicode escape");
            unsigned cp=0;
            for(int i=0;i<4;++i) {
                const char h=json[p++];cp<<=4;
                if(h>='0'&&h<='9')cp|=static_cast<unsigned>(h-'0');
                else if(h>='a'&&h<='f')cp|=static_cast<unsigned>(h-'a'+10);
                else throw std::invalid_argument("invalid WP-18B unicode escape");
            }
            if(cp>0x7f)throw std::invalid_argument("non-ASCII escaped code point is not canonical");
            out.push_back(static_cast<char>(cp));break;
        }
        default:throw std::invalid_argument("non-canonical WP-18B JSON escape");
        }
    }
    throw std::invalid_argument("unterminated WP-18B journal string");
}
std::uint64_t json_u64_field(const std::string& json,const std::string& key) {
    const auto marker="\""+key+"\":";
    const auto start=find_unescaped_marker(json,marker);
    if(start==std::string::npos||find_unescaped_marker(json,marker,start+marker.size())!=std::string::npos)
        throw std::invalid_argument("WP-18B journal missing/duplicate numeric field: "+key);
    auto p=start+marker.size(),end=p;
    while(end<json.size()&&json[end]>='0'&&json[end]<='9')++end;
    if(end==p)throw std::invalid_argument("malformed WP-18B journal number: "+key);
    std::size_t used=0;const auto value=std::stoull(json.substr(p,end-p),&used);
    if(used!=end-p)throw std::invalid_argument("malformed WP-18B journal number: "+key);
    return value;
}

const ana::detail::JsonValue& object_field(const ana::detail::JsonValue& value,const char* key) {
    return value.at(key);
}
std::string json_string(const ana::detail::JsonValue& value) { return value.string(); }
std::uint64_t json_integer(const ana::detail::JsonValue& value) { return value.u64(); }
std::vector<std::string> json_strings(const ana::detail::JsonValue& value) {
    if(value.type!=ana::detail::JsonValue::Type::Array)
        throw std::invalid_argument("WP-18B JSON field is not an array");
    std::vector<std::string> out;
    out.reserve(value.array.size());
    for(const auto& item:value.array)out.push_back(item.string());
    return out;
}
ana::history::RecordKind record_kind_from_name(const std::string& value) {
    if(value=="SOE_STATE_SNAPSHOT")return ana::history::RecordKind::SoeStateSnapshot;
    if(value=="SOE_CYCLE_TRACE")return ana::history::RecordKind::SoeCycleTrace;
    if(value=="EXPERIENCE_EVENT")return ana::history::RecordKind::ExperienceEvent;
    throw std::invalid_argument("unknown historical reference kind in WP-18B bundle");
}
ana::history::HistoricalReference parse_historical_reference(const ana::detail::JsonValue& value) {
    ana::history::HistoricalReference out;
    out.schema_version=static_cast<std::uint32_t>(json_integer(object_field(value,"schema_version")));
    out.kind=record_kind_from_name(json_string(object_field(value,"kind")));
    out.record_id=json_string(object_field(value,"record_id"));
    out.stream_id=json_string(object_field(value,"stream_id"));
    out.experience_id=json_string(object_field(value,"experience_id"));
    out.encounter_sequence=json_integer(object_field(value,"encounter_sequence"));
    out.item_sequence=json_integer(object_field(value,"item_sequence"));
    out.cycle_id=json_string(object_field(value,"cycle_id"));
    out.capture_point=json_string(object_field(value,"capture_point"));
    out.source_commit=json_string(object_field(value,"source_commit"));
    out.config_fingerprint=json_string(object_field(value,"config_fingerprint"));
    out.digest_sha256=json_string(object_field(value,"digest_sha256"));
    out.payload_bytes=json_integer(object_field(value,"payload_bytes"));
    out.access_policy_id=json_string(object_field(value,"access_policy_id"));
    out.retention_class=json_string(object_field(value,"retention_class"));
    out.validate();return out;
}
EncounterSequenceMapping parse_sequence_mapping(const ana::detail::JsonValue& value) {
    EncounterSequenceMapping out;
    out.mapping_id=json_string(object_field(value,"mapping_id"));
    out.version=static_cast<std::uint32_t>(json_integer(object_field(value,"version")));
    out.experience_stream_id=json_string(object_field(value,"experience_stream_id"));
    out.experience_sequence=json_integer(object_field(value,"experience_sequence"));
    out.hlg_stream_id=json_string(object_field(value,"hlg_stream_id"));
    out.hlg_as_of_sequence=json_integer(object_field(value,"hlg_as_of_sequence"));
    out.validate();return out;
}
HlgContextReference parse_hlg_context_reference(const ana::detail::JsonValue& value) {
    HlgContextReference out;
    out.context_id=json_string(object_field(value,"context_id"));
    out.hlg_stream_id=json_string(object_field(value,"hlg_stream_id"));
    out.world_id=json_string(object_field(value,"world_id"));
    out.world_schema_version=static_cast<std::uint32_t>(json_integer(object_field(value,"world_schema_version")));
    out.world_fingerprint=json_string(object_field(value,"world_fingerprint"));
    out.as_of_sequence=json_integer(object_field(value,"as_of_sequence"));
    out.content_digest=json_string(object_field(value,"content_digest"));
    out.decision=json_string(object_field(value,"decision"));
    out.policy_id=json_string(object_field(value,"policy_id"));
    out.policy_version=json_string(object_field(value,"policy_version"));
    out.source_revision=json_string(object_field(value,"source_revision"));
    out.hlg_source_pin=json_string(object_field(value,"hlg_source_pin"));
    out.sequence_mapping_id=json_string(object_field(value,"sequence_mapping_id"));
    out.assertion_lineage_ids=json_strings(object_field(value,"assertion_lineage_ids"));
    out.revision_lineage_ids=json_strings(object_field(value,"revision_lineage_ids"));
    out.evidence_ids=json_strings(object_field(value,"evidence_ids"));
    out.validate();return out;
}
HlgTrajectoryReference parse_hlg_trajectory_reference(const ana::detail::JsonValue& value) {
    HlgTrajectoryReference out;
    out.trajectory_id=json_string(object_field(value,"trajectory_id"));
    out.hlg_stream_id=json_string(object_field(value,"hlg_stream_id"));
    out.world_id=json_string(object_field(value,"world_id"));
    out.world_schema_version=static_cast<std::uint32_t>(json_integer(object_field(value,"world_schema_version")));
    out.world_fingerprint=json_string(object_field(value,"world_fingerprint"));
    out.as_of_sequence=json_integer(object_field(value,"as_of_sequence"));
    out.content_digest=json_string(object_field(value,"content_digest"));
    out.decision=json_string(object_field(value,"decision"));
    out.policy_id=json_string(object_field(value,"policy_id"));
    out.policy_version=json_string(object_field(value,"policy_version"));
    out.source_revision=json_string(object_field(value,"source_revision"));
    out.hlg_source_pin=json_string(object_field(value,"hlg_source_pin"));
    out.sequence_mapping_id=json_string(object_field(value,"sequence_mapping_id"));
    out.assertion_lineage_ids=json_strings(object_field(value,"assertion_lineage_ids"));
    out.revision_lineage_ids=json_strings(object_field(value,"revision_lineage_ids"));
    out.evidence_ids=json_strings(object_field(value,"evidence_ids"));
    out.validate();return out;
}
ExperienceReferenceBundle parse_reference_bundle(const std::string& payload) {
    const auto root=ana::detail::parse_json_value(payload);
    ExperienceReferenceBundle out;
    out.schema_version=static_cast<std::uint32_t>(json_integer(object_field(root,"schema_version")));
    out.bundle_id=json_string(object_field(root,"bundle_id"));
    out.experience_id=json_string(object_field(root,"experience_id"));
    out.stream_id=json_string(object_field(root,"stream_id"));
    out.encounter_sequence=json_integer(object_field(root,"encounter_sequence"));
    out.experience_commit_event_id=json_string(object_field(root,"experience_commit_event_id"));
    out.experience_commit_digest_sha256=json_string(object_field(root,"experience_commit_digest_sha256"));
    out.producer_id=json_string(object_field(root,"producer_id"));
    out.source_revision=json_string(object_field(root,"source_revision"));
    out.bundle_policy_id=json_string(object_field(root,"bundle_policy_id"));
    out.bundle_policy_version=static_cast<std::uint32_t>(json_integer(object_field(root,"bundle_policy_version")));
    out.absence_reason=json_string(object_field(root,"absence_reason"));
    const auto& soe=object_field(root,"soe_references");
    if(soe.type!=ana::detail::JsonValue::Type::Array)throw std::invalid_argument("WP-18B SOE references is not an array");
    for(const auto& item:soe.array)out.soe_references.push_back(parse_historical_reference(item));
    const auto& mappings=object_field(root,"sequence_mappings");
    if(mappings.type!=ana::detail::JsonValue::Type::Array)throw std::invalid_argument("WP-18B sequence mappings is not an array");
    for(const auto& item:mappings.array)out.sequence_mappings.push_back(parse_sequence_mapping(item));
    const auto& contexts=object_field(root,"hlg_contexts");
    if(contexts.type!=ana::detail::JsonValue::Type::Array)throw std::invalid_argument("WP-18B HLG contexts is not an array");
    for(const auto& item:contexts.array)out.hlg_contexts.push_back(parse_hlg_context_reference(item));
    const auto& trajectories=object_field(root,"hlg_trajectories");
    if(trajectories.type!=ana::detail::JsonValue::Type::Array)throw std::invalid_argument("WP-18B HLG trajectories is not an array");
    for(const auto& item:trajectories.array)out.hlg_trajectories.push_back(parse_hlg_trajectory_reference(item));
    if(out.canonical_json()!=payload)
        throw std::invalid_argument("WP-18B reference bundle payload is not canonical");
    return out;
}
ReferenceEligibilityReview parse_reference_review(const std::string& payload) {
    const auto root=ana::detail::parse_json_value(payload);
    ReferenceEligibilityReview out;
    out.review_id=json_string(object_field(root,"review_id"));
    out.bundle_id=json_string(object_field(root,"bundle_id"));
    const auto integrity=json_string(object_field(root,"integrity"));
    if(integrity=="VALID")out.integrity=ReferenceIntegrity::Valid;
    else if(integrity=="INCOMPLETE")out.integrity=ReferenceIntegrity::Incomplete;
    else throw std::invalid_argument("unknown WP-18B reference integrity value");
    const auto retrieval=json_string(object_field(root,"retrieval"));
    const auto learning=json_string(object_field(root,"learning"));
    const auto parse_access=[](const std::string& v) {
        if(v=="ELIGIBLE")return AccessEligibility::Eligible;
        if(v=="DEFERRED")return AccessEligibility::Deferred;
        if(v=="EXCLUDED")return AccessEligibility::Excluded;
        throw std::invalid_argument("unknown WP-18B access eligibility");
    };
    out.retrieval=parse_access(retrieval);out.learning=parse_access(learning);
    out.reason=json_string(object_field(root,"reason"));
    out.policy_id=json_string(object_field(root,"policy_id"));
    out.policy_version=static_cast<std::uint32_t>(json_integer(object_field(root,"policy_version")));
    if(out.canonical_json()!=payload)
        throw std::invalid_argument("WP-18B eligibility review payload is not canonical");
    return out;
}

}

void EncounterSequenceMapping::validate() const {
    if(mapping_id.empty()||version==0||experience_stream_id.empty()||experience_sequence==0||
       hlg_stream_id.empty()||hlg_as_of_sequence==0)
        throw std::invalid_argument("HLG encounter sequence mapping is incomplete");
}
std::string EncounterSequenceMapping::canonical_json() const {
    validate();
    return "{\"mapping_id\":"+quote(mapping_id)+",\"version\":"+std::to_string(version)+
      ",\"experience_stream_id\":"+quote(experience_stream_id)+
      ",\"experience_sequence\":"+std::to_string(experience_sequence)+
      ",\"hlg_stream_id\":"+quote(hlg_stream_id)+
      ",\"hlg_as_of_sequence\":"+std::to_string(hlg_as_of_sequence)+"}";
}

void HlgContextReference::validate() const {
    static const std::set<std::string> decisions={"ACCEPT","ABSTAIN","NOVEL","AMBIGUOUS","CONFLICT","CAPACITY_EXCEEDED"};
    if(context_id.empty()||hlg_stream_id.empty()||world_id.empty()||world_schema_version==0||
       world_fingerprint.empty()||as_of_sequence==0||content_digest.empty()||
       !decisions.count(decision)||policy_id.empty()||policy_version.empty()||
       source_revision.empty()||hlg_source_pin.empty()||sequence_mapping_id.empty())
        throw std::invalid_argument("HLG context reference is incomplete");
    require_unique_nonempty(assertion_lineage_ids,"HLG context assertion lineage");
    require_unique_nonempty(revision_lineage_ids,"HLG context revision lineage");
    require_unique_nonempty(evidence_ids,"HLG context evidence lineage");
    if(decision=="ACCEPT"&&(assertion_lineage_ids.empty()||evidence_ids.empty()))
        throw std::invalid_argument("accepted HLG context requires exact assertion and evidence lineage");
}
std::string HlgContextReference::canonical_json() const {
    validate();
    return "{\"context_id\":"+quote(context_id)+",\"hlg_stream_id\":"+quote(hlg_stream_id)+
      ",\"world_id\":"+quote(world_id)+",\"world_schema_version\":"+std::to_string(world_schema_version)+
      ",\"world_fingerprint\":"+quote(world_fingerprint)+",\"as_of_sequence\":"+std::to_string(as_of_sequence)+
      ",\"content_digest\":"+quote(content_digest)+",\"decision\":"+quote(decision)+
      ",\"policy_id\":"+quote(policy_id)+",\"policy_version\":"+quote(policy_version)+
      ",\"source_revision\":"+quote(source_revision)+",\"hlg_source_pin\":"+quote(hlg_source_pin)+
      ",\"sequence_mapping_id\":"+quote(sequence_mapping_id)+
      ",\"assertion_lineage_ids\":"+strings_json(assertion_lineage_ids)+
      ",\"revision_lineage_ids\":"+strings_json(revision_lineage_ids)+
      ",\"evidence_ids\":"+strings_json(evidence_ids)+"}";
}

void HlgTrajectoryReference::validate() const {
    static const std::set<std::string> decisions={"ACCEPT","ABSTAIN","NOVEL","AMBIGUOUS","CONFLICT","CAPACITY_EXCEEDED"};
    if(trajectory_id.empty()||hlg_stream_id.empty()||world_id.empty()||world_schema_version==0||
       world_fingerprint.empty()||as_of_sequence==0||content_digest.empty()||
       !decisions.count(decision)||policy_id.empty()||policy_version.empty()||
       source_revision.empty()||hlg_source_pin.empty()||sequence_mapping_id.empty())
        throw std::invalid_argument("HLG trajectory reference is incomplete");
    require_unique_nonempty(assertion_lineage_ids,"HLG trajectory assertion lineage");
    require_unique_nonempty(revision_lineage_ids,"HLG trajectory revision lineage");
    require_unique_nonempty(evidence_ids,"HLG trajectory evidence lineage");
    if(decision=="ACCEPT"&&(assertion_lineage_ids.empty()||evidence_ids.empty()))
        throw std::invalid_argument("accepted HLG trajectory requires exact assertion and evidence lineage");
}
std::string HlgTrajectoryReference::canonical_json() const {
    validate();
    return "{\"trajectory_id\":"+quote(trajectory_id)+",\"hlg_stream_id\":"+quote(hlg_stream_id)+
      ",\"world_id\":"+quote(world_id)+",\"world_schema_version\":"+std::to_string(world_schema_version)+
      ",\"world_fingerprint\":"+quote(world_fingerprint)+",\"as_of_sequence\":"+std::to_string(as_of_sequence)+
      ",\"content_digest\":"+quote(content_digest)+",\"decision\":"+quote(decision)+
      ",\"policy_id\":"+quote(policy_id)+",\"policy_version\":"+quote(policy_version)+
      ",\"source_revision\":"+quote(source_revision)+",\"hlg_source_pin\":"+quote(hlg_source_pin)+
      ",\"sequence_mapping_id\":"+quote(sequence_mapping_id)+
      ",\"assertion_lineage_ids\":"+strings_json(assertion_lineage_ids)+
      ",\"revision_lineage_ids\":"+strings_json(revision_lineage_ids)+
      ",\"evidence_ids\":"+strings_json(evidence_ids)+"}";
}

void ExperienceReferenceBundle::validate(const LifecycleEvent& committed) const {
    if(schema_version!=1||bundle_id.empty()||experience_id.empty()||stream_id.empty()||
       encounter_sequence==0||experience_commit_event_id.empty()||
       !digest_shape(experience_commit_digest_sha256)||producer_id.empty()||source_revision.empty()||
       bundle_policy_id.empty()||bundle_policy_version==0)
        throw std::invalid_argument("experience reference bundle identity/provenance is incomplete");
    if(committed.type!=EventType::ExperienceCommitted||committed.event_id!=experience_commit_event_id||
       committed.experience_id!=experience_id||committed.stream_id!=stream_id||
       committed.encounter_sequence!=encounter_sequence||committed.digest_sha256!=experience_commit_digest_sha256)
        throw std::invalid_argument("reference bundle does not bind to the exact WP-18A experience commit");
    std::set<std::string> history_ids;
    for(const auto& ref:soe_references) {
        ref.validate();
        if(ref.kind==ana::history::RecordKind::ExperienceEvent)
            throw std::invalid_argument("recursive WP-16 experience-event references are not allowed in WP-18B");
        if(ref.stream_id!=stream_id||ref.experience_id!=experience_id||
           ref.encounter_sequence!=encounter_sequence)
            throw std::invalid_argument("WP-16 reference does not match encounter identity");
        if(!history_ids.insert(ref.record_id).second)
            throw std::invalid_argument("duplicate WP-16 historical reference ID");
    }
    std::map<std::string,EncounterSequenceMapping> mappings;
    for(const auto& mapping:sequence_mappings) {
        mapping.validate();
        if(mapping.experience_stream_id!=stream_id||mapping.experience_sequence!=encounter_sequence)
            throw std::invalid_argument("HLG sequence mapping does not bind this experience encounter");
        if(!mappings.emplace(mapping.mapping_id,mapping).second)
            throw std::invalid_argument("duplicate HLG sequence mapping ID");
    }
    std::set<std::string> context_ids,trajectory_ids;
    for(const auto& ref:hlg_contexts) {
        ref.validate();
        const auto it=mappings.find(ref.sequence_mapping_id);
        if(it==mappings.end()||it->second.hlg_stream_id!=ref.hlg_stream_id||
           it->second.hlg_as_of_sequence!=ref.as_of_sequence)
            throw std::invalid_argument("HLG context has no exact versioned encounter/as-of mapping");
        if(!context_ids.insert(ref.context_id).second)
            throw std::invalid_argument("duplicate HLG context reference ID");
    }
    for(const auto& ref:hlg_trajectories) {
        ref.validate();
        const auto it=mappings.find(ref.sequence_mapping_id);
        if(it==mappings.end()||it->second.hlg_stream_id!=ref.hlg_stream_id||
           it->second.hlg_as_of_sequence!=ref.as_of_sequence)
            throw std::invalid_argument("HLG trajectory has no exact versioned encounter/as-of mapping");
        if(!trajectory_ids.insert(ref.trajectory_id).second)
            throw std::invalid_argument("duplicate HLG trajectory reference ID");
    }
    if(!soe_references.empty()||!hlg_contexts.empty()||!hlg_trajectories.empty()) {
        if(!absence_reason.empty())
            throw std::invalid_argument("non-empty reference bundle cannot carry an absence reason");
    }
}
std::string ExperienceReferenceBundle::canonical_json() const {
    std::ostringstream out;
    out<<"{\"schema_version\":"<<schema_version<<",\"bundle_id\":"<<quote(bundle_id)
       <<",\"experience_id\":"<<quote(experience_id)<<",\"stream_id\":"<<quote(stream_id)
       <<",\"encounter_sequence\":"<<encounter_sequence
       <<",\"experience_commit_event_id\":"<<quote(experience_commit_event_id)
       <<",\"experience_commit_digest_sha256\":"<<quote(experience_commit_digest_sha256)
       <<",\"producer_id\":"<<quote(producer_id)<<",\"source_revision\":"<<quote(source_revision)
       <<",\"bundle_policy_id\":"<<quote(bundle_policy_id)
       <<",\"bundle_policy_version\":"<<bundle_policy_version
       <<",\"absence_reason\":"<<quote(absence_reason)<<",\"soe_references\":[";
    auto history=soe_references;
    std::sort(history.begin(),history.end(),[](const auto& a,const auto& b){return a.record_id<b.record_id;});
    for(std::size_t i=0;i<history.size();++i){if(i)out<<",";out<<history[i].canonical_json();}
    out<<"],\"sequence_mappings\":[";
    auto mappings=sequence_mappings;
    std::sort(mappings.begin(),mappings.end(),[](const auto& a,const auto& b){return a.mapping_id<b.mapping_id;});
    for(std::size_t i=0;i<mappings.size();++i){if(i)out<<",";out<<mappings[i].canonical_json();}
    out<<"],\"hlg_contexts\":[";
    auto contexts=hlg_contexts;
    std::sort(contexts.begin(),contexts.end(),[](const auto& a,const auto& b){return a.context_id<b.context_id;});
    for(std::size_t i=0;i<contexts.size();++i){if(i)out<<",";out<<contexts[i].canonical_json();}
    out<<"],\"hlg_trajectories\":[";
    auto trajectories=hlg_trajectories;
    std::sort(trajectories.begin(),trajectories.end(),[](const auto& a,const auto& b){return a.trajectory_id<b.trajectory_id;});
    for(std::size_t i=0;i<trajectories.size();++i){if(i)out<<",";out<<trajectories[i].canonical_json();}
    out<<"]}";
    return out.str();
}

HlgContextReference make_hlg_context_reference(const ana::hlg::ContextRecord& context,
                                               const EncounterSequenceMapping& mapping) {
    HlgContextReference out;
    out.context_id=context.id;out.hlg_stream_id=context.stream_id;
    out.world_id=context.world.world_id;out.world_schema_version=context.world.schema_version;
    out.world_fingerprint=context.world.fingerprint;out.as_of_sequence=context.as_of_sequence;
    out.content_digest=context.content_digest;out.decision=ana::hlg::context_decision_name(context.decision.kind);
    out.policy_id=context.derivation_policy_id;out.policy_version=context.policy_version;
    out.source_revision=context.source_revision;out.hlg_source_pin=context.hlg_source_pin;
    out.sequence_mapping_id=mapping.mapping_id;
    out.assertion_lineage_ids=context.lineage_assertion_ids;
    out.revision_lineage_ids=context.lineage_revision_ids;
    for(const auto& evidence:context.source_evidence)out.evidence_ids.push_back(evidence.evidence_id);
    std::sort(out.evidence_ids.begin(),out.evidence_ids.end());
    out.evidence_ids.erase(std::unique(out.evidence_ids.begin(),out.evidence_ids.end()),out.evidence_ids.end());
    out.validate();return out;
}
HlgTrajectoryReference make_hlg_trajectory_reference(const ana::hlg::TrajectoryRecord& trajectory,
                                                     const EncounterSequenceMapping& mapping) {
    HlgTrajectoryReference out;
    out.trajectory_id=trajectory.id;out.hlg_stream_id=trajectory.stream_id;
    out.world_id=trajectory.world.world_id;out.world_schema_version=trajectory.world.schema_version;
    out.world_fingerprint=trajectory.world.fingerprint;out.as_of_sequence=trajectory.as_of_sequence;
    out.content_digest=trajectory.content_digest;out.decision=ana::hlg::context_decision_name(trajectory.decision.kind);
    out.policy_id=trajectory.derivation_policy_id;out.policy_version=trajectory.policy_version;
    out.source_revision=trajectory.source_revision;out.hlg_source_pin=trajectory.hlg_source_pin;
    out.sequence_mapping_id=mapping.mapping_id;
    out.assertion_lineage_ids=trajectory.lineage_assertion_ids;
    out.revision_lineage_ids=trajectory.lineage_revision_ids;
    for(const auto& evidence:trajectory.source_evidence)out.evidence_ids.push_back(evidence.evidence_id);
    std::sort(out.evidence_ids.begin(),out.evidence_ids.end());
    out.evidence_ids.erase(std::unique(out.evidence_ids.begin(),out.evidence_ids.end()),out.evidence_ids.end());
    out.validate();return out;
}

const char* reference_integrity_name(ReferenceIntegrity value) noexcept {
    switch(value){case ReferenceIntegrity::Valid:return "VALID";case ReferenceIntegrity::Incomplete:return "INCOMPLETE";}
    return "UNKNOWN";
}
void ReferenceEligibilityReview::validate(const ExperienceReferenceBundle& bundle) const {
    if(review_id.empty()||bundle_id.empty()||bundle_id!=bundle.bundle_id||reason.empty()||
       policy_id.empty()||policy_version==0)
        throw std::invalid_argument("reference eligibility review identity/reason/policy is incomplete");
    if(learning==AccessEligibility::Eligible)
        throw std::invalid_argument("WP-18B cannot mark an experience learning-eligible without separate authorisation");
    (void)bundle; // Reference integrity and retrieval/learning eligibility are independent WP-18A axes.
}
std::string ReferenceEligibilityReview::canonical_json() const {
    return "{\"review_id\":"+quote(review_id)+",\"bundle_id\":"+quote(bundle_id)+
      ",\"integrity\":"+quote(reference_integrity_name(integrity))+
      ",\"retrieval\":"+quote(access_name(retrieval))+
      ",\"learning\":"+quote(access_name(learning))+
      ",\"reason\":"+quote(reason)+",\"policy_id\":"+quote(policy_id)+
      ",\"policy_version\":"+std::to_string(policy_version)+"}";
}

std::string IntegrationEvent::canonical_json(bool include_digest) const {
    std::ostringstream out;
    out<<"{\"event_id\":"<<quote(event_id)<<",\"event_type\":"<<quote(event_type)
       <<",\"event_sequence\":"<<event_sequence<<",\"bundle_id\":"<<quote(bundle_id)
       <<",\"experience_id\":"<<quote(experience_id)<<",\"stream_id\":"<<quote(stream_id)
       <<",\"encounter_sequence\":"<<encounter_sequence
       <<",\"experience_commit_event_id\":"<<quote(experience_commit_event_id)
       <<",\"experience_commit_digest_sha256\":"<<quote(experience_commit_digest_sha256)
       <<",\"policy_id\":"<<quote(policy_id)<<",\"payload_json\":"<<quote(payload_json)
       <<",\"actor_id\":"<<quote(actor_id)<<",\"previous_event_id\":"<<quote(previous_event_id);
    if(include_digest)out<<",\"digest_sha256\":"<<quote(digest_sha256);
    out<<"}";
    return out.str();
}
void IntegrationEvent::seal() {
    if(event_id.empty()||event_type.empty()||event_sequence==0||bundle_id.empty()||
       experience_id.empty()||stream_id.empty()||encounter_sequence==0||
       experience_commit_event_id.empty()||!digest_shape(experience_commit_digest_sha256)||
       policy_id.empty()||payload_json.empty()||actor_id.empty())
        throw std::invalid_argument("WP-18B integration event identity/payload is incomplete");
    digest_sha256=ana::protocol::sha256_hex(canonical_json(false));
}
void IntegrationEvent::verify() const {
    if(!digest_shape(digest_sha256)||ana::protocol::sha256_hex(canonical_json(false))!=digest_sha256)
        throw std::invalid_argument("WP-18B integration event SHA-256 verification failed");
}

ExperienceIntegrationLedger::ExperienceIntegrationLedger(std::filesystem::path path,
    const ExperienceLedger& experience,const ana::history::HistoryIndex& history_index,
    const std::vector<ana::hlg::ContextRecord>& hlg_contexts,
    const std::vector<ana::hlg::TrajectoryRecord>& hlg_trajectories,JournalOpenMode mode)
    :path_(std::move(path)),experience_(experience),history_index_(history_index),
     hlg_contexts_(hlg_contexts),hlg_trajectories_(hlg_trajectories) {
    if(path_.empty())throw std::invalid_argument("WP-18B journal path is required");
    if(path_.has_parent_path())std::filesystem::create_directories(path_.parent_path());
    writer_lock_path_=path_;writer_lock_path_ += ".writer-lock";
    std::error_code lock_error;
    if(!std::filesystem::create_directory(writer_lock_path_,lock_error))
        throw std::runtime_error("WP-18B journal writer lock is already held or could not be acquired");
    try {
        if(mode==JournalOpenMode::CreateNew) {
            if(std::filesystem::exists(path_)&&std::filesystem::file_size(path_)!=0)
                throw std::invalid_argument("non-empty WP-18B journal requires explicit Resume mode");
            std::ofstream create(path_,std::ios::binary|std::ios::app);
            if(!create)throw std::runtime_error("cannot create WP-18B reference journal");
            create.close();if(!create)throw std::runtime_error("cannot close WP-18B reference journal");
            durable_sync_file(path_);durable_sync_directory(path_);
        } else {
            if(!std::filesystem::exists(path_))
                throw std::invalid_argument("cannot resume a missing WP-18B journal");
            restore_from_events(read_verified_journal(path_));
        }
    } catch(...) {
        std::error_code cleanup_error;std::filesystem::remove_all(writer_lock_path_,cleanup_error);
        throw;
    }
}
ExperienceIntegrationLedger::~ExperienceIntegrationLedger() {
    if(!writer_lock_path_.empty()) {
        std::error_code ignored;std::filesystem::remove_all(writer_lock_path_,ignored);
    }
}
void ExperienceIntegrationLedger::restore_from_events(const std::vector<IntegrationEvent>& recovered) {
    events_.clear();bundles_.clear();reviews_.clear();event_ids_.clear();
    for(const auto& event:recovered) {
        event.verify();
        const auto bundle=event.event_type=="REFERENCE_BUNDLE_COMMITTED"
            ?parse_reference_bundle(event.payload_json):ExperienceReferenceBundle{};
        if(event.event_type=="REFERENCE_BUNDLE_COMMITTED") {
            if(event.bundle_id!=bundle.bundle_id||event.experience_id!=bundle.experience_id||
               event.stream_id!=bundle.stream_id||event.encounter_sequence!=bundle.encounter_sequence||
               event.experience_commit_event_id!=bundle.experience_commit_event_id||
               event.experience_commit_digest_sha256!=bundle.experience_commit_digest_sha256||
               event.policy_id!=bundle.bundle_policy_id)
                throw std::invalid_argument("WP-18B bundle event envelope differs from canonical bundle payload");
            const LifecycleEvent* committed=nullptr;
            for(const auto& base:experience_.events()) {
                if(base.event_id==bundle.experience_commit_event_id) {
                    if(committed)throw std::invalid_argument("duplicate WP-18A commit identity during WP-18B replay");
                    committed=&base;
                }
            }
            if(!committed)throw std::invalid_argument("WP-18B replay cannot resolve exact WP-18A experience commit");
            bundle.validate(*committed);validate_source_references(bundle);
            if(bundles_.count(bundle.bundle_id))
                throw std::invalid_argument("duplicate WP-18B bundle identity during replay");
            for(const auto& existing:bundles_)
                if(existing.second.experience_id==bundle.experience_id)
                    throw std::invalid_argument("multiple WP-18B bundles target one encounter during replay");
            bundles_.emplace(bundle.bundle_id,bundle);
        } else if(event.event_type=="REFERENCE_ELIGIBILITY_REVIEWED") {
            auto review=parse_reference_review(event.payload_json);
            const auto found=bundles_.find(review.bundle_id);
            if(found==bundles_.end()||event.bundle_id!=review.bundle_id||
               event.experience_id!=found->second.experience_id||
               event.stream_id!=found->second.stream_id||
               event.encounter_sequence!=found->second.encounter_sequence||
               event.experience_commit_event_id!=found->second.experience_commit_event_id||
               event.experience_commit_digest_sha256!=found->second.experience_commit_digest_sha256||
               event.policy_id!=review.policy_id||reviews_.count(review.bundle_id))
                throw std::invalid_argument("WP-18B review envelope or ordering is inconsistent during replay");
            found->second.validate([&]() -> const LifecycleEvent& {
                for(const auto& base:experience_.events())
                    if(base.event_id==found->second.experience_commit_event_id)return base;
                throw std::invalid_argument("WP-18B reviewed bundle has no WP-18A commit event");
            }());
            validate_source_references(found->second);review.validate(found->second);
            reviews_.emplace(review.bundle_id,std::move(review));
        } else {
            throw std::invalid_argument("unknown WP-18B event during projection replay");
        }
        if(event_ids_.count(event.event_id))
            throw std::invalid_argument("duplicate WP-18B event ID during projection replay");
        event_ids_.emplace(event.event_id,event.digest_sha256);
        events_.push_back(event);
    }
}
void ExperienceIntegrationLedger::validate_source_references(const ExperienceReferenceBundle& bundle) const {
    for(const auto& reference:bundle.soe_references)
        history_index_.require_available(reference);
    for(const auto& reference:bundle.hlg_contexts) {
        const auto source=std::find_if(hlg_contexts_.begin(),hlg_contexts_.end(),
            [&](const auto& item){return item.id==reference.context_id;});
        if(source==hlg_contexts_.end())
            throw std::invalid_argument("WP-17 context reference does not resolve to the supplied ContextLedger view");
        const auto mapping=std::find_if(bundle.sequence_mappings.begin(),bundle.sequence_mappings.end(),
            [&](const auto& item){return item.mapping_id==reference.sequence_mapping_id;});
        if(mapping==bundle.sequence_mappings.end()||
           make_hlg_context_reference(*source,*mapping).canonical_json()!=reference.canonical_json())
            throw std::invalid_argument("WP-17 context reference differs from its immutable source record");
    }
    for(const auto& reference:bundle.hlg_trajectories) {
        const auto source=std::find_if(hlg_trajectories_.begin(),hlg_trajectories_.end(),
            [&](const auto& item){return item.id==reference.trajectory_id;});
        if(source==hlg_trajectories_.end())
            throw std::invalid_argument("WP-17 trajectory reference does not resolve to the supplied ContextLedger view");
        const auto mapping=std::find_if(bundle.sequence_mappings.begin(),bundle.sequence_mappings.end(),
            [&](const auto& item){return item.mapping_id==reference.sequence_mapping_id;});
        if(mapping==bundle.sequence_mappings.end()||
           make_hlg_trajectory_reference(*source,*mapping).canonical_json()!=reference.canonical_json())
            throw std::invalid_argument("WP-17 trajectory reference differs from its immutable source record");
    }
}
const LifecycleEvent& ExperienceIntegrationLedger::find_experience_commit(
    const ExperienceReferenceBundle& bundle) const {
    experience_.verify_journal();
    const LifecycleEvent* found=nullptr;
    for(const auto& event:experience_.events()) {
        if(event.experience_id==bundle.experience_id&&event.type==EventType::ExperienceCommitted) {
            if(found)throw std::invalid_argument("multiple WP-18A experience commits match one encounter");
            found=&event;
        }
        if(event.experience_id==bundle.experience_id&&event.type==EventType::EligibilityReview)
            throw std::invalid_argument("WP-18B references must be committed and reviewed before WP-18A eligibility");
    }
    if(!found)throw std::invalid_argument("WP-18A EXPERIENCE_COMMITTED event is missing");
    return *found;
}
IntegrationEvent ExperienceIntegrationLedger::append(const std::string& event_id,
    const std::string& type,const ExperienceReferenceBundle& bundle,const std::string& policy,
    const std::string& payload,const std::string& actor) {
    if(event_id.empty()||actor.empty()||policy.empty()||payload.empty())
        throw std::invalid_argument("WP-18B event ID, actor, policy and payload are required");
    if(event_ids_.count(event_id))throw std::invalid_argument("WP-18B event ID is already used");
    IntegrationEvent event;event.event_id=event_id;event.event_type=type;
    event.event_sequence=events_.size()+1;event.bundle_id=bundle.bundle_id;
    event.experience_id=bundle.experience_id;event.stream_id=bundle.stream_id;
    event.encounter_sequence=bundle.encounter_sequence;
    event.experience_commit_event_id=bundle.experience_commit_event_id;
    event.experience_commit_digest_sha256=bundle.experience_commit_digest_sha256;
    event.policy_id=policy;event.payload_json=payload;event.actor_id=actor;
    if(!events_.empty())event.previous_event_id=events_.back().event_id;
    event.seal();
    std::ofstream out(path_,std::ios::binary|std::ios::app);
    if(!out)throw std::runtime_error("cannot open WP-18B journal for append");
    out<<event.canonical_json()<<'\n';out.flush();
    if(!out)throw std::runtime_error("WP-18B append/flush failed");
    out.close();if(!out)throw std::runtime_error("WP-18B close failed");
    durable_sync_file(path_);
    events_.push_back(event);event_ids_.emplace(event_id,event.digest_sha256);
    return event;
}
IntegrationEvent ExperienceIntegrationLedger::commit_references(const ExperienceReferenceBundle& bundle,
    const std::string& event_id,const std::string& actor) {
    const auto& base=find_experience_commit(bundle);
    bundle.validate(base);
    validate_source_references(bundle);
    if(bundles_.count(bundle.bundle_id))throw std::invalid_argument("WP-18B bundle ID is already committed");
    for(const auto& item:bundles_)if(item.second.experience_id==bundle.experience_id)
        throw std::invalid_argument("an experience can have only one immutable WP-18B reference bundle");
    const auto payload=bundle.canonical_json();
    const auto event=append(event_id,"REFERENCE_BUNDLE_COMMITTED",bundle,bundle.bundle_policy_id,payload,actor);
    bundles_.emplace(bundle.bundle_id,bundle);
    return event;
}
IntegrationEvent ExperienceIntegrationLedger::review_references(const ReferenceEligibilityReview& review,
    const std::string& event_id,const std::string& actor) {
    const auto it=bundles_.find(review.bundle_id);
    if(it==bundles_.end())throw std::invalid_argument("reference review has no committed bundle");
    if(reviews_.count(review.bundle_id))throw std::invalid_argument("reference bundle already has an eligibility review");
    const auto& base=find_experience_commit(it->second);
    it->second.validate(base);validate_source_references(it->second);review.validate(it->second);
    const auto payload=review.canonical_json();
    const auto event=append(event_id,"REFERENCE_ELIGIBILITY_REVIEWED",it->second,review.policy_id,payload,actor);
    reviews_.emplace(review.bundle_id,review);
    return event;
}
std::optional<ExperienceReferenceBundle> ExperienceIntegrationLedger::bundle_for_experience(
    const std::string& experience_id) const {
    verify_journal();
    for(const auto& item:bundles_)
        if(item.second.experience_id==experience_id) return item.second;
    return std::nullopt;
}
std::optional<ReferenceEligibilityReview> ExperienceIntegrationLedger::review_for_bundle(
    const std::string& bundle_id) const {
    verify_journal();
    const auto found=reviews_.find(bundle_id);
    if(found==reviews_.end()) return std::nullopt;
    return found->second;
}
void ExperienceIntegrationLedger::verify_journal() const {
    verify_journal_file(path_);
    std::ifstream in(path_,std::ios::binary);
    if(!in)throw std::runtime_error("cannot read WP-18B journal");
    std::string line;std::size_t index=0;
    while(std::getline(in,line)) {
        if(index>=events_.size()||line!=events_[index].canonical_json())
            throw std::invalid_argument("WP-18B journal differs from in-memory sealed events");
        events_[index].verify();++index;
    }
    if(!in.eof()||index!=events_.size())throw std::invalid_argument("WP-18B journal is truncated");
}
namespace {
std::vector<IntegrationEvent> read_verified_integration_journal(
    const std::filesystem::path& path,bool collect_events) {
    std::ifstream lines(path,std::ios::binary);
    if(!lines)throw std::runtime_error("cannot read WP-18B journal file");
    std::string line,previous;
    std::set<std::string> ids,bundles,reviewed;
    std::uint64_t expected=1;
    std::vector<IntegrationEvent> recovered;
    while(std::getline(lines,line)) {
        if(lines.eof())throw std::invalid_argument("WP-18B journal has a truncated final line");
        if(line.empty())throw std::invalid_argument("WP-18B journal contains a blank line");
        IntegrationEvent event;
        event.event_id=json_string_field(line,"event_id");
        event.event_type=json_string_field(line,"event_type");
        event.event_sequence=json_u64_field(line,"event_sequence");
        event.bundle_id=json_string_field(line,"bundle_id");
        event.experience_id=json_string_field(line,"experience_id");
        event.stream_id=json_string_field(line,"stream_id");
        event.encounter_sequence=json_u64_field(line,"encounter_sequence");
        event.experience_commit_event_id=json_string_field(line,"experience_commit_event_id");
        event.experience_commit_digest_sha256=json_string_field(line,"experience_commit_digest_sha256");
        event.policy_id=json_string_field(line,"policy_id");
        event.payload_json=json_string_field(line,"payload_json");
        event.actor_id=json_string_field(line,"actor_id");
        event.previous_event_id=json_string_field(line,"previous_event_id");
        event.digest_sha256=json_string_field(line,"digest_sha256");
        if(event.event_sequence!=expected++||event.previous_event_id!=previous)
            throw std::invalid_argument("WP-18B journal event sequence/chain is broken");
        if(event.event_id.empty()||!ids.insert(event.event_id).second)
            throw std::invalid_argument("WP-18B journal has duplicate/empty event ID");
        if(event.event_type=="REFERENCE_BUNDLE_COMMITTED") {
            if(!bundles.insert(event.bundle_id).second)throw std::invalid_argument("duplicate WP-18B bundle commit");
        } else if(event.event_type=="REFERENCE_ELIGIBILITY_REVIEWED") {
            if(!bundles.count(event.bundle_id)||!reviewed.insert(event.bundle_id).second)
                throw std::invalid_argument("WP-18B review precedes bundle or is duplicated");
        } else throw std::invalid_argument("unknown WP-18B journal event type");
        event.verify();
        if(event.canonical_json()!=line)throw std::invalid_argument("WP-18B journal event is not canonical");
        previous=event.event_id;
        if(collect_events)recovered.push_back(std::move(event));
    }
    if(lines.bad())throw std::runtime_error("I/O error while reading WP-18B journal");
    return recovered;
}
}
std::vector<IntegrationEvent> ExperienceIntegrationLedger::read_verified_journal(const std::filesystem::path& path) {
    return read_verified_integration_journal(path,true);
}
void ExperienceIntegrationLedger::verify_journal_file(const std::filesystem::path& path) {
    (void)read_verified_integration_journal(path,false);
}

} // namespace ana::experience
