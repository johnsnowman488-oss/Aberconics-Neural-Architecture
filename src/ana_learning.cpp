#include "ana_learning.hpp"

#include "ana_protocol.hpp"
#include "ana_json_internal.hpp"
#include "ana_learning_selection.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace ana::learning {
namespace {
const char* kReadoutCandidateCondition = "ana-0.7-wp19b-readout-candidate";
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
std::string number(double value) {
    if (!std::isfinite(value)) throw std::invalid_argument("readout contains a non-finite number");
    std::ostringstream out; out.imbue(std::locale::classic());
    out << std::setprecision(std::numeric_limits<double>::max_digits10) << value;
    return out.str();
}
void vector_json(std::ostringstream& out, const std::vector<double>& values) {
    out << '[';
    for (std::size_t i=0;i<values.size();++i) { if(i) out << ','; out << number(values[i]); }
    out << ']';
}
double as_double(const JsonValue& value) {
    if (value.type != JsonValue::Type::Number) throw std::invalid_argument("readout JSON expected number");
    std::size_t used=0; const auto result=std::stod(value.scalar,&used);
    if (used!=value.scalar.size() || !std::isfinite(result))
        throw std::invalid_argument("readout JSON number is invalid");
    return result;
}
std::size_t as_size(const JsonValue& value) {
    const auto n=value.u64();
    if(n>static_cast<std::uint64_t>(std::numeric_limits<std::size_t>::max()))
        throw std::invalid_argument("readout JSON dimension overflow");
    return static_cast<std::size_t>(n);
}
std::vector<double> parse_doubles(const JsonValue& value) {
    if(value.type!=JsonValue::Type::Array) throw std::invalid_argument("readout JSON expected numeric array");
    std::vector<double> out; out.reserve(value.array.size());
    for(const auto& item:value.array) out.push_back(as_double(item));
    return out;
}
std::vector<std::string> parse_strings(const JsonValue& value) {
    if(value.type!=JsonValue::Type::Array) throw std::invalid_argument("readout JSON expected string array");
    std::vector<std::string> out; out.reserve(value.array.size());
    for(const auto& item:value.array) out.push_back(item.string());
    return out;
}
std::string status_name(ana::task::AnswerStatus value) {
    return ana::task::answer_status_name(value);
}
ana::task::AnswerStatus parse_status(const std::string& value) {
    for(const auto status:{ana::task::AnswerStatus::Resolved,ana::task::AnswerStatus::Ambiguous,
                           ana::task::AnswerStatus::Conflict,ana::task::AnswerStatus::InsufficientEvidence,
                           ana::task::AnswerStatus::NoMatch})
        if(status_name(status)==value) return status;
    throw std::invalid_argument("unknown readout answer status");
}
bool digest_shape(const std::string& value) {
    return value.size()==64 && std::all_of(value.begin(),value.end(),[](unsigned char c){
        return (c>='0'&&c<='9')||(c>='a'&&c<='f');
    });
}
void exact_keys(const JsonValue& value,const std::set<std::string>& keys) {
    if(value.type!=JsonValue::Type::Object||value.object.size()!=keys.size())
        throw std::invalid_argument("readout JSON object has unexpected fields");
    for(const auto& key:keys) if(!value.find(key))
        throw std::invalid_argument("readout JSON is missing field: "+key);
}
std::string envelope_json(const std::string& readout,const ReadoutUpdateReceipt& update,
                          const std::string& parent_id,const std::string& parent_manifest_digest,
                          const std::string& neural_digest,const ReadoutValidationReceipt& validation) {
    std::ostringstream out;
    out << "{\"schema_version\":3,\"kind\":\"ANA_WP19B_READOUT_CANDIDATE\","
        << "\"parent_checkpoint_id\":" << quote(parent_id)
        << ",\"parent_manifest_digest\":" << quote(parent_manifest_digest)
        << ",\"frozen_neural_payload_digest\":" << quote(neural_digest)
        << ",\"readout\":" << readout
        << ",\"update_receipt\":" << update.canonical_json()
        << ",\"validation_receipt\":" << validation.canonical_json() << '}';
    return out.str();
}
std::string json_value_canonical(const JsonValue& value) {
    switch(value.type) {
    case JsonValue::Type::Null:return "null";
    case JsonValue::Type::Boolean:return value.scalar;
    case JsonValue::Type::Number:return value.scalar;
    case JsonValue::Type::String:return quote(value.scalar);
    case JsonValue::Type::Array:{
        std::string out="[";
        for(std::size_t i=0;i<value.array.size();++i){if(i)out+=",";out+=json_value_canonical(value.array[i]);}
        return out+"]";
    }
    case JsonValue::Type::Object:{
        std::string out="{";
        bool first=true;
        for(const auto& item:value.object){if(!first)out+=",";first=false;out+=quote(item.first)+":"+json_value_canonical(item.second);}
        return out+"}";
    }
    }
    throw std::invalid_argument("unknown JSON value type");
}
struct ParsedEnvelope {
    std::string parent_id,parent_digest,neural_digest;
    ReadoutParameters parameters;
    ReadoutUpdateReceipt update;
    ReadoutValidationReceipt validation;
};
ParsedEnvelope parse_envelope(const std::string& json) {
    const auto root=ana::detail::parse_json_value(json);
    exact_keys(root,{"schema_version","kind","parent_checkpoint_id","parent_manifest_digest",
                     "frozen_neural_payload_digest","readout","update_receipt","validation_receipt"});
    if(root.at("schema_version").u64()!=3||root.at("kind").string()!="ANA_WP19B_READOUT_CANDIDATE")
        throw std::invalid_argument("unsupported WP-19B candidate optimizer-state schema");
    ParsedEnvelope result;
    result.parent_id=root.at("parent_checkpoint_id").string();
    result.parent_digest=root.at("parent_manifest_digest").string();
    result.neural_digest=root.at("frozen_neural_payload_digest").string();
    // Re-serialize using the readout schema's canonical field order.
    const auto& readout=root.at("readout");
    exact_keys(readout,{"schema_version","input_dim","base_parameter_version","version","update_steps_applied","labels","weights","biases"});
    std::ostringstream raw;
    raw << "{\"schema_version\":" << readout.at("schema_version").u64()
        << ",\"input_dim\":" << readout.at("input_dim").u64()
        << ",\"base_parameter_version\":" << quote(readout.at("base_parameter_version").string())
        << ",\"version\":" << quote(readout.at("version").string())
        << ",\"update_steps_applied\":" << readout.at("update_steps_applied").u64() << ",\"labels\":[";
    const auto& labels=readout.at("labels");
    if(labels.type!=JsonValue::Type::Array) throw std::invalid_argument("candidate readout labels are malformed");
    for(std::size_t i=0;i<labels.array.size();++i) {
        if(i)raw << ',';
        const auto& label=labels.array[i];
        exact_keys(label,{"status","slot","value"});
        raw << "{\"status\":" << quote(label.at("status").string())
            << ",\"slot\":" << quote(label.at("slot").string())
            << ",\"value\":" << quote(label.at("value").string()) << '}';
    }
    raw << "],\"weights\":[";
    const auto weights=parse_doubles(readout.at("weights"));
    for(std::size_t i=0;i<weights.size();++i) { if(i)raw << ','; raw << number(weights[i]); }
    raw << "],\"biases\":[";
    const auto biases=parse_doubles(readout.at("biases"));
    for(std::size_t i=0;i<biases.size();++i) { if(i)raw << ','; raw << number(biases[i]); }
    raw << "]}";
    result.parameters=ReadoutParameters::parse(raw.str());
    const auto& receipt=root.at("update_receipt");
    exact_keys(receipt,{"examples","update_steps","gradient_l2_before_clip","gradient_l2_after_clip",
                        "parameter_delta_l2","learning_rate","gradient_l2_cap","parameter_delta_l2_cap",
                        "training_batch_digest","training_examples_digest_sha256","training_batch_manifest_json","feedback_event_digests_sha256","before_digest","after_digest",
                        "experience_ids","feedback_event_ids"});
    result.update.examples=as_size(receipt.at("examples"));
    result.update.update_steps=as_size(receipt.at("update_steps"));
    result.update.gradient_l2_before_clip=as_double(receipt.at("gradient_l2_before_clip"));
    result.update.gradient_l2_after_clip=as_double(receipt.at("gradient_l2_after_clip"));
    result.update.parameter_delta_l2=as_double(receipt.at("parameter_delta_l2"));
    result.update.learning_rate=as_double(receipt.at("learning_rate"));
    result.update.gradient_l2_cap=as_double(receipt.at("gradient_l2_cap"));
    result.update.parameter_delta_l2_cap=as_double(receipt.at("parameter_delta_l2_cap"));
    result.update.training_batch_digest=receipt.at("training_batch_digest").string();
    result.update.training_examples_digest_sha256=receipt.at("training_examples_digest_sha256").string();
    result.update.training_batch_manifest_json=receipt.at("training_batch_manifest_json").string();
    result.update.feedback_event_digests_sha256=parse_strings(receipt.at("feedback_event_digests_sha256"));
    result.update.before_digest=receipt.at("before_digest").string();
    result.update.after_digest=receipt.at("after_digest").string();
    result.update.experience_ids=parse_strings(receipt.at("experience_ids"));
    result.update.feedback_event_ids=parse_strings(receipt.at("feedback_event_ids"));
    result.update.validate();
    result.validation=ReadoutValidationReceipt::parse(json_value_canonical(root.at("validation_receipt")));
    if(!digest_shape(result.parent_digest)||!digest_shape(result.neural_digest))
        throw std::invalid_argument("candidate envelope parent/neural digest is malformed");
    return result;
}
}

void ReadoutLabel::validate() const {
    if(status==ana::task::AnswerStatus::Resolved) {
        if(slot.empty()||value.empty()) throw std::invalid_argument("resolved readout labels require one answer slot/value");
    } else if(!slot.empty()||!value.empty()) {
        throw std::invalid_argument("non-resolved readout labels cannot carry answer elements");
    }
}
void ReadoutParameters::validate() const {
    if(input_dim==0||base_parameter_version.empty()||version.empty()||labels.empty()||update_steps_applied>1||
       weights.size()!=input_dim*labels.size()||biases.size()!=labels.size())
        throw std::invalid_argument("readout parameter identity or tensor shape is invalid");
    if(labels.size()==1&&labels.front().status!=ana::task::AnswerStatus::InsufficientEvidence)
        throw std::invalid_argument("single-class WP-19B bootstrap readout must abstain");
    std::set<std::string> identities;
    for(const auto& label:labels) {
        label.validate();
        const auto identity=status_name(label.status)+"|"+label.slot+"|"+label.value;
        if(!identities.insert(identity).second) throw std::invalid_argument("readout label vocabulary contains duplicates");
    }
    for(double x:weights) if(!std::isfinite(x)) throw std::invalid_argument("readout weights are non-finite");
    for(double x:biases) if(!std::isfinite(x)) throw std::invalid_argument("readout biases are non-finite");
}
std::string ReadoutParameters::canonical_json() const {
    validate();
    std::ostringstream out; out.imbue(std::locale::classic());
    out << "{\"schema_version\":2,\"input_dim\":" << input_dim
        << ",\"base_parameter_version\":" << quote(base_parameter_version)
        << ",\"version\":" << quote(version)
        << ",\"update_steps_applied\":" << update_steps_applied << ",\"labels\":[";
    for(std::size_t i=0;i<labels.size();++i) {
        if(i)out << ',';
        out << "{\"status\":" << quote(status_name(labels[i].status))
            << ",\"slot\":" << quote(labels[i].slot)
            << ",\"value\":" << quote(labels[i].value) << '}';
    }
    out << "],\"weights\":"; vector_json(out,weights);
    out << ",\"biases\":"; vector_json(out,biases); out << '}';
    return out.str();
}
std::string ReadoutParameters::digest() const { return ana::protocol::sha256_hex(canonical_json()); }
ReadoutParameters ReadoutParameters::parse(const std::string& json) {
    const auto root=ana::detail::parse_json_value(json);
    exact_keys(root,{"schema_version","input_dim","base_parameter_version","version","update_steps_applied","labels","weights","biases"});
    if(root.at("schema_version").u64()!=2) throw std::invalid_argument("unsupported task readout schema");
    ReadoutParameters result;
    result.input_dim=as_size(root.at("input_dim"));
    result.base_parameter_version=root.at("base_parameter_version").string();
    result.version=root.at("version").string();
    result.update_steps_applied=as_size(root.at("update_steps_applied"));
    if(root.at("labels").type!=JsonValue::Type::Array) throw std::invalid_argument("readout labels must be an array");
    for(const auto& item:root.at("labels").array) {
        exact_keys(item,{"status","slot","value"});
        result.labels.push_back({parse_status(item.at("status").string()),item.at("slot").string(),item.at("value").string()});
    }
    result.weights=parse_doubles(root.at("weights")); result.biases=parse_doubles(root.at("biases"));
    result.validate();
    if(result.canonical_json()!=json) throw std::invalid_argument("readout parameter payload is not canonical JSON");
    return result;
}
void ReadoutTrainingExample::validate(std::size_t input_dim,std::size_t label_count) const {
    if(representation.size()!=input_dim||target_label>=label_count||experience_id.empty()||
       feedback_event_id.empty()||!digest_shape(feedback_digest_sha256))
        throw std::invalid_argument("readout training example lacks exact feature/feedback provenance");
    for(double x:representation) if(!std::isfinite(x))
        throw std::invalid_argument("readout training representation is non-finite");
}
void ReadoutUpdateReceipt::validate() const {
    if(examples<2||examples>TaskOutputReadout::MaximumBatchExamples||update_steps!=1||
       !std::isfinite(gradient_l2_before_clip)||!std::isfinite(gradient_l2_after_clip)||
       !std::isfinite(parameter_delta_l2)||gradient_l2_before_clip<=0.0||
       gradient_l2_after_clip>TaskOutputReadout::MaximumGradientL2+1e-12||
       parameter_delta_l2<=0.0||parameter_delta_l2>TaskOutputReadout::MaximumParameterDeltaL2+1e-12||
       learning_rate!=TaskOutputReadout::LearningRate||gradient_l2_cap!=TaskOutputReadout::MaximumGradientL2||
       parameter_delta_l2_cap!=TaskOutputReadout::MaximumParameterDeltaL2||
       !digest_shape(training_batch_digest)||!digest_shape(training_examples_digest_sha256)||feedback_event_digests_sha256.size()!=examples||
       (!training_batch_manifest_json.empty()&&ana::protocol::sha256_hex(training_batch_manifest_json)!=training_batch_digest)||
       !digest_shape(before_digest)||!digest_shape(after_digest)||before_digest==after_digest||
       experience_ids.size()!=examples||feedback_event_ids.size()!=examples)
        throw std::invalid_argument("readout update receipt violates the WP-19B bounded update contract");
    std::set<std::string> exp(experience_ids.begin(),experience_ids.end());
    std::set<std::string> events(feedback_event_ids.begin(),feedback_event_ids.end());
    if(exp.size()!=examples||events.size()!=examples)
        throw std::invalid_argument("readout update receipt contains duplicate experience/feedback identity");
    for(const auto& digest:feedback_event_digests_sha256) if(!digest_shape(digest))
        throw std::invalid_argument("readout update receipt contains malformed feedback digest");
}
std::string ReadoutUpdateReceipt::canonical_json() const {
    validate();
    std::ostringstream out; out.imbue(std::locale::classic());
    out << "{\"examples\":" << examples << ",\"update_steps\":" << update_steps
        << ",\"gradient_l2_before_clip\":" << number(gradient_l2_before_clip)
        << ",\"gradient_l2_after_clip\":" << number(gradient_l2_after_clip)
        << ",\"parameter_delta_l2\":" << number(parameter_delta_l2)
        << ",\"learning_rate\":" << number(learning_rate)
        << ",\"gradient_l2_cap\":" << number(gradient_l2_cap)
        << ",\"parameter_delta_l2_cap\":" << number(parameter_delta_l2_cap)
        << ",\"training_batch_digest\":" << quote(training_batch_digest)
        << ",\"training_examples_digest_sha256\":" << quote(training_examples_digest_sha256)
        << ",\"training_batch_manifest_json\":" << quote(training_batch_manifest_json)
        << ",\"feedback_event_digests_sha256\":[";
    for(std::size_t i=0;i<feedback_event_digests_sha256.size();++i) { if(i)out << ','; out << quote(feedback_event_digests_sha256[i]); }
    out << "],\"before_digest\":" << quote(before_digest)
        << ",\"after_digest\":" << quote(after_digest) << ",\"experience_ids\":[";
    for(std::size_t i=0;i<experience_ids.size();++i) { if(i)out << ','; out << quote(experience_ids[i]); }
    out << "],\"feedback_event_ids\":[";
    for(std::size_t i=0;i<feedback_event_ids.size();++i) { if(i)out << ','; out << quote(feedback_event_ids[i]); }
    out << "]}"; return out.str();
}
TaskOutputReadout::TaskOutputReadout(ReadoutParameters parameters):parameters_(std::move(parameters)) {
    parameters_.validate();
}
TaskOutputReadout TaskOutputReadout::abstention_only(
    std::size_t input_dim,const std::string& base_parameter_version,const std::string& readout_version) {
    ReadoutParameters parameters;
    parameters.input_dim=input_dim;
    parameters.base_parameter_version=base_parameter_version;
    parameters.version=readout_version;
    parameters.labels={{ana::task::AnswerStatus::InsufficientEvidence,"",""}};
    parameters.weights.assign(input_dim,0.0);
    parameters.biases.assign(1,0.0);
    return TaskOutputReadout(std::move(parameters));
}
ana::experience::PredictionData TaskOutputReadout::predict(
    const ana::neural::NeuralOutput& output,const std::string& prediction_id) const {
    if(prediction_id.empty()||output.parameter_version!=parameters_.base_parameter_version||
       output.representation.size()!=parameters_.input_dim)
        throw std::invalid_argument("readout input does not match its frozen representation contract");
    for(double x:output.representation) if(!std::isfinite(x))
        throw std::invalid_argument("readout input contains non-finite representation values");
    std::size_t best=0; double best_score=-std::numeric_limits<double>::infinity();
    for(std::size_t k=0;k<parameters_.labels.size();++k) {
        double score=parameters_.biases[k];
        for(std::size_t j=0;j<parameters_.input_dim;++j)
            score+=parameters_.weights[k*parameters_.input_dim+j]*output.representation[j];
        if(!std::isfinite(score)) throw std::runtime_error("readout produced non-finite logits");
        if(score>best_score) { best_score=score; best=k; }
    }
    const auto& label=parameters_.labels[best];
    ana::experience::PredictionData prediction;
    prediction.prediction_id=prediction_id;
    prediction.answer_status=label.status;
    if(label.status==ana::task::AnswerStatus::Resolved)
        prediction.answers.push_back({label.slot,label.value});
    prediction.validate();
    return prediction;
}
ReadoutUpdateReceipt TaskOutputReadout::train_once(const std::vector<ReadoutTrainingExample>& examples,
                                                       const std::string& exact_batch_digest,
                                                       const std::string& exact_batch_manifest_json) {
    if(examples.size()<2||examples.size()>MaximumBatchExamples)
        throw std::invalid_argument("WP-19B batch must contain between two and eight examples");
    std::set<std::string> experience_ids,feedback_ids;
    std::set<std::size_t> target_classes;
    for(const auto& example:examples) {
        example.validate(parameters_.input_dim,parameters_.labels.size());
        if(!experience_ids.insert(example.experience_id).second||
           !feedback_ids.insert(example.feedback_event_id).second)
            throw std::invalid_argument("WP-19B batch contains duplicate experience or feedback event");
        target_classes.insert(example.target_label);
    }
    if(target_classes.size()<2) throw std::invalid_argument("WP-19B batch requires at least two distinct target labels");
    if(parameters_.update_steps_applied!=0)
        throw std::invalid_argument("WP-19B readout candidate update budget is exhausted; a new child checkpoint is required");
    std::ostringstream batch_json; batch_json.imbue(std::locale::classic());
    batch_json << "{\"schema_version\":1,\"examples\":[";
    for(std::size_t i=0;i<examples.size();++i) {
        if(i)batch_json << ',';
        const auto& example=examples[i];
        batch_json << "{\"experience_id\":" << quote(example.experience_id)
                   << ",\"feedback_event_id\":" << quote(example.feedback_event_id)
                   << ",\"feedback_digest_sha256\":" << quote(example.feedback_digest_sha256)
                   << ",\"target_label\":" << example.target_label << ",\"representation\":";
        vector_json(batch_json,example.representation); batch_json << '}';
    }
    batch_json << "]}";
    const auto examples_digest=ana::protocol::sha256_hex(batch_json.str());
    if(!exact_batch_digest.empty()&&!digest_shape(exact_batch_digest))
        throw std::invalid_argument("WP-19B exact Development batch digest is malformed");
    if(!exact_batch_manifest_json.empty()&&
       (exact_batch_digest.empty()||ana::protocol::sha256_hex(exact_batch_manifest_json)!=exact_batch_digest))
        throw std::invalid_argument("WP-19B selected batch manifest does not match its exact digest");
    const auto batch_digest=exact_batch_digest.empty()?examples_digest:exact_batch_digest;
    const auto before=parameters_.digest();
    std::vector<double> grad_w(parameters_.weights.size(),0.0),grad_b(parameters_.biases.size(),0.0);
    for(const auto& example:examples) {
        std::vector<double> logits(parameters_.labels.size());
        double maximum=-std::numeric_limits<double>::infinity();
        for(std::size_t k=0;k<parameters_.labels.size();++k) {
            double z=parameters_.biases[k];
            for(std::size_t j=0;j<parameters_.input_dim;++j)
                z+=parameters_.weights[k*parameters_.input_dim+j]*example.representation[j];
            logits[k]=z; maximum=std::max(maximum,z);
        }
        double denominator=0.0;
        for(double& z:logits) { z=std::exp(z-maximum); denominator+=z; }
        if(!std::isfinite(denominator)||denominator<=0.0) throw std::runtime_error("readout softmax normalization failed");
        for(std::size_t k=0;k<parameters_.labels.size();++k) {
            const double error=logits[k]/denominator-(k==example.target_label?1.0:0.0);
            grad_b[k]+=error/static_cast<double>(examples.size());
            for(std::size_t j=0;j<parameters_.input_dim;++j)
                grad_w[k*parameters_.input_dim+j]+=error*example.representation[j]/static_cast<double>(examples.size());
        }
    }
    double norm_squared=0.0;
    for(double x:grad_w) norm_squared+=x*x;
    for(double x:grad_b) norm_squared+=x*x;
    const double raw_norm=std::sqrt(norm_squared);
    if(!std::isfinite(raw_norm)||raw_norm<=0.0) throw std::runtime_error("readout gradient is zero or non-finite");
    const double scale=raw_norm>MaximumGradientL2?MaximumGradientL2/raw_norm:1.0;
    for(double& x:grad_w)x*=scale;
    for(double& x:grad_b)x*=scale;
    double delta_squared=0.0;
    for(double& x:grad_w) { const double delta=-LearningRate*x; x=delta; delta_squared+=delta*delta; }
    for(double& x:grad_b) { const double delta=-LearningRate*x; x=delta; delta_squared+=delta*delta; }
    double delta_norm=std::sqrt(delta_squared);
    if(!std::isfinite(delta_norm)||delta_norm<=0.0) throw std::runtime_error("readout parameter delta is zero or non-finite");
    const double delta_scale=delta_norm>MaximumParameterDeltaL2?MaximumParameterDeltaL2/delta_norm:1.0;
    for(std::size_t i=0;i<parameters_.weights.size();++i) parameters_.weights[i]+=grad_w[i]*delta_scale;
    for(std::size_t i=0;i<parameters_.biases.size();++i) parameters_.biases[i]+=grad_b[i]*delta_scale;
    parameters_.version += "/wp19b-update-1";
    parameters_.update_steps_applied=1;
    parameters_.validate();
    ReadoutUpdateReceipt receipt;
    receipt.examples=examples.size(); receipt.update_steps=1;
    receipt.gradient_l2_before_clip=raw_norm; receipt.gradient_l2_after_clip=std::min(raw_norm,MaximumGradientL2);
    receipt.parameter_delta_l2=delta_norm*delta_scale;
    receipt.training_batch_digest=batch_digest;
    receipt.training_examples_digest_sha256=examples_digest;
    receipt.training_batch_manifest_json=exact_batch_manifest_json;
    receipt.learning_rate=LearningRate; receipt.gradient_l2_cap=MaximumGradientL2;
    receipt.parameter_delta_l2_cap=MaximumParameterDeltaL2;
    receipt.before_digest=before; receipt.after_digest=parameters_.digest();
    for(const auto& example:examples) {
        receipt.experience_ids.push_back(example.experience_id);
        receipt.feedback_event_ids.push_back(example.feedback_event_id);
        receipt.feedback_event_digests_sha256.push_back(example.feedback_digest_sha256);
    }
    receipt.validate(); return receipt;
}
void CandidateCheckpointReceipt::validate() const {
    if(parent_checkpoint_id.empty()||candidate_checkpoint_id.empty()||
       parent_checkpoint_id==candidate_checkpoint_id||!digest_shape(parent_manifest_digest)||
       !digest_shape(candidate_manifest_digest)||!digest_shape(frozen_neural_payload_digest)||
       !digest_shape(readout_parameter_digest)||!digest_shape(validation_receipt_digest)||update_steps!=1)
        throw std::invalid_argument("WP-19B candidate checkpoint receipt is incomplete");
}
CandidateCheckpointReceipt ReadoutCandidateCheckpoint::commit(
    const ana::runtime::DevelopmentalCheckpointStore& store,const std::string& parent_id,
    const std::string& candidate_id,const std::string& child_revision,
    const TaskOutputReadout& readout,const ReadoutUpdateReceipt& update,
    const DevelopmentLearningBatch& batch,const ReadoutValidationReceipt& validation) {
    update.validate();batch.validate();validation.validate();
    if(update.update_steps!=1||readout.parameters().update_steps_applied!=1||readout.validation_passes_applied()!=1)
        throw std::invalid_argument("WP-19B candidate checkpoint requires exactly one applied update");
    if(readout.validation_passes_applied_!=1||update.training_batch_manifest_json.empty()||
       update.training_batch_digest!=batch.batch_digest||
       update.training_batch_manifest_json!=batch.canonical_json()||
       batch.base_parameter_version!=readout.parameters().base_parameter_version||
       batch.selected_experience_ids!=update.experience_ids)
        throw std::invalid_argument("WP-19B candidate checkpoint requires the exact validated DevelopmentLearningBatch used by the update");
    if(batch.examples.size()!=update.experience_ids.size()||
       batch.examples.size()!=update.feedback_event_ids.size()||
       batch.examples.size()!=update.feedback_event_digests_sha256.size())
        throw std::invalid_argument("WP-19B candidate batch and update receipt counts differ");
    for(std::size_t i=0;i<batch.examples.size();++i) {
        if(batch.examples[i].experience_id!=update.experience_ids[i]||
           batch.examples[i].feedback_event_id!=update.feedback_event_ids[i]||
           batch.examples[i].feedback_digest_sha256!=update.feedback_event_digests_sha256[i])
            throw std::invalid_argument("WP-19B candidate batch and update receipt provenance differ");
    }
    if(update.after_digest!=readout.parameter_digest())
        throw std::invalid_argument("update receipt does not bind the supplied candidate readout parameters");
    const auto parent=store.load_manifest(parent_id); store.verify(parent);
    if(validation.parent_checkpoint_id!=parent_id||validation.parent_manifest_digest!=parent.integrity_sha256||
       validation.candidate_checkpoint_id!=candidate_id||validation.readout_parameter_digest!=readout.parameter_digest()||
       validation.training_batch_digest!=update.training_batch_digest||
       validation.dataset_manifest_id!=batch.dataset_manifest_id||
       validation.dataset_manifest_fingerprint!=batch.dataset_manifest_fingerprint)
        throw std::invalid_argument("WP-19B Validation receipt does not bind the exact parent, candidate, readout and Development batch");
    if(parent.condition_id!="full_learning_disabled_ana")
        throw std::invalid_argument("WP-19B candidate parent must be the frozen full_learning_disabled_ana baseline");
    for(const auto& existing_id:store.checkpoint_ids()) {
        if(existing_id==parent_id)continue;
        const auto existing=store.load_manifest(existing_id);
        if(existing.parent_checkpoint_id==parent_id&&existing.condition_id==kReadoutCandidateCondition)
            throw std::invalid_argument("WP-19B frozen parent already has its single authorised readout candidate child");
    }
    const auto parent_payloads=store.restore_payloads(parent);
    const auto optimizer_section=std::find_if(parent.sections.begin(),parent.sections.end(),
        [](const auto& section){return section.name=="optimizer_state";});
    if(optimizer_section==parent.sections.end()||
       optimizer_section->availability!=ana::runtime::CheckpointSectionAvailability::NotApplicable||
       parent_payloads.at("optimizer_state").find("NOT_PRESENT")==std::string::npos)
        throw std::invalid_argument("WP-19B parent must be the frozen learning-disabled checkpoint");
    if(readout.parameters().base_parameter_version!=parent.parameter_version)
        throw std::invalid_argument("readout is not bound to the exact frozen parent neural parameter version");
    auto inputs=std::map<std::string,ana::runtime::DevelopmentalCheckpointSectionInput>{};
    for(const auto& item:parent_payloads)
        inputs.emplace(item.first,ana::runtime::DevelopmentalCheckpointSectionInput{
            ana::runtime::CheckpointSectionAvailability::Available,item.second});
    const auto neural_digest=ana::protocol::sha256_hex(parent_payloads.at("neural_parameters"));
    inputs.at("optimizer_state").payload=envelope_json(readout.parameters().canonical_json(),update,
        parent_id,parent.integrity_sha256,neural_digest,validation);
    auto continuation=ana::runtime::parse_checkpoint_continuation_json(inputs.at("rng_continuation").payload);
    continuation.source_revision=child_revision;
    continuation.condition_id=kReadoutCandidateCondition;
    inputs.at("rng_continuation").payload=continuation.canonical_json();
    auto child=parent; child.checkpoint_id=candidate_id; child.parent_checkpoint_id=parent_id;
    child.source_revision=child_revision; child.condition_id=kReadoutCandidateCondition;
    child.integrity_sha256.clear(); child.sections.clear();
    auto saved=store.commit(std::move(child),inputs);
    CandidateCheckpointReceipt receipt{parent_id,candidate_id,parent.integrity_sha256,
        saved.integrity_sha256,neural_digest,readout.parameter_digest(),validation.digest(),1};
    receipt.validate(); return receipt;
}
TaskOutputReadout ReadoutCandidateCheckpoint::restore(
    const ana::runtime::DevelopmentalCheckpointStore& store,const std::string& parent_id,
    const std::string& candidate_id,CandidateCheckpointReceipt* receipt,ReadoutValidationReceipt* validation) {
    const auto parent=store.load_manifest(parent_id); store.verify(parent);
    const auto candidate=store.load_manifest(candidate_id); store.verify(candidate);
    if(parent.condition_id!="full_learning_disabled_ana"||
       candidate.parent_checkpoint_id!=parent_id||candidate.condition_id!=kReadoutCandidateCondition)
        throw std::invalid_argument("candidate checkpoint exact parent lineage/experimental condition mismatch");
    const auto parent_payloads=store.restore_payloads(parent);
    const auto child_payloads=store.restore_payloads(candidate);
    if(parent_payloads.at("neural_parameters")!=child_payloads.at("neural_parameters")||
       parent.parameter_version!=candidate.parameter_version)
        throw std::invalid_argument("candidate modified the frozen ANA representation payload/version");
    const auto parsed=parse_envelope(child_payloads.at("optimizer_state"));
    const auto neural_digest=ana::protocol::sha256_hex(parent_payloads.at("neural_parameters"));
    if(parsed.parent_id!=parent_id||parsed.parent_digest!=parent.integrity_sha256||
       parsed.neural_digest!=neural_digest||parsed.parameters.base_parameter_version!=parent.parameter_version||
       parsed.update.after_digest!=parsed.parameters.digest()||parsed.update.update_steps!=1||
        parsed.validation.parent_checkpoint_id!=parent_id||parsed.validation.parent_manifest_digest!=parent.integrity_sha256||
        parsed.validation.candidate_checkpoint_id!=candidate_id||
        parsed.validation.readout_parameter_digest!=parsed.parameters.digest()||
        parsed.validation.training_batch_digest!=parsed.update.training_batch_digest||
       parsed.parameters.update_steps_applied!=parsed.update.update_steps)
        throw std::invalid_argument("candidate readout envelope is not bound to the verified frozen parent");
    CandidateCheckpointReceipt result{parent_id,candidate_id,parent.integrity_sha256,
        candidate.integrity_sha256,neural_digest,parsed.parameters.digest(),parsed.validation.digest(),parsed.update.update_steps};
    result.validate();
    if(receipt)*receipt=result;
    if(validation)*validation=parsed.validation;
    TaskOutputReadout restored(parsed.parameters);
    restored.validation_passes_applied_=1;
    return restored;
}
std::string ReadoutCandidateCheckpoint::rollback_to_parent(
    const ana::runtime::DevelopmentalCheckpointStore& store,const std::string& parent_id,
    const std::string& candidate_id) {
    (void)restore(store,parent_id,candidate_id,nullptr);
    const auto parent=store.load_manifest(parent_id); store.verify(parent);
    return parent.checkpoint_id;
}

} // namespace ana::learning
