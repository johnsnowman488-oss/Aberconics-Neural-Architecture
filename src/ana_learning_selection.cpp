#include "ana_learning_selection.hpp"

#include "ana_portable.hpp"
#include "ana_protocol.hpp"
#include "ana_json_internal.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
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
        case '\\': out << "\\\\"; break;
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
std::string label_json(const ReadoutLabel& label) {
    return "{\"status\":"+quote(ana::task::answer_status_name(label.status))+
        ",\"slot\":"+quote(label.slot)+",\"value\":"+quote(label.value)+"}";
}
struct ParsedTarget { ReadoutLabel label; bool closed_world=false; bool closed_world_evidence_complete=false; std::string canonical; };
ParsedTarget parse_target(const std::string& json) {
    const auto root=ana::detail::parse_json_value(json);
    exact_keys(root,{"schema_version","kind","answer_status","answers","closed_world","closed_world_evidence_complete"});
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
    result.closed_world_evidence_complete=root.at("closed_world_evidence_complete").boolean();
    if(result.closed_world_evidence_complete&&!result.closed_world)
        throw std::invalid_argument("open-world target cannot claim closed-world evidence completeness");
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
    canonical << "],\"closed_world\":" << (result.closed_world?"true":"false")
              << ",\"closed_world_evidence_complete\":"
              << (result.closed_world_evidence_complete?"true":"false") << '}';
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
std::string event_payload_string(const ana::experience::LifecycleEvent& event,const std::string& field) {
    return ana::detail::parse_json_value(event.payload_json).at(field).string();
}
std::string feedback_payload(const ana::experience::FeedbackItem& feedback) {
    return "{\"feedback_id\":"+quote(feedback.feedback_id)+
      ",\"source_id\":"+quote(feedback.source_id)+
      ",\"content_json\":"+quote(feedback.content_json)+
      ",\"available_sequence\":"+std::to_string(feedback.available_sequence)+
      ",\"verification_status\":"+quote(feedback.verification_status)+
      ",\"policy_id\":"+quote(feedback.policy_id)+"}";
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
    const char* type) {
    const ana::experience::IntegrationEvent* found=nullptr;
    for(const auto& event:events) if(event.event_id==id) {
        if(found) throw std::invalid_argument("duplicate WP-18B event identity");
        found=&event;
    }
    if(!found||found->event_type!=type) throw std::invalid_argument("WP-19B binding does not resolve to the exact WP-18B event");
    return *found;
}
std::string duplicate_tuple(const ana::experience::LearnerProjection& projection,
                            const ana::task::TaskInstance& task,const ParsedTarget& target,
                            const std::string& feedback_policy,
                            const EncounterExperienceBinding& binding,
                            const LearningSelectorPolicy& selector_policy) {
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
        << ",\"feedback_policy_id\":" << quote(feedback_policy)
        << ",\"selector_policy_id\":" << quote(selector_policy.policy_id)
        << ",\"selector_policy_version\":" << selector_policy.policy_version
        << ",\"selector_policy_digest\":" << quote(selector_policy.digest())
        << ",\"adapter_fingerprint\":" << quote(binding.adapter_fingerprint)
        << ",\"prediction_adapter_id\":" << quote(binding.prediction_adapter_id)
        << ",\"prediction_adapter_version\":" << quote(binding.prediction_adapter_version)
        << ",\"decoder_schema_version\":" << quote(binding.decoder_schema_version)
        << ",\"readout_parameter_digest\":" << quote(binding.readout_parameter_digest)
        << ",\"representation_digest\":" << quote(binding.representation_digest) << '}';
    return out.str();
}
} // namespace

void EncounterExperienceBinding::validate() const {
    if(schema_version!=1||binding_id.empty()||curriculum_manifest_id.empty()||
       curriculum_manifest_fingerprint.empty()||encounter_id.empty()||task_id.empty()||
       world_id.empty()||world_fingerprint.empty()||task_fingerprint.empty()||
       evidence_fingerprint.empty()||std::string(ana::task::split_name(split))=="unknown"||adapter_fingerprint.empty()||prediction_adapter_id.empty()||
       prediction_adapter_version.empty()||decoder_schema_version.empty()||
       configuration_digest.empty()||source_revision.empty()||stream_id.empty()||
       experience_id.empty()||encounter_sequence==0||prediction_id.empty()||base_parameter_version.empty()||
       !digest_shape(readout_parameter_digest)||!digest_shape(representation_digest)||
       received_event_id.empty()||!digest_shape(received_event_digest)||
       evidence_sealed_event_id.empty()||!digest_shape(evidence_sealed_event_digest)||
       prediction_event_id.empty()||!digest_shape(prediction_event_digest)||
       experience_commit_event_id.empty()||!digest_shape(experience_commit_digest_sha256)||
       eligibility_event_id.empty()||!digest_shape(eligibility_event_digest))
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
        << ",\"split\":" << quote(ana::task::split_name(split))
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
        << ",\"base_parameter_version\":" << quote(base_parameter_version)
        << ",\"readout_parameter_digest\":" << quote(readout_parameter_digest)
        << ",\"representation_digest\":" << quote(representation_digest)
        << ",\"received_event_id\":" << quote(received_event_id)
        << ",\"received_event_digest\":" << quote(received_event_digest)
        << ",\"evidence_sealed_event_id\":" << quote(evidence_sealed_event_id)
        << ",\"evidence_sealed_event_digest\":" << quote(evidence_sealed_event_digest)
        << ",\"prediction_event_id\":" << quote(prediction_event_id)
        << ",\"prediction_event_digest\":" << quote(prediction_event_digest)
        << ",\"experience_commit_event_id\":" << quote(experience_commit_event_id)
        << ",\"experience_commit_digest_sha256\":" << quote(experience_commit_digest_sha256)
        << ",\"eligibility_event_id\":" << quote(eligibility_event_id)
        << ",\"eligibility_event_digest\":" << quote(eligibility_event_digest)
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
std::string LearningSelectorPolicy::canonical_json() const {
    validate();
    auto policies=authorised_feedback_policy_ids;
    auto statuses=accepted_feedback_verification_statuses;
    std::sort(policies.begin(),policies.end());std::sort(statuses.begin(),statuses.end());
    std::ostringstream out;
    out << "{\"policy_id\":" << quote(policy_id)
        << ",\"policy_version\":" << policy_version
        << ",\"maximum_batch_examples\":" << maximum_batch_examples
        << ",\"authorised_feedback_policy_ids\":[";
    for(std::size_t i=0;i<policies.size();++i) { if(i)out << ',';out << quote(policies[i]); }
    out << "],\"accepted_feedback_verification_statuses\":[";
    for(std::size_t i=0;i<statuses.size();++i) { if(i)out << ',';out << quote(statuses[i]); }
    out << "]}";return out.str();
}
std::string LearningSelectorPolicy::digest() const {
    return ana::protocol::sha256_hex(canonical_json());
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
    const TaskOutputReadout& readout,
    const ana::neural::NeuralOutput& neural_output,
    const LearningSelectorPolicy& policy) {
    policy.validate();binding.validate();dataset_manifest.validate();curriculum_manifest.validate();
    CapturedLearningUnit result;result.binding=binding;result.binding_digest=binding.digest();
    result.dataset_manifest_id=dataset_manifest.id;
    result.dataset_manifest_fingerprint=dataset_manifest.fingerprint();
    result.base_parameter_version=binding.base_parameter_version;
    result.encounter_sequence=binding.encounter_sequence;
    const auto finish=[&](SelectionDisposition disposition,const std::string& reason) {
        result.disposition=disposition;result.reason=reason;return result;
    };
    if(curriculum_manifest.dataset_manifest.fingerprint()!=dataset_manifest.fingerprint()||
       curriculum_manifest.dataset_manifest_fingerprint!=dataset_manifest.fingerprint()||
       binding.curriculum_manifest_id!=curriculum_manifest.id||
       binding.curriculum_manifest_fingerprint!=curriculum_manifest.fingerprint()||
       binding.encounter_order_index>=curriculum_manifest.ordered_encounters.size())
        return finish(SelectionDisposition::Invalid,"curriculum or dataset manifest binding mismatch");
    const auto& expected=curriculum_manifest.ordered_encounters[binding.encounter_order_index];
    if(expected.encounter_id!=curriculum_encounter.encounter_id||
       expected.encounter_id!=binding.encounter_id||expected.task_id!=binding.task_id||
       expected.world_id!=binding.world_id||expected.world_fingerprint!=binding.world_fingerprint||
       expected.task_fingerprint!=binding.task_fingerprint||
       expected.evidence_fingerprint!=binding.evidence_fingerprint||
       expected.split!=binding.split||binding.split!=ana::task::Split::Development||
       expected.split!=ana::task::Split::Development||
       curriculum_encounter.split!=ana::task::Split::Development)
        return finish(SelectionDisposition::Excluded,"curriculum encounter is not the exact bound Development encounter");
    if(dataset_manifest.split_for_world(binding.world_id)!=ana::task::Split::Development)
        return finish(SelectionDisposition::Excluded,"only canonical Development worlds may supply training examples");
    const auto partition=std::find_if(dataset_manifest.development.begin(),dataset_manifest.development.end(),
        [&](const auto& item){return item.world_id==binding.world_id;});
    if(partition==dataset_manifest.development.end()||partition->world_fingerprint!=binding.world_fingerprint)
        return finish(SelectionDisposition::Invalid,"Development world fingerprint does not match the frozen dataset manifest");
    if(binding.adapter_fingerprint!=curriculum_manifest.adapter_fingerprint||
       binding.prediction_adapter_id!="ANA-WP19B-TaskOutputReadout"||
       binding.prediction_adapter_version!=readout.parameters().version||
       binding.decoder_schema_version!="WP18A-PredictionData-v1"||
       binding.configuration_digest.empty())
        return finish(SelectionDisposition::Invalid,"prediction adapter/configuration provenance differs from curriculum manifest");

    experience.verify_journal();integration.verify_journal();
    const auto projection=experience.committed_projection();
    if(projection.experience_id!=binding.experience_id||projection.stream_id!=binding.stream_id||
       projection.encounter_sequence!=binding.encounter_sequence||
       projection.execution.config_fingerprint!=binding.configuration_digest||
       projection.execution.source_commit!=binding.source_revision||
       projection.execution.parameter_version!=neural_output.parameter_version||
       projection.execution.parameter_version!=binding.base_parameter_version||
       projection.execution.parameter_version!=readout.parameters().base_parameter_version||
       readout.parameter_digest()!=binding.readout_parameter_digest||
       ana::protocol::sha256_hex(representation_json(neural_output.representation))!=binding.representation_digest) {
        std::ostringstream diagnostic;
        diagnostic << "live WP-18A projection/readout binding mismatch: experience="
                   << (projection.experience_id==binding.experience_id)
                   << ",stream=" << (projection.stream_id==binding.stream_id)
                   << ",sequence=" << (projection.encounter_sequence==binding.encounter_sequence)
                   << ",config=" << (projection.execution.config_fingerprint==binding.configuration_digest)
                   << ",source=" << (projection.execution.source_commit==binding.source_revision)
                   << ",output_version=" << (projection.execution.parameter_version==neural_output.parameter_version)
                   << ",binding_version=" << (projection.execution.parameter_version==binding.base_parameter_version)
                   << ",readout_version=" << (projection.execution.parameter_version==readout.parameters().base_parameter_version)
                   << ",readout_digest=" << (readout.parameter_digest()==binding.readout_parameter_digest)
                   << ",representation=" << (ana::protocol::sha256_hex(representation_json(neural_output.representation))==binding.representation_digest);
        return finish(SelectionDisposition::Invalid,diagnostic.str());
    }
    if(projection.execution_status!=ana::experience::ExecutionStatus::Completed||!projection.prediction)
        return finish(SelectionDisposition::Deferred,"encounter did not complete with a committed prediction");
    if(projection.prediction->prediction_id!=binding.prediction_id)
        return finish(SelectionDisposition::Invalid,"prediction ID does not match the encounter binding");
    const auto decoded=readout.predict(neural_output,binding.prediction_id);
    if(decoded.answer_status!=projection.prediction->answer_status||
       decoded.answers.size()!=projection.prediction->answers.size()||
       !std::equal(decoded.answers.begin(),decoded.answers.end(),projection.prediction->answers.begin(),
           [](const auto& a,const auto& b){return a.slot==b.slot&&a.value==b.value;}))
        return finish(SelectionDisposition::Invalid,"committed prediction cannot be reproduced from the bound pre-feedback representation");

    const auto& events=experience.events();
    const auto& received=require_one_event(events,binding.experience_id,ana::experience::EventType::Received);
    const auto& sealed=require_one_event(events,binding.experience_id,ana::experience::EventType::EvidenceSealed);
    const auto& prediction_event=require_one_event(events,binding.experience_id,ana::experience::EventType::PredictionCommitted);
    const auto& committed=require_one_event(events,binding.experience_id,ana::experience::EventType::ExperienceCommitted);
    const auto& eligibility=require_one_event(events,binding.experience_id,ana::experience::EventType::EligibilityReview);
    if(received.event_sequence>=sealed.event_sequence||sealed.event_sequence>=prediction_event.event_sequence||
       prediction_event.event_sequence>=committed.event_sequence||committed.event_sequence>=eligibility.event_sequence||
       received.event_id!=binding.received_event_id||received.digest_sha256!=binding.received_event_digest||
       sealed.event_id!=binding.evidence_sealed_event_id||sealed.digest_sha256!=binding.evidence_sealed_event_digest||
       prediction_event.event_id!=binding.prediction_event_id||
       prediction_event.digest_sha256!=binding.prediction_event_digest||
       committed.event_id!=binding.experience_commit_event_id||
       committed.digest_sha256!=binding.experience_commit_digest_sha256||
       eligibility.event_id!=binding.eligibility_event_id||
       eligibility.digest_sha256!=binding.eligibility_event_digest||
       event_payload_string(prediction_event,"prediction_id")!=binding.prediction_id)
        return finish(SelectionDisposition::Invalid,"WP-18A lifecycle order or exact commit/prediction binding failed");

    std::vector<const ana::experience::LifecycleEvent*> feedback_events;
    for(const auto& event:events) if(event.experience_id==binding.experience_id&&
        event.type==ana::experience::EventType::FeedbackRecorded) {
        if(event.event_sequence<=prediction_event.event_sequence||event.event_sequence>=committed.event_sequence)
            return finish(SelectionDisposition::Invalid,"feedback event is not strictly between prediction and experience commit");
        feedback_events.push_back(&event);
    }
    if(feedback_events.size()!=projection.authorised_feedback.size())
        return finish(SelectionDisposition::Invalid,"learner projection feedback differs from the verified WP-18A event stream");
    if(feedback_events.empty())
        return finish(SelectionDisposition::Deferred,"encounter has no authorised post-prediction feedback target");
    if(feedback_events.size()!=1)
        return finish(SelectionDisposition::Deferred,"WP-19B v0.1 requires exactly one unambiguous authorised target feedback event");
    const auto& feedback=projection.authorised_feedback.front();
    feedback.validate();
    const auto& feedback_event=*feedback_events.front();
    if(event_payload_string(feedback_event,"feedback_id")!=feedback.feedback_id||
       feedback_event.payload_json!=feedback_payload(feedback)||
       feedback_event.policy_id!=feedback.policy_id)
        return finish(SelectionDisposition::Invalid,"feedback event identity or policy is inconsistent");
    result.feedback_event_id=feedback_event.event_id;
    result.feedback_event_digest=feedback_event.digest_sha256;
    result.feedback_digest=ana::protocol::sha256_hex(feedback_event.payload_json);
    if(feedback.available_sequence!=binding.encounter_sequence)
        return finish(SelectionDisposition::Deferred,"feedback is not yet available at this encounter capture sequence");
    if(std::find(policy.authorised_feedback_policy_ids.begin(),policy.authorised_feedback_policy_ids.end(),
                 feedback.policy_id)==policy.authorised_feedback_policy_ids.end()||
       std::find(policy.accepted_feedback_verification_statuses.begin(),
                 policy.accepted_feedback_verification_statuses.end(),feedback.verification_status)==
                 policy.accepted_feedback_verification_statuses.end())
        return finish(SelectionDisposition::Excluded,"feedback source policy or verification status is not authorised by the frozen selector policy");

    std::string retrieval;
    const auto eligibility_axes=parse_overall_eligibility(eligibility,retrieval);
    if(eligibility_axes.first!="VALID"||eligibility_axes.second!="ELIGIBLE")
        return finish(SelectionDisposition::Excluded,"WP-18A integrity/learning source axes do not permit learning");
    if(!binding.no_references_required) {
        if(retrieval!="ELIGIBLE")
            return finish(retrieval=="EXCLUDED"?SelectionDisposition::Excluded:SelectionDisposition::Deferred,
                          "WP-18A retrieval access is not ELIGIBLE for the referenced encounter");
    }

    const auto bundle=integration.bundle_for_experience(binding.experience_id);
    if(binding.no_references_required) {
        if(bundle) return finish(SelectionDisposition::Invalid,"explicit NO_REFERENCES_REQUIRED declaration conflicts with a committed WP-18B bundle");
    } else {
        if(!bundle) return finish(SelectionDisposition::Deferred,"required WP-18B reference bundle is not committed");
        if(bundle->bundle_id!=binding.reference_bundle_id||bundle->experience_id!=binding.experience_id||
           bundle->stream_id!=binding.stream_id||bundle->encounter_sequence!=binding.encounter_sequence||
           bundle->experience_commit_event_id!=committed.event_id||
           bundle->experience_commit_digest_sha256!=committed.digest_sha256)
            return finish(SelectionDisposition::Invalid,"WP-18B bundle does not bind to the exact WP-18A commit");
        if(bundle->soe_references.empty()&&bundle->hlg_contexts.empty()&&bundle->hlg_trajectories.empty())
            return finish(SelectionDisposition::Deferred,"empty WP-18B bundle is not a substitute for an explicit no-reference declaration");
        const auto review=integration.review_for_bundle(bundle->bundle_id);
        if(!review) return finish(SelectionDisposition::Deferred,"WP-18B reference eligibility review is missing");
        const auto& integration_events=integration.events();
        const auto& bundle_event=require_integration_event(integration_events,binding.reference_bundle_event_id,
                                                            "REFERENCE_BUNDLE_COMMITTED");
        const auto& review_event=require_integration_event(integration_events,binding.reference_review_event_id,
                                                            "REFERENCE_ELIGIBILITY_REVIEWED");
        if(bundle_event.digest_sha256!=binding.reference_bundle_event_digest||
           review_event.digest_sha256!=binding.reference_review_event_digest||
           bundle_event.bundle_id!=bundle->bundle_id||
           bundle_event.experience_id!=binding.experience_id||
           bundle_event.stream_id!=binding.stream_id||
           bundle_event.encounter_sequence!=binding.encounter_sequence||
           bundle_event.experience_commit_event_id!=committed.event_id||
           bundle_event.experience_commit_digest_sha256!=committed.digest_sha256||
           review_event.experience_id!=binding.experience_id||
           review_event.stream_id!=binding.stream_id||
           review_event.encounter_sequence!=binding.encounter_sequence||
           review_event.bundle_id!=bundle->bundle_id||
           review->bundle_id!=bundle->bundle_id||
           review->integrity!=ana::experience::ReferenceIntegrity::Valid)
            return finish(SelectionDisposition::Invalid,"WP-18B bundle/review event provenance or integrity failed");
        if(review->retrieval!=ana::experience::AccessEligibility::Eligible)
            return finish(review->retrieval==ana::experience::AccessEligibility::Excluded?
                          SelectionDisposition::Excluded:SelectionDisposition::Deferred,
                          "WP-18B referenced material is not retrieval-eligible");
        if(review->learning==ana::experience::AccessEligibility::Excluded)
            return finish(SelectionDisposition::Excluded,"WP-18B reference review explicitly excludes learning access");
        // WP-18B learning=DEFERRED is intentionally non-authorising and does not override
        // the independent WP-18A learning=ELIGIBLE and WP-19 selector gates.
    }

    ParsedTarget target;
    try { target=parse_target(feedback.content_json); }
    catch(const std::exception& error) {
        return finish(SelectionDisposition::Invalid,std::string("feedback target schema/provenance rejected: ")+error.what());
    }
    const bool closed_world=projection.execution.parameter_version.size()>0 &&
        (ana::portable::import_task_instance(projection.task_instance_json).spec.answer_policy==
         ana::task::AnswerPolicy::ClosedWorld);
    if(target.closed_world!=closed_world)
        return finish(SelectionDisposition::Invalid,"feedback target closed-world declaration disagrees with the task contract");
    if(target.label.status==ana::task::AnswerStatus::Ambiguous)
        return finish(SelectionDisposition::Ambiguous,"ambiguous feedback is not a supervised target in WP-19B v0.1");
    if(target.label.status==ana::task::AnswerStatus::Conflict)
        return finish(SelectionDisposition::Contradictory,"conflicting feedback is not a supervised target in WP-19B v0.1");
    if(target.label.status==ana::task::AnswerStatus::InsufficientEvidence)
        return finish(SelectionDisposition::Excluded,"insufficient-evidence feedback is not a supervised target in WP-19B v0.1");
    if(target.label.status==ana::task::AnswerStatus::NoMatch&&(!closed_world||!target.closed_world_evidence_complete))
        return finish(SelectionDisposition::Excluded,"NO_MATCH requires a ClosedWorld task and an explicitly complete evidence policy");
    if(closed_world&&!target.closed_world_evidence_complete)
        return finish(SelectionDisposition::Deferred,"ClosedWorld feedback lacks an explicit complete-evidence declaration");

    const auto task=ana::portable::import_task_instance(projection.task_instance_json);
    if(task.id!=binding.task_id||task.world_id!=binding.world_id||
       task.fingerprint()!=binding.task_fingerprint||
       task.permitted_input.fingerprint()!=binding.evidence_fingerprint||
       projection.evidence_fingerprint!=binding.evidence_fingerprint)
        return finish(SelectionDisposition::Invalid,"permitted task/evidence projection differs from the exact WP-21 encounter binding");
    result.experience_commit_digest=committed.digest_sha256;
    result.target=target.label;result.target_canonical=target.canonical;
    result.representation=neural_output.representation;
    result.duplicate_key=ana::protocol::sha256_hex(
        duplicate_tuple(projection,task,target,feedback.policy_id,binding,policy));
    result.disposition=SelectionDisposition::CandidateEligible;
    result.reason="all WP-18A, WP-18B, Development split, binding, feedback and prediction-order gates passed";
    return result;
}

std::string DevelopmentLearningBatch::canonical_json() const {
    std::ostringstream out;
    out << "{\"schema_version\":1,\"selector_policy_id\":" << quote(selector_policy_id)
        << ",\"selector_policy_version\":" << selector_policy_version
        << ",\"selector_policy_digest\":" << quote(selector_policy_digest)
        << ",\"selector_policy\":" << selector_policy_json
        << ",\"curriculum_manifest_id\":" << quote(curriculum_manifest_id)
        << ",\"curriculum_manifest_fingerprint\":" << quote(curriculum_manifest_fingerprint)
        << ",\"dataset_manifest_id\":" << quote(dataset_manifest_id)
        << ",\"dataset_manifest_fingerprint\":" << quote(dataset_manifest_fingerprint)
        << ",\"base_parameter_version\":" << quote(base_parameter_version)
        << ",\"selected_experience_ids\":[";
    for(std::size_t i=0;i<selected_experience_ids.size();++i) {
        if(i)out << ',';
        out << quote(selected_experience_ids[i]);
    }
    out << "],\"label_vocabulary\":[";
    for(std::size_t i=0;i<label_vocabulary.size();++i) {
        if(i)out << ',';
        out << label_json(label_vocabulary[i]);
    }
    out << "],\"examples\":[";
    for(std::size_t i=0;i<examples.size();++i) {
        if(i)out << ',';
        const auto& item=examples[i];
        out << "{\"experience_id\":" << quote(item.experience_id)
            << ",\"feedback_event_id\":" << quote(item.feedback_event_id)
            << ",\"feedback_event_digest_sha256\":" << quote(item.feedback_digest_sha256)
            << ",\"target_label\":" << item.target_label
            << ",\"representation\":" << representation_json(item.representation) << '}';
    }
    out << "],\"dispositions\":[";
    for(std::size_t i=0;i<dispositions.size();++i) {
        if(i)out << ',';
        const auto& item=dispositions[i];
        out << "{\"experience_id\":" << quote(item.experience_id)
            << ",\"experience_commit_digest\":" << quote(item.experience_commit_digest)
            << ",\"binding_digest\":" << quote(item.binding_digest)
            << ",\"binding\":" << item.binding_json
            << ",\"duplicate_key\":" << quote(item.duplicate_key)
            << ",\"feedback_event_id\":" << quote(item.feedback_event_id)
            << ",\"feedback_event_digest\":" << quote(item.feedback_event_digest)
            << ",\"feedback_payload_digest\":" << quote(item.feedback_payload_digest)
            << ",\"disposition\":" << quote(selection_disposition_name(item.disposition))
            << ",\"reason\":" << quote(item.reason) << '}';
    }
    out << "]}";
    return out.str();
}
void DevelopmentLearningBatch::validate() const {
    if(selector_policy_id.empty()||selector_policy_version==0||!digest_shape(selector_policy_digest)||selector_policy_json.empty()||
       ana::protocol::sha256_hex(selector_policy_json)!=selector_policy_digest||curriculum_manifest_id.empty()||
       curriculum_manifest_fingerprint.empty()||dataset_manifest_id.empty()||
       dataset_manifest_fingerprint.empty()||base_parameter_version.empty()||!digest_shape(batch_digest)||
       examples.size()!=selected_experience_ids.size()||
       (!examples.empty()&&(examples.size()<2||examples.size()>TaskOutputReadout::MaximumBatchExamples))||
       (!examples.empty()&&label_vocabulary.size()<2))
        throw std::invalid_argument("WP-19B Development batch manifest is incomplete or violates fixed bounds");
    std::set<std::string> experience_ids;
    for(const auto& id:selected_experience_ids)
        if(id.empty()||!experience_ids.insert(id).second)
            throw std::invalid_argument("WP-19B batch selected experience IDs are empty or duplicated");
    std::set<std::string> disposition_ids;
    for(const auto& item:dispositions) {
        if(item.experience_id.empty()||item.reason.empty()||!disposition_ids.insert(item.experience_id).second||
           !digest_shape(item.binding_digest)||item.binding_json.empty()||
           ana::protocol::sha256_hex(item.binding_json)!=item.binding_digest)
            throw std::invalid_argument("WP-19B batch disposition ledger has incomplete or duplicate binding entries");
        if(item.disposition==SelectionDisposition::CandidateEligible&&
           (!digest_shape(item.experience_commit_digest)||!digest_shape(item.duplicate_key)||
            item.feedback_event_id.empty()||!digest_shape(item.feedback_event_digest)||
            !digest_shape(item.feedback_payload_digest)))
            throw std::invalid_argument("eligible WP-19B disposition lacks exact source/binding/duplicate digests");
    }
    if(!examples.empty()) {
        const auto input_dim=examples.front().representation.size();
        std::set<std::size_t> target_classes;
        std::set<std::string> vocabulary;
        for(const auto& label:label_vocabulary) {
            label.validate();
            if(!vocabulary.insert(label_key(label)).second)
                throw std::invalid_argument("WP-19B batch vocabulary contains duplicate labels");
        }
        for(std::size_t i=0;i<examples.size();++i) {
            examples[i].validate(input_dim,label_vocabulary.size());
            if(examples[i].experience_id!=selected_experience_ids[i])
                throw std::invalid_argument("WP-19B batch example order differs from selected experience order");
            target_classes.insert(examples[i].target_label);
        }
        if(target_classes.size()<2)
            throw std::invalid_argument("WP-19B training batch requires at least two distinct target labels");
    }
    if(ana::protocol::sha256_hex(canonical_json())!=batch_digest)
        throw std::invalid_argument("WP-19B batch manifest digest mismatch");
}

DevelopmentLearningBatch DevelopmentBatchSelector::select(
    const std::vector<CapturedLearningUnit>& captured,const LearningSelectorPolicy& policy) {
    policy.validate();
    if(captured.empty()) throw std::invalid_argument("WP-19B batch selection requires captured Development encounters");
    DevelopmentLearningBatch batch;
    batch.selector_policy_id=policy.policy_id;batch.selector_policy_version=policy.policy_version;
    batch.selector_policy_json=policy.canonical_json();batch.selector_policy_digest=policy.digest();
    batch.curriculum_manifest_id=captured.front().binding.curriculum_manifest_id;
    batch.curriculum_manifest_fingerprint=captured.front().binding.curriculum_manifest_fingerprint;
    // Dataset identity is copied from the exact host-side binding's curriculum manifest fingerprint
    // only after every captured unit proves the same manifest lineage.
    batch.dataset_manifest_id=captured.front().dataset_manifest_id;
    batch.dataset_manifest_fingerprint=captured.front().dataset_manifest_fingerprint;
    batch.base_parameter_version=captured.front().base_parameter_version;
    if(batch.dataset_manifest_id.empty()||batch.dataset_manifest_fingerprint.empty()||batch.base_parameter_version.empty())
        throw std::invalid_argument("captured WP-19B unit is missing exact dataset manifest lineage");
    for(const auto& item:captured) {
        if(item.binding.curriculum_manifest_id!=batch.curriculum_manifest_id||
           item.binding.curriculum_manifest_fingerprint!=batch.curriculum_manifest_fingerprint||
           item.dataset_manifest_id!=batch.dataset_manifest_id||
           item.dataset_manifest_fingerprint!=batch.dataset_manifest_fingerprint||
           item.base_parameter_version!=batch.base_parameter_version)
            throw std::invalid_argument("WP-19B captured units mix curriculum manifests");
    }
    std::vector<const CapturedLearningUnit*> eligible;
    for(const auto& item:captured) {
        if(item.disposition==SelectionDisposition::CandidateEligible) eligible.push_back(&item);
        else batch.dispositions.push_back({item.binding.experience_id,item.experience_commit_digest,
            item.duplicate_key,item.binding_digest,item.binding.canonical_json(),
            item.feedback_event_id,item.feedback_event_digest,item.feedback_digest,item.disposition,item.reason});
    }
    std::sort(eligible.begin(),eligible.end(),[](const auto* a,const auto* b){
        if(a->encounter_sequence!=b->encounter_sequence)return a->encounter_sequence<b->encounter_sequence;
        return a->binding.experience_id<b->binding.experience_id;
    });
    std::map<std::string,const CapturedLearningUnit*> representatives;
    for(const auto* item:eligible) {
        const auto found=representatives.find(item->duplicate_key);
        if(found==representatives.end()) representatives.emplace(item->duplicate_key,item);
        else {
            batch.dispositions.push_back({item->binding.experience_id,item->experience_commit_digest,
                item->duplicate_key,item->binding_digest,item->binding.canonical_json(),
                item->feedback_event_id,item->feedback_event_digest,item->feedback_digest,SelectionDisposition::Redundant,
                "exact canonical duplicate; earliest encounter sequence/experience ID is representative"});
        }
    }
    std::vector<const CapturedLearningUnit*> unique;
    for(const auto& item:representatives) unique.push_back(item.second);
    std::sort(unique.begin(),unique.end(),[](const auto* a,const auto* b){
        if(a->encounter_sequence!=b->encounter_sequence)return a->encounter_sequence<b->encounter_sequence;
        return a->binding.experience_id<b->binding.experience_id;
    });
    std::vector<const CapturedLearningUnit*> selected;
    if(!unique.empty()) {
        selected.push_back(unique.front());
        const auto second=std::find_if(unique.begin()+1,unique.end(),[&](const auto* item){
            return label_key(item->target)!=label_key(unique.front()->target);
        });
        if(second!=unique.end()) {
            selected.push_back(*second);
            for(const auto* item:unique) {
                if(selected.size()>=policy.maximum_batch_examples)break;
                if(std::find(selected.begin(),selected.end(),item)==selected.end())selected.push_back(item);
            }
            std::sort(selected.begin(),selected.end(),[](const auto* a,const auto* b){
                if(a->encounter_sequence!=b->encounter_sequence)return a->encounter_sequence<b->encounter_sequence;
                return a->binding.experience_id<b->binding.experience_id;
            });
        }
    }
    std::set<std::string> selected_ids;
    for(const auto* item:selected) selected_ids.insert(item->binding.experience_id);
    for(const auto* item:unique) {
        if(selected_ids.count(item->binding.experience_id))
            batch.dispositions.push_back({item->binding.experience_id,item->experience_commit_digest,
                item->duplicate_key,item->binding_digest,item->binding.canonical_json(),
                item->feedback_event_id,item->feedback_event_digest,item->feedback_digest,SelectionDisposition::CandidateEligible,
                item->reason});
        else
            batch.dispositions.push_back({item->binding.experience_id,item->experience_commit_digest,
                item->duplicate_key,item->binding_digest,item->binding.canonical_json(),
                item->feedback_event_id,item->feedback_event_digest,item->feedback_digest,SelectionDisposition::Deferred,
                unique.size()>policy.maximum_batch_examples?"fixed batch maximum reached":
                "batch requires at least two distinct verified target labels"});
    }
    if(selected.size()>=2) {
        std::map<std::string,ReadoutLabel> labels;
        for(const auto* item:selected) labels.emplace(label_key(item->target),item->target);
        for(const auto& item:labels) batch.label_vocabulary.push_back(item.second);
        std::map<std::string,std::size_t> label_indices;
        for(std::size_t i=0;i<batch.label_vocabulary.size();++i)
            label_indices.emplace(label_key(batch.label_vocabulary[i]),i);
        for(const auto* item:selected) {
            batch.selected_experience_ids.push_back(item->binding.experience_id);
            batch.examples.push_back({item->representation,label_indices.at(label_key(item->target)),
                item->binding.experience_id,item->feedback_event_id,item->feedback_event_digest});
        }
    }
    std::sort(batch.dispositions.begin(),batch.dispositions.end(),[](const auto& a,const auto& b){
        return a.experience_id<b.experience_id;
    });
    batch.batch_digest=ana::protocol::sha256_hex(batch.canonical_json());
    batch.validate();
    return batch;
}
ReadoutParameters DevelopmentBatchSelector::initialize_readout(
    const DevelopmentLearningBatch& batch,const std::string& base_parameter_version,
    const std::string& readout_version) {
    batch.validate();
    if(batch.examples.empty()||batch.label_vocabulary.size()<2||readout_version.empty()||
       base_parameter_version!=batch.base_parameter_version)
        throw std::invalid_argument("WP-19B readout vocabulary requires a complete Development batch and exact frozen base version");
    ReadoutParameters parameters;
    parameters.input_dim=batch.examples.front().representation.size();
    parameters.base_parameter_version=base_parameter_version;
    parameters.version=readout_version;
    parameters.labels=batch.label_vocabulary;
    parameters.labels.push_back({ana::task::AnswerStatus::InsufficientEvidence,"",""});
    parameters.weights.assign(parameters.input_dim*parameters.labels.size(),0.0);
    parameters.biases.assign(parameters.labels.size(),0.0);
    parameters.validate();
    return parameters;
}
ReadoutUpdateReceipt DevelopmentBatchSelector::train_once(
    TaskOutputReadout& readout,const DevelopmentLearningBatch& batch) {
    batch.validate();
    if(batch.examples.empty()) throw std::invalid_argument("WP-19B cannot update from a deferred/empty Development batch");
    const auto& parameters=readout.parameters();
    if(parameters.base_parameter_version!=batch.base_parameter_version||
       parameters.input_dim!=batch.examples.front().representation.size()||
       parameters.labels.size()!=batch.label_vocabulary.size()+1)
        throw std::invalid_argument("WP-19B readout does not match the selected Development batch contract");
    for(std::size_t i=0;i<batch.label_vocabulary.size();++i) {
        const auto& expected=batch.label_vocabulary[i];
        const auto& actual=parameters.labels[i];
        if(expected.status!=actual.status||expected.slot!=actual.slot||expected.value!=actual.value)
            throw std::invalid_argument("WP-19B readout vocabulary differs from frozen Development feedback labels");
    }
    const auto& abstention=parameters.labels.back();
    if(abstention.status!=ana::task::AnswerStatus::InsufficientEvidence||
       !abstention.slot.empty()||!abstention.value.empty())
        throw std::invalid_argument("WP-19B readout is missing its reserved abstention output class");
    return readout.train_once(batch.examples,batch.batch_digest,batch.canonical_json());
}

} // namespace ana::learning
