#include "ana_learning.hpp"
#include "ana_learning_selection.hpp"

#include "ana_json_internal.hpp"
#include "ana_protocol.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <set>
#include <sstream>
#include <stdexcept>

namespace ana::learning {
namespace {
using ana::detail::JsonValue;
std::string q(const std::string& value) {
    std::ostringstream out; out << '"';
    for (unsigned char c : value) {
        switch(c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if(c<0x20) {
                const char* hex="0123456789abcdef";
                out << "\\u00" << hex[(c>>4)&15] << hex[c&15];
            } else out << static_cast<char>(c);
        }
    }
    out << '"'; return out.str();
}
bool digest_ok(const std::string& value) {
    return value.size()==64 && std::all_of(value.begin(),value.end(),[](unsigned char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');
    });
}
std::string status(const ReadoutLabel& label) { return ana::task::answer_status_name(label.status); }
bool same_label(const ReadoutLabel& a,const ReadoutLabel& b) {
    return a.status==b.status && a.slot==b.slot && a.value==b.value;
}
std::string label_json(const ReadoutLabel& label) {
    label.validate();
    return "{\\"status\\":"+q(status(label))+",\\"slot\\":"+q(label.slot)+",\\"value\\":"+q(label.value)+"}";
}
ReadoutLabel parse_label(const JsonValue& value) {
    if(value.type!=JsonValue::Type::Object||value.object.size()!=3||
       !value.find("status")||!value.find("slot")||!value.find("value"))
        throw std::invalid_argument("WP-19B Validation label schema is invalid");
    ReadoutLabel result;
    const auto s=value.at("status").string();
    bool found=false;
    for(const auto candidate:{ana::task::AnswerStatus::Resolved,ana::task::AnswerStatus::Ambiguous,
        ana::task::AnswerStatus::Conflict,ana::task::AnswerStatus::InsufficientEvidence,ana::task::AnswerStatus::NoMatch})
        if(ana::task::answer_status_name(candidate)==s){result.status=candidate;found=true;}
    if(!found)throw std::invalid_argument("WP-19B Validation label status is unknown");
    result.slot=value.at("slot").string(); result.value=value.at("value").string();
    result.validate(); return result;
}
std::string vector_json(const std::vector<double>& values) {
    std::ostringstream out; out.imbue(std::locale::classic());
    out << '[' << std::setprecision(17);
    for(std::size_t i=0;i<values.size();++i) {
        if(!std::isfinite(values[i])) throw std::invalid_argument("WP-19B Validation representation is non-finite");
        if(i)out << ',';
        out << values[i];
    }
    out << ']'; return out.str();
}
std::string probe_json(const FrozenValidationProbe& p) {
    return "{\\"probe_id\\":"+q(p.probe_id)+",\\"world_id\\":"+q(p.world_id)+
        ",\\"world_fingerprint\\":"+q(p.world_fingerprint)+",\\"task_id\\":"+q(p.task_id)+
        ",\\"task_fingerprint\\":"+q(p.task_fingerprint)+",\\"evidence_fingerprint\\":"+q(p.evidence_fingerprint)+
        ",\\"representation\\":"+vector_json(p.representation)+",\\"evaluator_target\\":"+label_json(p.evaluator_target)+"}";
}
std::vector<double> parse_vector(const JsonValue& v) {
    if(v.type!=JsonValue::Type::Array) throw std::invalid_argument("WP-19B Validation representation is not an array");
    std::vector<double> out;
    for(const auto& x:v.array) {
        if(x.type!=JsonValue::Type::Number) throw std::invalid_argument("WP-19B Validation representation contains non-number");
        std::size_t used=0; const auto n=std::stod(x.scalar,&used);
        if(used!=x.scalar.size()||!std::isfinite(n)) throw std::invalid_argument("WP-19B Validation representation is invalid");
        out.push_back(n);
    }
    return out;
}
std::string result_json(const ReadoutValidationProbeResult& r) {
    return "{\\"probe_id\\":"+q(r.probe_id)+",\\"prediction_id\\":"+q(r.prediction_id)+
        ",\\"evaluator_target\\":"+label_json(r.evaluator_target)+
        ",\\"prediction\\":"+label_json(r.prediction)+
        ",\\"correct\\":"+(r.correct?"true":"false")+"}";
}
}

void FrozenValidationManifest::validate(const ana::task::DatasetManifest& dataset,std::size_t input_dim) const {
    dataset.validate();
    if(manifest_id.empty()||protocol_id!="ANA-07-WP19B-PROTOTYPE-01"||protocol_version!="0.1"||
       dataset_manifest_id!=dataset.id||dataset_manifest_fingerprint!=dataset.fingerprint()||
       probes.empty()||input_dim==0)
        throw std::invalid_argument("WP-19B frozen Validation manifest identity or dataset binding is incomplete");
    std::set<std::string> probe_ids,task_ids;
    for(const auto& p:probes) {
        if(p.probe_id.empty()||p.world_id.empty()||p.world_fingerprint.empty()||p.task_id.empty()||
           p.task_fingerprint.empty()||p.evidence_fingerprint.empty()||
           !probe_ids.insert(p.probe_id).second||!task_ids.insert(p.task_id).second||
           p.representation.size()!=input_dim)
            throw std::invalid_argument("WP-19B Validation probe identity, uniqueness or representation dimension is invalid");
        p.evaluator_target.validate();
        const auto split=dataset.split_for_world(p.world_id);
        if(split!=ana::task::Split::Validation)
            throw std::invalid_argument("WP-19B Validation probe references a non-Validation world");
        const auto found=std::find_if(dataset.validation.begin(),dataset.validation.end(),
            [&](const auto& item){return item.world_id==p.world_id;});
        if(found==dataset.validation.end()||found->world_fingerprint!=p.world_fingerprint)
            throw std::invalid_argument("WP-19B Validation world fingerprint differs from the frozen dataset manifest");
        (void)vector_json(p.representation);
    }
}
std::string FrozenValidationManifest::canonical_json() const {
    if(manifest_id.empty()||protocol_id.empty()||protocol_version.empty()||
       dataset_manifest_id.empty()||!digest_ok(dataset_manifest_fingerprint)||probes.empty())
        throw std::invalid_argument("WP-19B frozen Validation manifest is incomplete");
    std::ostringstream out;
    out << "{\\"schema_version\\":1,\\"manifest_id\\":" << q(manifest_id)
        << ",\\"protocol_id\\":" << q(protocol_id) << ",\\"protocol_version\\":" << q(protocol_version)
        << ",\\"dataset_manifest_id\\":" << q(dataset_manifest_id)
        << ",\\"dataset_manifest_fingerprint\\":" << q(dataset_manifest_fingerprint)
        << ",\\"probes\\":[";
    for(std::size_t i=0;i<probes.size();++i){if(i)out<<',';out<<probe_json(probes[i]);}
    out << "]}"; return out.str();
}
std::string FrozenValidationManifest::digest() const { return ana::protocol::sha256_hex(canonical_json()); }

void ReadoutValidationReceipt::validate() const {
    if(protocol_id!="ANA-07-WP19B-PROTOTYPE-01"||protocol_version!="0.1"||parent_checkpoint_id.empty()||
       !digest_ok(parent_manifest_digest)||candidate_checkpoint_id.empty()||
       !digest_ok(readout_parameter_digest)||!digest_ok(training_batch_digest)||
       dataset_manifest_id.empty()||!digest_ok(dataset_manifest_fingerprint)||
       validation_manifest_id.empty()||!digest_ok(validation_manifest_digest)||
       probe_count==0||results.size()!=probe_count||correct_count>probe_count)
        throw std::invalid_argument("WP-19B Validation receipt identity or counts are invalid");
    std::set<std::string> ids,prediction_ids; std::size_t correct=0;
    for(const auto& r:results) {
        if(r.probe_id.empty()||r.prediction_id.empty()||!ids.insert(r.probe_id).second||
           !prediction_ids.insert(r.prediction_id).second)
            throw std::invalid_argument("WP-19B Validation receipt has duplicate or empty probe identities");
        r.evaluator_target.validate(); r.prediction.validate();
        const bool expected=same_label(r.evaluator_target,r.prediction);
        if(expected!=r.correct) throw std::invalid_argument("WP-19B Validation receipt correctness flag is inconsistent");
        if(r.correct)++correct;
    }
    if(correct!=correct_count) throw std::invalid_argument("WP-19B Validation receipt correct count is inconsistent");
}
std::string ReadoutValidationReceipt::canonical_json() const {
    validate();
    std::ostringstream out;
    out << "{\\"schema_version\\":1,\\"protocol_id\\":" << q(protocol_id)
        << ",\\"protocol_version\\":" << q(protocol_version)
        << ",\\"parent_checkpoint_id\\":" << q(parent_checkpoint_id)
        << ",\\"parent_manifest_digest\\":" << q(parent_manifest_digest)
        << ",\\"candidate_checkpoint_id\\":" << q(candidate_checkpoint_id)
        << ",\\"readout_parameter_digest\\":" << q(readout_parameter_digest)
        << ",\\"training_batch_digest\\":" << q(training_batch_digest)
        << ",\\"dataset_manifest_id\\":" << q(dataset_manifest_id)
        << ",\\"dataset_manifest_fingerprint\\":" << q(dataset_manifest_fingerprint)
        << ",\\"validation_manifest_id\\":" << q(validation_manifest_id)
        << ",\\"validation_manifest_digest\\":" << q(validation_manifest_digest)
        << ",\\"probe_count\\":" << probe_count << ",\\"correct_count\\":" << correct_count
        << ",\\"results\\":[";
    for(std::size_t i=0;i<results.size();++i){if(i)out<<',';out<<result_json(results[i]);}
    out << "]}"; return out.str();
}
std::string ReadoutValidationReceipt::digest() const { return ana::protocol::sha256_hex(canonical_json()); }
ReadoutValidationReceipt ReadoutValidationReceipt::parse(const std::string& json) {
    const auto root=ana::detail::parse_json_value(json);
    if(root.type!=JsonValue::Type::Object||root.object.size()!=15)
        throw std::invalid_argument("WP-19B Validation receipt has unexpected fields");
    ReadoutValidationReceipt r;
    r.protocol_id=root.at("protocol_id").string();r.protocol_version=root.at("protocol_version").string();
    r.parent_checkpoint_id=root.at("parent_checkpoint_id").string();
    r.parent_manifest_digest=root.at("parent_manifest_digest").string();
    r.candidate_checkpoint_id=root.at("candidate_checkpoint_id").string();
    r.readout_parameter_digest=root.at("readout_parameter_digest").string();
    r.training_batch_digest=root.at("training_batch_digest").string();
    r.dataset_manifest_id=root.at("dataset_manifest_id").string();
    r.dataset_manifest_fingerprint=root.at("dataset_manifest_fingerprint").string();
    r.validation_manifest_id=root.at("validation_manifest_id").string();
    r.validation_manifest_digest=root.at("validation_manifest_digest").string();
    r.probe_count=static_cast<std::size_t>(root.at("probe_count").u64());
    r.correct_count=static_cast<std::size_t>(root.at("correct_count").u64());
    if(root.at("schema_version").u64()!=1||root.at("results").type!=JsonValue::Type::Array)
        throw std::invalid_argument("unsupported WP-19B Validation receipt schema");
    for(const auto& item:root.at("results").array) {
        if(item.type!=JsonValue::Type::Object||item.object.size()!=5)
            throw std::invalid_argument("WP-19B Validation result has unexpected fields");
        ReadoutValidationProbeResult result;
        result.probe_id=item.at("probe_id").string();result.prediction_id=item.at("prediction_id").string();
        result.evaluator_target=parse_label(item.at("evaluator_target"));
        result.prediction=parse_label(item.at("prediction"));
        result.correct=item.at("correct").boolean();r.results.push_back(std::move(result));
    }
    r.validate();
    return r;
}

ReadoutValidationReceipt ReadoutValidationEvaluator::evaluate_once(
    const ana::runtime::DevelopmentalCheckpointStore& store,TaskOutputReadout& readout,const ana::task::DatasetManifest& dataset,
    const FrozenValidationManifest& manifest,const std::string& parent_id,
    const std::string& parent_digest,const std::string& candidate_id,
    const DevelopmentLearningBatch& batch,const ReadoutUpdateReceipt& update) {
    update.validate();batch.validate();
    if(parent_id.empty()||candidate_id.empty()||parent_id==candidate_id||!digest_ok(parent_digest)||
       readout.validation_passes_applied_!=0)
        throw std::invalid_argument("WP-19B Validation identity is incomplete or its single pass is already consumed");
    const auto parent=store.load_manifest(parent_id);store.verify(parent);
    const auto parent_payloads=store.restore_payloads(parent);
    if(parent.integrity_sha256!=parent_digest||parent.condition_id!="full_learning_disabled_ana"||
       parent.parameter_version!=readout.parameters().base_parameter_version||
       parent_payloads.at("optimizer_state").availability!=ana::runtime::CheckpointSectionAvailability::NotApplicable||
       parent_payloads.at("optimizer_state").payload.find("NOT_PRESENT_LEARNING_DISABLED")==std::string::npos)
        throw std::invalid_argument("WP-19B Validation parent is not the exact frozen learning-disabled ANA baseline");
    for(const auto& existing_id:store.checkpoint_ids()) {
        if(existing_id==candidate_id)
            throw std::invalid_argument("WP-19B Validation candidate ID already exists");
        if(existing_id!=parent_id) {
            const auto existing=store.load_manifest(existing_id);
            if(existing.parent_checkpoint_id==parent_id&&existing.condition_id=="ana-0.7-wp19b-readout-candidate")
                throw std::invalid_argument("WP-19B frozen parent already has its single authorised candidate child");
        }
    }
    if(update.update_steps!=1||readout.update_steps_applied()!=1||
       update.after_digest!=readout.parameter_digest()||!digest_ok(update.training_batch_digest)||
       update.training_batch_manifest_json.empty()||
       update.training_batch_digest!=batch.batch_digest||
       update.training_batch_manifest_json!=batch.canonical_json()||
       batch.dataset_manifest_id!=dataset.id||
       batch.dataset_manifest_fingerprint!=dataset.fingerprint()||
       batch.base_parameter_version!=readout.parameters().base_parameter_version||
       batch.selected_experience_ids!=update.experience_ids)
        throw std::invalid_argument("WP-19B Validation requires the exact one-step candidate and verified Development batch");
    const auto parent=store.load_manifest(parent_id);store.verify(parent);
    if(parent.integrity_sha256!=parent_digest)
        throw std::invalid_argument("WP-19B Validation parent manifest digest does not match the verified checkpoint");
    for(const auto& existing_id:store.checkpoint_ids()) {
        if(existing_id==candidate_id)
            throw std::invalid_argument("WP-19B candidate already exists; a second Validation pass is forbidden");
        if(existing_id==parent_id)continue;
        const auto existing=store.load_manifest(existing_id);
        if(existing.parent_checkpoint_id==parent_id&&existing.condition_id=="ana-0.7-wp19b-readout-candidate")
            throw std::invalid_argument("WP-19B parent already has its single validated candidate; another Validation pass is forbidden");
    }
    if(batch.examples.size()!=update.experience_ids.size()||
       batch.examples.size()!=update.feedback_event_ids.size()||
       batch.examples.size()!=update.feedback_event_digests_sha256.size())
        throw std::invalid_argument("WP-19B Validation batch and update receipt counts differ");
    for(std::size_t i=0;i<batch.examples.size();++i) {
        if(batch.examples[i].experience_id!=update.experience_ids[i]||
           batch.examples[i].feedback_event_id!=update.feedback_event_ids[i]||
           batch.examples[i].feedback_digest_sha256!=update.feedback_event_digests_sha256[i])
            throw std::invalid_argument("WP-19B Validation batch and update receipt provenance differ");
    }
    manifest.validate(dataset,readout.parameters().input_dim);
    const auto before=readout.parameter_digest();
    const auto before_update_steps=readout.update_steps_applied();
    ReadoutValidationReceipt receipt;
    receipt.protocol_id=manifest.protocol_id;receipt.protocol_version=manifest.protocol_version;
    receipt.parent_checkpoint_id=parent_id;receipt.parent_manifest_digest=parent_digest;
    receipt.candidate_checkpoint_id=candidate_id;receipt.readout_parameter_digest=before;
    receipt.training_batch_digest=update.training_batch_digest;
    receipt.dataset_manifest_id=dataset.id;receipt.dataset_manifest_fingerprint=dataset.fingerprint();
    receipt.validation_manifest_id=manifest.manifest_id;receipt.validation_manifest_digest=manifest.digest();
    for(const auto& probe:manifest.probes) {
        ana::neural::NeuralOutput input{probe.representation,readout.parameters().base_parameter_version};
        const auto prediction=readout.predict(input,"wp19b-validation-"+candidate_id+"-"+probe.probe_id);
        if(!prediction.cited_witness_ids.empty())
            throw std::logic_error("WP-19B readout Validation fabricated witness references");
        ReadoutLabel predicted{prediction.answer_status,"",""};
        if(prediction.answer_status==ana::task::AnswerStatus::Resolved) {
            if(prediction.answers.size()!=1) throw std::runtime_error("WP-19B Validation readout emitted an invalid answer shape");
            predicted.slot=prediction.answers.front().slot;predicted.value=prediction.answers.front().value;
        }
        predicted.validate();
        const bool correct=same_label(predicted,probe.evaluator_target);
        receipt.results.push_back({probe.probe_id,prediction.prediction_id,probe.evaluator_target,predicted,correct});
        if(correct)++receipt.correct_count;
    }
    receipt.probe_count=receipt.results.size();
    if(readout.parameter_digest()!=before||readout.update_steps_applied()!=before_update_steps)
        throw std::logic_error("WP-19B Validation pass mutated candidate parameters or update budget");
    receipt.validate();
    readout.validation_passes_applied_=1;
    return receipt;
}
} // namespace ana::learning
