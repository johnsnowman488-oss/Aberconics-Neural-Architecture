#include "ana_neural.hpp"
#include "ana_portable.hpp"
#include "ana_protocol.hpp"
#include "ana_relational.hpp"
#include "ana_task_generators.hpp"
#include "ana_temporal.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <sys/resource.h>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;
using Ns = std::uint64_t;
Ns elapsed(Clock::time_point a, Clock::time_point b) {
    return static_cast<Ns>(std::chrono::duration_cast<std::chrono::nanoseconds>(b-a).count());
}
double percentile(std::vector<Ns> values, double p) {
    if (values.empty()) return 0.0;
    std::sort(values.begin(), values.end());
    const auto i=static_cast<std::size_t>(std::ceil(p*static_cast<double>(values.size())))-1;
    return static_cast<double>(values[std::min(i,values.size()-1)]);
}
std::uint64_t peak_rss_bytes() {
    rusage r{};
    if (getrusage(RUSAGE_SELF,&r)!=0) return 0;
    return static_cast<std::uint64_t>(r.ru_maxrss)*1024u;
}
std::string object_value(const ana::world::ObjectValue& v) {
    if (const auto* e=std::get_if<ana::world::EntityReference>(&v)) return e->entity_id;
    return std::get<ana::world::TypedLiteral>(v).lexical_value;
}
ana::task::generators::GeneratedTask generate(const std::string& family, std::uint64_t seed) {
    using namespace ana::task::generators;
    if(family=="f1_relational") return make_f1_relational(seed,"resource-world-"+std::to_string(seed));
    if(family=="f2_temporal") return make_f2_temporal(seed,"resource-world-"+std::to_string(seed));
    if(family=="f3_revision") return make_f3_revision(seed,"resource-world-"+std::to_string(seed));
    if(family=="f4_combined") return make_f4_combined(seed,"resource-world-"+std::to_string(seed));
    throw std::invalid_argument("unknown task family");
}
ana::neural::SemanticAwareResidualMlp make_neural() {
    ana::neural::SemanticAwareResidualMlpParameters p;
    p.numeric.input_dim=8; p.numeric.hidden_dim=8; p.numeric.output_dim=8;
    p.numeric.w1.assign(64,0.01); p.numeric.b1.assign(8,0.0);
    p.numeric.w2.assign(64,0.01); p.numeric.b2.assign(8,0.0);
    p.numeric.residual_projection.assign(64,0.01); p.numeric.version="ana-0.6-resource-fixed-neural-v1";
    p.semantic_dim=16; p.semantic_version="ana-0.6-resource-semantic-v1";
    p.semantic_w1.assign(128,0.01); p.semantic_residual_projection.assign(128,0.01);
    return ana::neural::SemanticAwareResidualMlp(std::move(p));
}
void append_csv(const std::string& path,const std::string& row) {
    std::ofstream out(path,std::ios::binary|std::ios::app);
    if(!out) throw std::runtime_error("cannot open resource output");
    out<<row<<'\n';
}
}
int main(int argc,char**argv) {
    try {
        if(argc!=5) {
            std::cerr<<"usage: ana_resource_campaign <family> <condition> <scale:small|full> <output.csv>\n";
            return 2;
        }
        const std::string family=argv[1],condition_id=argv[2],scale=argv[3],path=argv[4];
        if(scale!="small"&&scale!="full") throw std::invalid_argument("scale must be small or full");
        const auto registry=ana::protocol::ConditionRegistry::ana06_defaults();
        const auto& condition=registry.at(condition_id);
        const auto app=condition.applicability.at(family);
        if(app.rfind("not_applicable:",0)==0) {
            append_csv(path,"family,condition,scale,status,reason,repeat_count,examples,soe_dimension,soe_channels,sequence_steps,relation_facts,path_depth,branching,revision_depth,retrieval_every_n,temporal_horizon_seconds,concurrent_query_workers,concurrent_query_total_ns,generation_p50_ns,setup_p50_ns,soe_update_p50_ns,relational_query_p50_ns,neural_inference_p50_ns,evaluation_p50_ns,serialization_p50_ns,full_cycle_p50_ns,full_cycle_p95_ns,throughput_examples_s,peak_rss_process_bytes,persistent_state_bytes,artifact_bytes");
            append_csv(path,family+","+condition_id+","+scale+",not_applicable,"+app.substr(15)+",0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0");
            return 0;
        }
        const std::size_t repeats=scale=="small"?12:100;
        const std::size_t fact_count=scale=="small"?100:1000;
        const std::size_t dimension=scale=="small"?8:32;
        const std::size_t channels=scale=="small"?2:8;
        const std::size_t revision_depth=scale=="small"?1:8;
        const std::size_t query_workers=scale=="small"?1:4;
        const double time_step=scale=="small"?0.001:0.01;
        auto task=generate(family,71);
        std::vector<Ns> generation,setup,soe,relational,neural,evaluation,serialization,cycle;
        std::size_t persistent_bytes=0,artifact_bytes=0;
        for(std::size_t i=0;i<repeats;++i) {
            const auto gen_start=Clock::now();
            auto generated=generate(family,71+i); (void)generated;
            const auto gen_stop=Clock::now();
            generation.push_back(elapsed(gen_start,gen_stop));
        }

        const auto setup_start=Clock::now();
        ana::Config cfg{dimension,channels,time_step,0.2,ana::Mode::InputDriven};
        ana::Kernel kernel;
        for(std::size_t c=0;c<channels;++c){kernel.gamma.push_back(0.5+0.5*c);kernel.weights.push_back(0.1);}
        ana::State initial;initial.u.assign(dimension,0.0);initial.chi.assign(dimension*channels,0.0);
        ana::temporal::SoeTemporalAdapter memory(cfg,kernel,initial);
        const std::size_t path_depth=scale=="small"?2:6;
        const std::size_t branching=scale=="small"?2:8;
        ana::relational::RelationSchema relation_schema;
        for(std::size_t d=0;d+1<path_depth;++d)
            relation_schema.compositions[{"path_edge_"+std::to_string(d),"path_edge_"+std::to_string(d+1)}]="path_edge_"+std::to_string(d+2);
        ana::relational::Store store(relation_schema);
        ana::neural::SemanticAwareResidualMlp processor=make_neural();
        if(condition.components&ana::protocol::bit(ana::protocol::Component::Relational)) {
            for(std::size_t i=0;i<fact_count;++i) {
                const auto id="resource-fact-"+std::to_string(i);
                store.insert({id,"resource-entity-"+std::to_string(i),"resource_predicate",
                              "resource-target-"+std::to_string(i),"resource-evidence-"+std::to_string(i),
                              static_cast<double>(i),static_cast<double>(i),std::nullopt,std::nullopt});
            }
            for(const auto& f:task.source_world.facts()) {
                store.insert({f.id,f.subject_id,f.predicate,object_value(f.object),f.evidence_id,
                              static_cast<double>(f.event_time),static_cast<double>(f.observed_time),
                              f.validity&&f.validity->valid_until?std::optional<double>(static_cast<double>(*f.validity->valid_until)):std::nullopt,
                              f.supersedes});
            }
            for(std::size_t d=0;d<path_depth;++d) {
                const auto subject="path-node-"+std::to_string(d);
                const auto target="path-node-"+std::to_string(d+1);
                store.insert({"path-fact-"+std::to_string(d),subject,"path_edge_"+std::to_string(d),target,
                              "path-evidence-"+std::to_string(d),static_cast<double>(d),static_cast<double>(d),std::nullopt,std::nullopt});
                for(std::size_t b=1;b<branching;++b)
                    store.insert({"path-distractor-"+std::to_string(d)+"-"+std::to_string(b),subject,
                                  "path_edge_"+std::to_string(d),"branch-"+std::to_string(d)+"-"+std::to_string(b),
                                  "branch-evidence-"+std::to_string(d)+"-"+std::to_string(b),
                                  static_cast<double>(d),static_cast<double>(d),std::nullopt,std::nullopt});
            }
        }
        if(condition.components&ana::protocol::bit(ana::protocol::Component::Relational)) {
            store.insert({"resource-revision-base","revision-subject","revision_predicate","revision-v0",
                          "revision-evidence",0.0,0.0,std::nullopt,std::nullopt});
            for(std::size_t r=0;r<revision_depth;++r)
                store.Revise(r==0?"resource-revision-base":"resource-revision-"+std::to_string(r-1),
                             "revision-v"+std::to_string(r+1),static_cast<double>(r+1),
                             static_cast<double>(r+1),"resource-revision-"+std::to_string(r));
        }
        const auto setup_stop=Clock::now();
        setup.push_back(elapsed(setup_start,setup_stop));
        persistent_bytes=memory.state().u.size()*sizeof(double)+memory.state().chi.size()*sizeof(double);
        persistent_bytes+=464u*sizeof(double)+processor.parameter_version().size();
        const auto stats=store.Inspect();
        persistent_bytes+=stats.fact_count*sizeof(ana::relational::RelationFact);
        for(const auto& f:store.facts()) persistent_bytes+=f.id.size()+f.subject.size()+f.predicate.size()+f.object.size()+f.source_evidence_id.size();

        std::vector<double> forcing(dimension,0.01);
        ana::neural::NeuralInput input;input.values.assign(8,0.1);input.available.assign(8,1);
        input.semantic_projection.values.assign(16,0.01);
        input.semantic_projection.version="ana-semantic-feature-hash-v1";
        ana::protocol::IndependentEvaluator evaluator;
        ana::protocol::PredictionRecord prediction;
        prediction.instance_id=task.instance.id;prediction.world_id=task.source_world.id();
        prediction.status=task.ground_truth.status;prediction.answers=task.ground_truth.required_answers;
        if(!task.ground_truth.acceptable_witness_sets.empty()) prediction.witness_ids=task.ground_truth.acceptable_witness_sets.front();
        ana::protocol::EvaluationRecord evaluated;
        const auto task_json=ana::portable::export_task_instance(task.instance);
        const auto truth_json=ana::portable::export_ground_truth(task.ground_truth);
        artifact_bytes=task_json.size()+truth_json.size();

        for(std::size_t i=0;i<repeats;++i) {
            auto a=Clock::now(); if(condition.components&ana::protocol::bit(ana::protocol::Component::Temporal)) memory.advance(forcing); auto b=Clock::now();
            if(condition.components&ana::protocol::bit(ana::protocol::Component::Temporal)) soe.push_back(elapsed(a,b));
            a=Clock::now();
            if(condition.components&ana::protocol::bit(ana::protocol::Component::Relational)) {
                ana::relational::RetrievalQuery q;q.predicate="resource_predicate";(void)store.Retrieve(q);
                if(revision_depth>0) (void)store.Trace("resource-revision-"+std::to_string(revision_depth-1));
                if(path_depth>1) (void)store.Compose("path-fact-0","path-fact-1");
            }
            b=Clock::now(); if(condition.components&ana::protocol::bit(ana::protocol::Component::Relational)) relational.push_back(elapsed(a,b));
            a=Clock::now(); if(condition.components&ana::protocol::bit(ana::protocol::Component::Neural)) (void)processor.process(input); b=Clock::now();
            if(condition.components&ana::protocol::bit(ana::protocol::Component::Neural)) neural.push_back(elapsed(a,b));
            a=Clock::now(); evaluated=evaluator.evaluate(prediction,task.instance,task.ground_truth); b=Clock::now(); evaluation.push_back(elapsed(a,b));
            a=Clock::now(); const auto serialized=ana::portable::export_task_instance(task.instance)+ana::portable::export_ground_truth(task.ground_truth); b=Clock::now();
            serialization.push_back(elapsed(a,b)); artifact_bytes=serialized.size();
            a=Clock::now();
            if(condition.components&ana::protocol::bit(ana::protocol::Component::Temporal)) memory.advance(forcing);
            if(condition.components&ana::protocol::bit(ana::protocol::Component::Relational)){
                if(i%(scale=="small"?1u:4u)==0){ana::relational::RetrievalQuery q;q.predicate="resource_predicate";(void)store.Retrieve(q);}
                if(path_depth>1) (void)store.Compose("path-fact-0","path-fact-1");
            }
            if(condition.components&ana::protocol::bit(ana::protocol::Component::Neural))(void)processor.process(input);
            (void)evaluator.evaluate(prediction,task.instance,task.ground_truth);
            b=Clock::now();cycle.push_back(elapsed(a,b));
        }
        Ns concurrent_query_ns=0;
        if(condition.components&ana::protocol::bit(ana::protocol::Component::Relational)) {
            const auto concurrent_start=Clock::now();
            std::vector<std::thread> workers;
            for(std::size_t w=0;w<query_workers;++w) workers.emplace_back([&store,repeats] {
                ana::relational::RetrievalQuery q;q.predicate="resource_predicate";
                for(std::size_t i=0;i<repeats;++i) (void)store.Retrieve(q);
            });
            for(auto& worker:workers) worker.join();
            concurrent_query_ns=elapsed(concurrent_start,Clock::now());
        }
        auto p50=[](const std::vector<Ns>&v){return percentile(v,0.50);};
        auto p95=[](const std::vector<Ns>&v){return percentile(v,0.95);};
        const double throughput=cycle.empty()?0.0:1.0e9/p50(cycle);
        std::ofstream out(path,std::ios::binary|std::ios::trunc);
        if(!out) throw std::runtime_error("cannot create resource output");
        out<<"family,condition,scale,status,reason,repeat_count,examples,soe_dimension,soe_channels,sequence_steps,relation_facts,path_depth,branching,revision_depth,retrieval_every_n,temporal_horizon_seconds,concurrent_query_workers,concurrent_query_total_ns,generation_p50_ns,setup_p50_ns,soe_update_p50_ns,relational_query_p50_ns,neural_inference_p50_ns,evaluation_p50_ns,serialization_p50_ns,full_cycle_p50_ns,full_cycle_p95_ns,throughput_examples_s,peak_rss_process_bytes,persistent_state_bytes,artifact_bytes\n";
        out<<family<<','<<condition_id<<','<<scale<<",measured,,"
           <<repeats<<','<<repeats<<','<<dimension<<','<<channels<<','<<repeats<<','
           <<store.Inspect().fact_count<<','<<path_depth<<','<<branching<<','
           <<revision_depth<<','<<(scale=="small"?1:4)<<','<<time_step*repeats<<','<<query_workers<<','<<concurrent_query_ns<<','
           <<p50(generation)<<','<<p50(setup)<<','<<p50(soe)<<','
           <<p50(relational)<<','<<p50(neural)<<','<<p50(evaluation)<<','<<p50(serialization)<<','
           <<p50(cycle)<<','<<p95(cycle)<<','<<std::setprecision(12)<<throughput<<','
           <<peak_rss_bytes()<<','<<persistent_bytes<<','<<artifact_bytes<<'\n';
        if(!out) throw std::runtime_error("failed writing resource report");
        return 0;
    } catch(const std::exception& e) {
        std::cerr<<"resource campaign failed: "<<e.what()<<'\n';
        return 1;
    }
}
