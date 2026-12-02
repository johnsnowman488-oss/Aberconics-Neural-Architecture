#include "ana_relational.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
using namespace ana::relational;
namespace {void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}}
int main(){try{
 RelationSchema schema;schema.compositions[{"parent","located_in"}]="ancestor_location";Store store(schema);
 store.insert({"f1","alice","parent","bob","src-a",1.0,1.1,std::nullopt,std::nullopt});
 store.insert({"f2","bob","located_in","accra","src-b",1.2,1.3,5.0,std::nullopt});
 require(store.Resolve("alice")&&!store.Resolve("nobody"),"entity resolution mismatch");
 auto composed=store.Compose("f1","f2");require(composed&&composed->subject=="alice"&&composed->object=="accra","declared composition mismatch");require(!store.Compose("f2","f1"),"undeclared composition was accepted");
 RetrievalQuery q;q.subject="bob";q.as_of=4.0;require(store.Retrieve(q).size()==1,"valid fact not retrieved");
 q.as_of=5.0;require(store.Retrieve(q).empty(),"half-open validity endpoint must be excluded");
 require(store.Query(q).status==RetrievalStatus::NoResult,"no-result status missing");
 q.subject="bob";q.as_of=4.0;require(store.Query(q).status==RetrievalStatus::Unique,"unique retrieval status missing");
 auto revised=store.Revise("f1","carol",2.0,2.1,"f3");require(revised.supersedes&&*revised.supersedes=="f1","revision lineage missing");
 auto trace=store.Trace("f3");require(trace.ancestors.size()==1&&trace.ancestors[0]=="f1","lineage ancestor trace mismatch");auto original_trace=store.Trace("f1");require(original_trace.descendants.size()==1&&original_trace.descendants[0]=="f3","lineage descendant trace mismatch");
 q={};q.subject="alice";q.as_of=3.0;auto active=store.Retrieve(q);require(active.size()==1&&active[0].id=="f3","latest revision not selected");
 const auto snapshot=store.snapshot();store.Activate("f3",false);
 require(store.Retrieve(q).empty(),"deactivating a revision must not resurrect superseded history");
 store.restore(snapshot);require(store.Retrieve(q).size()==1,"store snapshot failed to restore activation");
 auto stats=store.Inspect();require(stats.fact_count==3&&stats.revision_count==1,"store statistics mismatch");
 RelationSchema conflict_schema;conflict_schema.functional_predicates={"born_in"};Store conflicts(conflict_schema);
 conflicts.insert({"c1","alice","born_in","accra","src-1",1.0,1.0,std::nullopt,std::nullopt});
 conflicts.insert({"c2","alice","born_in","kumasi","src-2",2.0,2.0,std::nullopt,std::nullopt});
 RetrievalQuery conflict_query;conflict_query.subject="alice";conflict_query.predicate="born_in";conflict_query.as_of=3.0;
 auto conflict_result=conflicts.Query(conflict_query);require(conflict_result.status==RetrievalStatus::Conflict&&conflict_result.conflicts.size()==1,"functional-predicate conflict was not explicit");
 require(conflicts.FindContradictions(3.0).size()==1,"contradiction scan mismatch");
 Store ambiguous;ambiguous.insert({"a1","alice","knows","bob","src-a",1,1,std::nullopt,std::nullopt});ambiguous.insert({"a2","alice","works_at","lab","src-b",1,1,std::nullopt,std::nullopt});
 RetrievalQuery ambiguous_query;ambiguous_query.subject="alice";require(ambiguous.Query(ambiguous_query).status==RetrievalStatus::Ambiguous,"ambiguous retrieval status missing");
 bool rejected=false;try{store.insert({"f3","x","r","y","s",0,0,std::nullopt,std::nullopt});}catch(const std::invalid_argument&){rejected=true;}
 require(rejected,"duplicate fact ID was not rejected");
 std::ofstream report("ana_relational_report.csv");require(bool(report),"cannot open relational report");report<<"metric,value\n"<<"fact_count,"<<stats.fact_count<<"\n"<<"revision_count,"<<stats.revision_count<<"\n"<<"unique_status,"<<static_cast<int>(RetrievalStatus::Unique)<<"\n"<<"ambiguous_status,"<<static_cast<int>(RetrievalStatus::Ambiguous)<<"\n"<<"conflict_status,"<<static_cast<int>(conflict_result.status)<<"\n"<<"conflict_pairs,"<<conflict_result.conflicts.size()<<"\n";report.flush();require(bool(report),"relational report write failed");
 std::ofstream fixture("ana_relational_fixture.csv");require(bool(fixture),"cannot open relational fixture");fixture<<"id,subject,predicate,object,evidence,event_time,observed_time,valid_until,supersedes,active\n";
 const auto fixture_snapshot=store.snapshot();
 for(const auto&fact:fixture_snapshot.facts){const auto active_it=fixture_snapshot.activation.find(fact.id);require(active_it!=fixture_snapshot.activation.end(),"fixture activation missing");fixture<<fact.id<<","<<fact.subject<<","<<fact.predicate<<","<<fact.object<<","<<fact.source_evidence_id<<","<<std::setprecision(17)<<fact.event_time<<","<<fact.observed_time<<",";if(fact.valid_until)fixture<<*fact.valid_until;fixture<<",";if(fact.supersedes)fixture<<*fact.supersedes;fixture<<","<<(active_it->second?1:0)<<"\n";}
 fixture.flush();require(bool(fixture),"relational fixture write failed");
 std::cout<<"Relational contracts passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
