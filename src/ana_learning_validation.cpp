#include "ana_learning.hpp"

#include "ana_json_internal.hpp"
#include "ana_protocol.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <stdexcept>

namespace ana::learning {
namespace {

using ana::detail::JsonValue;

std::string quote(const std::string& value) {
    std::ostringstream out;
    out << '"';
    for(unsigned char c:value) {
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
                static const char* hex="0123456789abcdef";
                out << "\\u00" << hex[(c>>4)&0xf] << hex[c&0xf];
            } else out << static_cast<char>(c);
        }
    }
    out << '"';
    return out.str();
}

void exact_keys(const JsonValue& value,const std::set<std::string>& keys) {
    if(value.type!=JsonValue::Type::Object||value.object.size()!=keys.size())
        throw std::invalid_argument("WP-19B Validation JSON object has unexpected fields");
    for(const auto& key:keys) if(!value.find(key))
        throw std::invalid_argument("WP-19B Validation JSON is missing field: "+key);
}

std::size_t as_size(const JsonValue& value) {
    const auto n=value.u64();
    if(n>static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
        throw std::invalid_argument("WP-19B Validation JSON dimension overflow");
    return static_cast<std::size_t>(n);
}

double as_double(const JsonValue& value) {
    if(value.type!=JsonValue::Type::Number)
        throw std::invalid_argument("WP-19B Validation JSON expected a number");
    std::size_t used=0;
    const double result=std::stod(value.scalar,&used);
    if(used!=value.scalar.size()||!std::isfinite(result))
        throw std::invalid_argument("WP-19B Validation JSON number is invalid");
    return result;
}

bool digest_shape(const std::string& value) {
    return value.size()==64&&std::all_of(value.begin(),value.end(),[](unsigned char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');
    });
}

std::string status_name(ana::task::AnswerStatus status) {
    return ana::task::answer_status_name(status);
}

ana::task::AnswerStatus parse_status(const std::string& value) {
    for(const auto status:{ana::task::AnswerStatus::Resolved,ana::task::AnswerStatus::Ambiguous,
                           ana::task::AnswerStatus::Conflict,ana::task::AnswerStatus::InsufficientEvidence,
                           ana::task::AnswerStatus::NoMatch})
        if(status_name(status)==value)return status;
    throw std::invalid_argument("WP-19B Validation receipt contains an unknown answer status");
}

std::string label_json(const ReadoutLabel& label) {
    label.validate();
    return "{\"status\":"+quote(status_name(label.status))+
           ",\"slot\":"+quote(label.slot)+",\"value\":"+quote(label.value)+"}";
}

ReadoutLabel parse_label(const JsonValue& value) {
    exact_keys(value,{"status","slot","value"});
    ReadoutLabel result;
    result.status=parse_status(value.at("status").string());
    result.slot=value.at("slot").string();
    result.value=value.at("value").string();
    result.validate();
    return result;
}

bool same_label(const ReadoutLabel& a,const ReadoutLabel& b) {
    return a.status==b.status&&a.slot==b.slot&&a.value==b.value;
}

std::string double_array_json(const std::vector<double>& values) {
    std::ostringstream out;
    out << '[' << std::setprecision(std::numeric_limits<double>::max_digits10);
    for(std::size_t i=0;i<values.size();++i) {
        if(i)out << ',';
        if(!std::isfinite(values[i]))throw std::invalid_argument("WP-19B Validation representation is non-finite");
        out << values[i];
    }
    out << ']';
    return out.str();
}

ReadoutLabel prediction_label(const ana::experience::PredictionData& prediction) {
    prediction.validate();
    if(!prediction.cited_witness_ids.empty())
        throw std::invalid_argument("WP-19B readout Validation must not fabricate witness references");
    ReadoutLabel result;
    result.status=prediction.answer_status;
    if(result.status==ana::task::AnswerStatus::Resolved) {
        if(prediction.answers.size()!=1)
            throw std::invalid_argument("WP-19B v0.1 Validation expects one canonical answer element");
        result.slot=prediction.answers.front().slot;
        result.value=prediction.answers.front().value;
    } else if(!prediction.answers.empty()) {
        throw std::invalid_argument("non-resolved WP-19B Validation prediction contains answer elements");
    }
    result.validate();
    return result;
}

} // namespace

void FrozenValidationManifest::validate(
    const ana::task::DatasetManifest& dataset,std::size_t input_dim) const {
    dataset.validate();
    if(manifest_id.empty()||protocol_id!="ANA-07-WP19B-PROTOTYPE-01"||protocol_version!="0.1"||
       dataset_manifest_id!=dataset.id||dataset_manifest_fingerprint!=dataset.fingerprint()||
       input_dim==0||probes.empty())
        throw std::invalid_argument("WP-19B frozen Validation manifest identity or dataset binding is incomplete");
    std::set<std::string> probe_ids;
    for(const auto& probe:probes) {
        if(probe.probe_id.empty()||probe.world_id.empty()||probe.world_fingerprint.empty()||
           probe.task_id.empty()||probe.task_fingerprint.empty()||probe.evidence_fingerprint.empty()||
           !probe_ids.insert(probe.probe_id).second)
            throw std::invalid_argument("WP-19B Validation probe identity/fingerprint is incomplete or duplicated");
        if(dataset.split_for_world(probe.world_id)!=ana::task::Split::Validation||
           dataset.world_fingerprint(probe.world_id)!=probe.world_fingerprint)
            throw std::invalid_argument("WP-19B Validation manifest contains a non-Validation or mismatched world");
        if(probe.representation.size()!=input_dim||
           !std::all_of(probe.representation.begin(),probe.representation.end(),
                        [](double value){return std::isfinite(value);}))
            throw std::invalid_argument("WP-19B Validation representation shape or finite-value check failed");
        probe.evaluator_target.validate();
    }
}

std::string FrozenValidationManifest::canonical_json() const {
    std::ostringstream out;
    out << "{\"schema_version\":1,\"manifest_id\":" << quote(manifest_id)
        << ",\"protocol_id\":" << quote(protocol_id)
        << ",\"protocol_version\":" << quote(protocol_version)
        << ",\"dataset_manifest_id\":" << quote(dataset_manifest_id)
        << ",\"dataset_manifest_fingerprint\":" << quote(dataset_manifest_fingerprint)
        << ",\"probes\":[";
    for(std::size_t i=0;i<probes.size();++i) {
        if(i)out << ',';
        const auto& probe=probes[i];
        out << "{\"probe_id\":" << quote(probe.probe_id)
            << ",\"world_id\":" << quote(probe.world_id)
            << ",\"world_fingerprint\":" << quote(probe.world_fingerprint)
            << ",\"task_id\":" << quote(probe.task_id)
            << ",\"task_fingerprint\":" << quote(probe.task_fingerprint)
            << ",\"evidence_fingerprint\":" << quote(probe.evidence_fingerprint)
            << ",\"representation\":" << double_array_json(probe.representation)
            << ",\"evaluator_target\":" << label_json(probe.evaluator_target) << '}';
    }
    out << "]}";
    return out.str();
}

std::string FrozenValidationManifest::digest() const {
    return ana::protocol::sha256_hex(canonical_json());
}

void ReadoutValidationReceipt::validate() const {
    if(protocol_id!="ANA-07-WP19B-PROTOTYPE-01"||protocol_version!="0.1"||
       parent_checkpoint_id.empty()||candidate_checkpoint_id.empty()||
       !digest_shape(parent_manifest_digest)||!digest_shape(readout_parameter_digest)||
       !digest_shape(training_batch_digest)||dataset_manifest_id.empty()||
       dataset_manifest_fingerprint.empty()||validation_manifest_id.empty()||
       !digest_shape(validation_manifest_digest)||probe_count==0||probe_count!=results.size()||
       correct_count>probe_count)
        throw std::invalid_argument("WP-19B Validation receipt identity, digest or count is invalid");
    std::set<std::string> probe_ids,prediction_ids;
    std::size_t observed_correct=0;
    for(const auto& result:results) {
        if(result.probe_id.empty()||result.prediction_id.empty()||
           !probe_ids.insert(result.probe_id).second||!prediction_ids.insert(result.prediction_id).second)
            throw std::invalid_argument("WP-19B Validation receipt has duplicate or empty probe/prediction IDs");
        result.evaluator_target.validate();
        result.prediction.validate();
        const bool expected=same_label(result.evaluator_target,result.prediction);
        if(result.correct!=expected)
            throw std::invalid_argument("WP-19B Validation receipt correctness flag is inconsistent with labels");
        if(result.correct)++observed_correct;
    }
    if(observed_correct!=correct_count)
        throw std::invalid_argument("WP-19B Validation receipt correct count does not match probe results");
}

std::string ReadoutValidationReceipt::canonical_json() const {
    std::ostringstream out;
    out << "{\"schema_version\":1,\"protocol_id\":" << quote(protocol_id)
        << ",\"protocol_version\":" << quote(protocol_version)
        << ",\"parent_checkpoint_id\":" << quote(parent_checkpoint_id)
        << ",\"parent_manifest_digest\":" << quote(parent_manifest_digest)
        << ",\"candidate_checkpoint_id\":" << quote(candidate_checkpoint_id)
        << ",\"readout_parameter_digest\":" << quote(readout_parameter_digest)
        << ",\"training_batch_digest\":" << quote(training_batch_digest)
        << ",\"dataset_manifest_id\":" << quote(dataset_manifest_id)
        << ",\"dataset_manifest_fingerprint\":" << quote(dataset_manifest_fingerprint)
        << ",\"validation_manifest_id\":" << quote(validation_manifest_id)
        << ",\"validation_manifest_digest\":" << quote(validation_manifest_digest)
        << ",\"probe_count\":" << probe_count << ",\"correct_count\":" << correct_count
        << ",\"results\":[";
    for(std::size_t i=0;i<results.size();++i) {
        if(i)out << ',';
        const auto& result=results[i];
        out << "{\"probe_id\":" << quote(result.probe_id)
            << ",\"prediction_id\":" << quote(result.prediction_id)
            << ",\"evaluator_target\":" << label_json(result.evaluator_target)
            << ",\"prediction\":" << label_json(result.prediction)
            << ",\"correct\":" << (result.correct?"true":"false") << '}';
    }
    out << "]}";
    return out.str();
}

std::string ReadoutValidationReceipt::digest() const {
    validate();
    return ana::protocol::sha256_hex(canonical_json());
}

ReadoutValidationReceipt ReadoutValidationReceipt::parse(const std::string& json) {
    const auto root=ana::detail::parse_json_value(json);
    exact_keys(root,{"schema_version","protocol_id","protocol_version","parent_checkpoint_id",
        "parent_manifest_digest","candidate_checkpoint_id","readout_parameter_digest","training_batch_digest",
        "dataset_manifest_id","dataset_manifest_fingerprint","validation_manifest_id","validation_manifest_digest",
        "probe_count","correct_count","results"});
    if(root.at("schema_version").u64()!=1||root.at("results").type!=JsonValue::Type::Array)
        throw std::invalid_argument("unsupported WP-19B Validation receipt schema");
    ReadoutValidationReceipt result;
    result.protocol_id=root.at("protocol_id").string();
    result.protocol_version=root.at("protocol_version").string();
    result.parent_checkpoint_id=root.at("parent_checkpoint_id").string();
    result.parent_manifest_digest=root.at("parent_manifest_digest").string();
    result.candidate_checkpoint_id=root.at("candidate_checkpoint_id").string();
    result.readout_parameter_digest=root.at("readout_parameter_digest").string();
    result.training_batch_digest=root.at("training_batch_digest").string();
    result.dataset_manifest_id=root.at("dataset_manifest_id").string();
    result.dataset_manifest_fingerprint=root.at("dataset_manifest_fingerprint").string();
    result.validation_manifest_id=root.at("validation_manifest_id").string();
    result.validation_manifest_digest=root.at("validation_manifest_digest").string();
    result.probe_count=as_size(root.at("probe_count"));
    result.correct_count=as_size(root.at("correct_count"));
    for(const auto& item:root.at("results").array) {
        exact_keys(item,{"probe_id","prediction_id","evaluator_target","prediction","correct"});
        ReadoutValidationProbeResult probe;
        probe.probe_id=item.at("probe_id").string();
        probe.prediction_id=item.at("prediction_id").string();
        probe.evaluator_target=parse_label(item.at("evaluator_target"));
        probe.prediction=parse_label(item.at("prediction"));
        probe.correct=item.at("correct").boolean();
        result.results.push_back(std::move(probe));
    }
    result.validate();
    return result;
}

ReadoutValidationReceipt ReadoutValidationEvaluator::evaluate_once(
    const TaskOutputReadout& readout,const ana::task::DatasetManifest& dataset,
    const FrozenValidationManifest& manifest,const std::string& parent_checkpoint_id,
    const std::string& parent_manifest_digest,const std::string& candidate_checkpoint_id,
    const ReadoutUpdateReceipt& update) {
    update.validate();
    manifest.validate(dataset,readout.parameters().input_dim);
    if(parent_checkpoint_id.empty()||!digest_shape(parent_manifest_digest)||candidate_checkpoint_id.empty()||
       update.update_steps!=1||readout.update_steps_applied()!=1||
       update.after_digest!=readout.parameter_digest()||update.training_batch_manifest_json.empty()||
       ana::protocol::sha256_hex(update.training_batch_manifest_json)!=update.training_batch_digest)
        throw std::invalid_argument("WP-19B frozen Validation entry does not bind the exact one-step Development candidate");
    const auto before_digest=readout.parameter_digest();
    const auto before_steps=readout.update_steps_applied();
    ReadoutValidationReceipt receipt;
    receipt.protocol_id=manifest.protocol_id;
    receipt.protocol_version=manifest.protocol_version;
    receipt.parent_checkpoint_id=parent_checkpoint_id;
    receipt.parent_manifest_digest=parent_manifest_digest;
    receipt.candidate_checkpoint_id=candidate_checkpoint_id;
    receipt.readout_parameter_digest=before_digest;
    receipt.training_batch_digest=update.training_batch_digest;
    receipt.dataset_manifest_id=manifest.dataset_manifest_id;
    receipt.dataset_manifest_fingerprint=manifest.dataset_manifest_fingerprint;
    receipt.validation_manifest_id=manifest.manifest_id;
    receipt.validation_manifest_digest=manifest.digest();
    for(const auto& probe:manifest.probes) {
        ana::neural::NeuralOutput input;
        input.representation=probe.representation;
        input.parameter_version=readout.parameters().base_parameter_version;
        const std::string prediction_id=manifest.manifest_id+"::"+probe.probe_id;
        const auto prediction=readout.predict(input,prediction_id);
        ReadoutValidationProbeResult result;
        result.probe_id=probe.probe_id;
        result.prediction_id=prediction_id;
        result.evaluator_target=probe.evaluator_target;
        result.prediction=prediction_label(prediction);
        result.correct=same_label(result.evaluator_target,result.prediction);
        receipt.results.push_back(std::move(result));
    }
    receipt.probe_count=receipt.results.size();
    receipt.correct_count=static_cast<std::size_t>(std::count_if(receipt.results.begin(),receipt.results.end(),
        [](const auto& result){return result.correct;}));
    if(readout.parameter_digest()!=before_digest||readout.update_steps_applied()!=before_steps)
        throw std::runtime_error("WP-19B frozen Validation unexpectedly changed candidate parameters/update budget");
    receipt.validate();
    return receipt;
}

} // namespace ana::learning
