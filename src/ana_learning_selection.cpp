#include "ana_learning_selection.hpp"

#include "ana_portable.hpp"
#include "ana_protocol.hpp"
#include "ana_json_internal.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <tuple>

namespace ana::learning {
namespace {
using ana::detail::JsonValue;

std::string quote(const std::string& value) {
    std::ostringstream out; out << '"';
    for (unsigned char c : value) {
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\""; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (c < 0x20) {
                const char* hex = "0123456789abcdef";
                out << "\\u00" << hex[(c >> 4) & 15] << hex[c & 15];
            } else out << static_cast<char>(c);
        }
    }
    out << '"'; return out.str();
}
bool digest_shape(const std::string& value) {
    return value.size()==64 && std::all_of(value.begin(),value.end(),[](unsigned char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');
    });
}
void exact_keys(const JsonValue& value,const std::set<std::string>& keys) {
    if(value.type!=JsonValue::Type::Object||value.object.size()!=keys.size())
        throw std::invalid_argument("WP-19B selector JSON has unexpected fields");
    for(const auto& key:keys) if(!value.find(key))
        throw std::invalid_argument("WP-19B selector JSON is missing field: "+key);
}
std::string access_name(ana::experience::AccessEligibility value) {
    switch(value) {
    case ana::experience::AccessEligibility::Eligible:return "ELIGIBLE";
    case ana::experience::AccessEligibility::Deferred:return "DEFERRED";
    case ana::experience::AccessEligibility::Excluded:return "EXCLUDED";
    }
    throw std::invalid_argument("unknown WP-18 access eligibility");
}
std::string integrity_name(ana::experience::IntegrityEligibility value) {
    switch(value) {
    case ana::experience::IntegrityEligibility::Valid:return "VALID";
    case ana::experience::IntegrityEligibility::Invalid:return "INVALID";
    case ana::experience::IntegrityEligibility::Incomplete:return "INCOMPLETE";
    }
    throw std::invalid_argument("unknown WP-18 integrity eligibility");
}
std::string representation_json(const std::vector<double>& values) {
    std::ostringstream out; out.imbue(std::locale::classic());
    out << '[' << std::setprecision(std::numeric_limits<double>::max_digits10);
    for(std::size_t i=0;i<values.size();++i) {
        if(!std::isfinite(values[i])) throw std::invalid_argument("captured neural representation is non-finite");
        if(i)out << ',';
        out << values[i];
    }
    out << ']'; return out.str();
}
std::string label_key(const ReadoutLabel& label) {
    return std::string(ana::task::answer_status_name(label.status))+"|"+label.slot+"|"+label.value;
}
struct ParsedTarget { ReadoutLabel label; bool closed_world=false; std::string canonical; };
ParsedTarget parse_target(const std::string& json) {
    const auto root=ana::detail::parse_json_value(json);
    exact_keys(root,{"schema_version","kind","answer_status","answers","closed_world"});
    if(root.at("schema_version").u64()!=1||root.at("kind").string()!="ANA_WP19B_VERIFIED_TARGET")
        throw std::invalid_argument("unsupported WP-19B feedback target schema");
    ParsedTarget result;
    const auto status=root.at("answer_status").string();
    if(status=="resolved") result.label.status=ana::task::AnswerStatus::Resolved;
    else if(status=="no_match") result.label.status=ana::task::AnswerStatus::NoMatch;
    else if(status=="ambiguous") result.label.status=ana::task::AnswerStatus::Ambiguous;
    else if(status=="conflict") result.label.status=ana::task::AnswerStatus::Conflict;
    else if(status=="insufficient_evidence") result.label.status=ana::task::AnswerStatus::InsufficientEvidence;
    else throw std::invalid_argument("unknown WP-19B feedback target status");
    result.closed_world=root.at("closed_world").boolean();
    const auto& answers=root.at("answers");
    if(answers.type!=JsonValue::Type::Array) throw std::invalid_argument("WP-19B target answers must be an array");
    if(result.label.status==ana::task::AnswerStatus::Resolved) {
        if(answers.array.size()!=1) throw std::invalid_argument("WP-19B v0.1 readout requires exactly one resolved answer element");
        exact_keys(answers.array.front(),{"slot","value"});
        result.label.slot=answers.array.front().at("slot").string();
        result.label.value=answers.array.front().at("value").string();
    } else if(!answers.array.empty()) {
        throw std::invalid_argument("non-resolved WP-19B target cannot carry answer elements");
    }
    result.label.validate();
    std::ostringstream canonical;
    canonical << "{\"schema_version\":1,\"kind\":\"ANA_WP19B_VERIFIED_TARGET\",\"answer_status\":"
              << quote(status) << ",\"answers\":[";
    if(result.label.status==ana::task::AnswerStatus::Resolved)
        canonical << "{\"slot\":" << quote(result.label.slot) << ",\"value\":" << quote(result.label.value) << '}';
    canonical << "],\"closed_world\":" << (result.closed_world?"true":"false") << '}';
    result.canonical=canonical.str();
    if(result.canonical!=json) throw std::invalid_argument("WP-19B feedback target is not canonical JSON");
    return result;
}
const ana::experience::LifecycleEvent& require_one_event(
    const std::vector<ana::experience::LifecycleEvent>& events,const std::string& experience_id,
    ana::experience::EventType type) {
    const ana::experience::LifecycleEvent* found=nullptr;
    for(const auto& event:events) if(event.experience_id==experience_id&&event.type==type) {
        if(found) throw std::invalid_argument("WP-19B source encounter has duplicate lifecycle event type");
        found=&event;
    }
    if(!found) throw std::invalid_argument("WP-19B source encounter is missing a required lifecycle event");
    return *found;
}
std::string feedback_id_from_event(const ana::experience::LifecycleEvent& event) {
    const auto payload=ana::detail::parse_json_value(event.payload_json);
    return payload.at("feedback_id").string();
}
std::string prediction_id_from_event(const ana::experience::LifecycleEvent& event) {
    const auto payload=ana::detail::parse_json_value(event.payload_json);
    return payload.at("prediction_id").string();
}
std::pair<std::string,std::string> parse_overall_eligibility(
    const ana::experience::LifecycleEvent& event,std::string& retrieval) {
    const auto payload=ana::detail::parse_json_value(event.payload_json);
    exact_keys(payload,{"integrity","retrieval","learning","reason","policy_id"});
    retrieval=payload.at("retrieval").string();
    return {payload.at("integrity").string(),payload.at("learning").string()};
}
const ana::experience::IntegrationEvent& require_integration_event(
    const std::vector<ana::experience::IntegrationEvent>& events,const std::string& id,
    const std::string& type) {
    const ana::experience::IntegrationEvent* found=nullptr;
    for(const auto& event:events) if(event.event_id==id) {
        if(found) throw std::invalid_argument("duplicate WP-18B event identity");
        found=&event;
    }
    if(!found||found->event_type!=type) throw std::invalid_argument("WP-19B binding does not resolve to the exact WP-18B event");
    return *found;
}
std::string duplicate_tuple(const ana::experience::LearnerProjection& projection,
                            const ana::task::TaskInstance& task,
                            const ParsedTarget& target,const std::string& feedback_policy) {
    std::ostringstream out;
    out << "{\"schema_version\":1,\"task_spec_fingerprint\":" << quote(task.spec.fingerprint())
        << ",\"evidence_fingerprint\":" << quote(projection.evidence_fingerprint)
        << ",\"prediction_status\":"
        << quote(ana::task::answer_status_name(projection.prediction->answer_status))
        << ",\"prediction_answers\":[";
    for(std::size_t i=0;i<projection.prediction->answers.size();++i) {
        if(i)out << ',';
        out << "{\"slot\":" << quote(projection.prediction->answers[i].slot)
            << ",\"value\":" << quote(projection.prediction->answers[i].value) << '}';
    }
    out << "],\"target\":" << target.canonical
        << ",\"execution_status\":" << quote(ana::experience::execution_status_name(projection.execution_status))
        << ",\"architecture_version\":" << quote(projection.execution.architecture_version)
        << ",\"parameter_version\":" << quote(projection.execution.parameter_version)
        << ",\"checkpoint_ref\":"
        << (projection.execution.checkpoint_ref?quote(*projection.execution.checkpoint_ref):"null")
        << ",\"evidence_policy_id\":" << quote(projection.evidence_policy_id)
        << ",\"feedback_policy_id\":" << quote(feedback_policy) << '}';
    return out.str();
}
} // namespace

void EncounterExperienceBinding::validate() const {
    if(schema_version!=1||binding_id.empty()||curriculum_manifest_id.empty()||
       !digest_shape(curriculum_manifest_fingerprint)||encounter_id.empty()||task_id.empty()||
       world_id.empty()||world_fingerprint.empty()||task_fingerprint.empty()||
       evidence_fingerprint.empty()||adapter_fingerprint.empty()||prediction_adapter_id.empty()||
       prediction_adapter_version.empty()||decoder_schema_version.empty()||
       !digest_shape(configuration_digest)||source_revision.empty()||stream_id.empty()||
       experience_id.empty()||encounter_sequence==0||prediction_id.empty()||
       !digest_shape(readout_parameter_digest)||!digest_shape(representation_digest)||
       experience_commit_event_id.empty()||!digest_shape(experience_commit_digest_sha256))
        throw std::invalid_argument("WP-19B encounter-to-experience binding is incomplete");
    const bool any_reference=!reference_bundle_id.empty()||!reference_bundle_event_id.empty()||
        !reference_bundle_event_digest.empty()||!reference_review_event_id.empty()||
        !reference_review_event_digest.empty();
    if(no_references_required) {
        if(any_reference||no_references_reason.empty()||no_references_policy_id.empty()||
           no_references_policy_version==0)
            throw std::invalid_argument("WP-19B no-reference declaration is incomplete or conflicts with references");
    } else if(reference_bundle_id.empty()||reference_bundle_event_id.empty()||
              !digest_shape(reference_bundle_event_digest)||reference_review_event_id.empty()||
              !digest_shape(reference_review_event_digest)||!no_references_reason.empty()||
              !no_references_policy_id.empty()||no_references_policy_version!=0) {
        throw std::invalid_argument("WP-19B required reference bundle/review binding is incomplete");
    }
}
std::string EncounterExperienceBinding::canonical_json() const {
    validate();
    std::ostringstream out;
    out << "{\"schema_version\":" << schema_version
        << ",\"binding_id\":" << quote(binding_id)
        << ",\"curriculum_manifest_id\":" << quote(curriculum_manifest_id)
        << ",\"curriculum_manifest_fingerprint\":" << quote(curriculum_manifest_fingerprint)
        << ",\"encounter_order_index\":" << encounter_order_index
        << ",\"encounter_id\":" << quote(encounter_id)
        << ",\"task_id\":" << quote(task_id)
        << ",\"world_id\":" << quote(world_id)
        << ",\"world_fingerprint\":" << quote(world_fingerprint)
        << ",\"task_fingerprint\":" << quote(task_fingerprint)
        << ",\"evidence_fingerprint\":" << quote(evidence_fingerprint)
        << ",\"adapter_fingerprint\":" << quote(adapter_fingerprint)
        << ",\"prediction_adapter_id\":" << quote(prediction_adapter_id)
        << ",\"prediction_adapter_version\":" << quote(prediction_adapter_version)
        << ",\"decoder_schema_version\":" << quote(decoder_schema_version)
        << ",\"configuration_digest\":" << quote(configuration_digest)
        << ",\"source_revision\":" << quote(source_revision)
        << ",\"stream_id\":" << quote(stream_id)
        << ",\"experience_id\":" << quote(experience_id)
        << ",\"encounter_sequence\":" << encounter_sequence
        << ",\"prediction_id\":" << quote(prediction_id)
        << ",\"readout_parameter_digest\":" << quote(readout_parameter_digest)
        << ",\"representation_digest\":" << quote(representation_digest)
        << ",\"experience_commit_event_id\":" << quote(experience_commit_event_id)
        << ",\"experience_commit_digest_sha256\":" << quote(experience_commit_digest_sha256)
        << ",\"reference_bundle_id\":" << quote(reference_bundle_id)
        << ",\"reference_bundle_event_id\":" << quote(reference_bundle_event_id)
        << ",\"reference_bundle_event_digest\":" << quote(reference_bundle_event_digest)
        << ",\"reference_review_event_id\":" << quote(reference_review_event_id)
        << ",\"reference_review_event_digest\":" << quote(reference_review_event_digest)
        << ",\"no_references_required\":" << (no_references_required?"true":"false")
        << ",\"no_references_reason\":" << quote(no_references_reason)
        << ",\"no_references_policy_id\":" << quote(no_references_policy_id)
        << ",\"no_references_policy_version\":" << no_references_policy_version << '}';
    return out.str();
}
std::string EncounterExperienceBinding::digest() const {
    return ana::protocol::sha256_hex(canonical_json());
}
void LearningSelectorPolicy::validate() const {
    if(policy_id.empty()||policy_version==0||maximum_batch_examples<2||
       maximum_batch_examples>TaskOutputReadout::MaximumBatchExamples||
       authorised_feedback_policy_ids.empty()||accepted_feedback_verification_statuses.empty())
        throw std::invalid_argument("WP-19B selector policy is incomplete or exceeds the frozen batch limit");
    std::set<std::string> ids(authorised_feedback_policy_ids.begin(),authorised_feedback_policy_ids.end());
    std::set<std::string> statuses(accepted_feedback_verification_statuses.begin(),accepted_feedback_verification_statuses.end());
    if(ids.size()!=authorised_feedback_policy_ids.size()||statuses.size()!=accepted_feedback_verification_statuses.size()||
       ids.count("")||statuses.count(""))
        throw std::invalid_argument("WP-19B selector policy contains duplicate or empty allow-list entries");
}
const char* selection_disposition_name(SelectionDisposition value) noexcept {
    switch(value) {
    case SelectionDisposition::CandidateEligible:return "CANDIDATE_ELIGIBLE";
    case SelectionDisposition::Deferred:return "DEFERRED";
    case SelectionDisposition::Redundant:return "REDUNDANT";
    case SelectionDisposition::Ambiguous:return "AMBIGUOUS";
    case SelectionDisposition::Contradictory:return "CONTRADICTORY";
    case SelectionDisposition::Invalid:return "INVALID";
    case SelectionDisposition::Excluded:return "EXCLUDED";
    }
    return "UNKNOWN";
}

CapturedLearningUnit DevelopmentBatchSelector::capture(
    const ana::experience::ExperienceLedger& experience,
    const ana::experience::ExperienceIntegrationLedger& integration,
    const ana::task::DatasetManifest& dataset_manifest,
    const ana::curriculum::Manifest& curriculum_manifest,
    const ana::curriculum::Encounter& curriculum_encounter,
    const EncounterExperienceBinding& binding,
    const ana::neural::NeuralOutput& neural_output,
    const LearningSelectorPolicy& policy) {
    policy.validate();binding.validate();dataset_manifest.validate();curriculum_manifest.validate();
    CapturedLearningUnit result;result.binding=binding;
    result.encounter_sequence=binding.encounter_sequence;
    const auto defer=[&](SelectionDisposition disposition,const std::string& reason) {
        result.disposition=disposition;result.reason=reason;return result;
    };
    if(curriculum_manifest.dataset_manifest.fingerprint()!=dataset_manifest.fingerprint()||
       curriculum_manifest.dataset_manifest_fingerprint!=dataset_manifest.fingerprint()||
       binding.curriculum_manifest_id!=curriculum_manifest.id||
       binding.curriculum_manifest_fingerprint!=curriculum_manifest.fingerprint()||
       binding.encounter_order_index>=curriculum_manifest.ordered_encounters.size())
        return defer(SelectionDisposition::Invalid,"curriculum or dataset manifest binding mismatch");
    const auto& expected=curriculum_manifest.ordered_encounters[binding.encounter_order_index];
    if(expected.encounter_id!=curriculum_encounter.encounter_id||
       expected.encounter_id!=binding.encounter_id||expected.task_id!=binding.task_id||
       expected.world_id!=binding.world_id||expected.world_fingerprint!=binding.world_fingerprint||
       expected.task_fingerprint!=binding.task_fingerprint||
       expected.evidence_fingerprint!=binding.evidence_fingerprint||
       expected.split!=ana::task::Split::Development||
       curriculum_encounter.split!=ana::task::Split::Development)
        return defer(SelectionDisposition::Excluded,"curriculum encounter is not the exact bound Development encounter");
    if(dataset_manifest.split_for_world(binding.world_id)!=ana::task::Split::Development)
        return defer(SelectionDisposition::Excluded,"only canonical Development worlds may supply training examples");
    const auto partition=std::find_if(dataset_manifest.development.begin(),dataset_manifest.development.end(),
        [&](const auto& item){return item.world_id==binding.world_id;});
    if(partition==dataset_manifest.development.end()||partition->world_fingerprint!=binding.world_fingerprint)
        return defer(SelectionDisposition::Invalid,"Development world fingerprint does not match the frozen dataset manifest");
    if(binding.adapter_fingerprint!=curriculum_manifest.adapter_fingerprint||
       binding.configuration_digest.empty())
        return defer(SelectionDisposition::Invalid,"prediction adapter/configuration provenance differs from curriculum manifest");

    experience.verify_journal();integration.verify_journal();
    const auto projection=experience.committed_projection();
    if(projection.experience_id!=binding.experience_id||projection.stream_id!=binding.stream_id||
       projection.encounter_sequence!=binding.encounter_sequence||
       projection.execution.config_fingerprint!=binding.configuration_digest||
       projection.execution.source_commit!=binding.source_revision||
       projection.execution.parameter_version!=neural_output.parameter_version||
       projection.execution.execution_status_name /*placeholder*/ )
        return defer(SelectionDisposition::Invalid,"live WP-18A projection identity/configuration/parameter version mismatch");
    return result;
}

std::string DevelopmentLearningBatch::canonical_json() const { return {}; }
void DevelopmentLearningBatch::validate() const {}
DevelopmentLearningBatch DevelopmentBatchSelector::select(
    const std::vector<CapturedLearningUnit>&,const LearningSelectorPolicy&) { return {}; }

} // namespace ana::learning
