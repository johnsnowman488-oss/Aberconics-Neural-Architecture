#include "ana_relational.hpp"
#include <iostream>
#include <stdexcept>
using namespace ana::relational;
namespace {void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}}
int main(){try{
 RelationSchema schema;schema.compositions[{"parent","located_in"}]="ancestor_location";Store store(schema);
 store.insert({"f1","alice","parent","bob","src-a",1.0,1.1,std::nullopt,std::nullopt});
 store.insert({"f2","bob","located_in","accra","src-b",1.2,1.3,5.0,std::nullopt});
 require(store.Resolve("alice")&&!store.Resolve("nobody"),"entity resolution mismatch");
 auto composed=store.Compose("f1","f2");require(composed&&composed->subject=="alice"&&composed->object=="accra","declared composition mismatch");
 RetrievalQuery q;q.subject="bob";q.as_of=4.0;require(store.Retrieve(q).size()==1,"valid fact not retrieved");
 q.as_of=5.0;require(store.Retrieve(q).empty(),"half-open validity endpoint must be excluded");
 auto revised=store.Revise("f1","carol",2.0,2.1,"f3");require(revised.supersedes&&*revised.supersedes=="f1","revision lineage missing");
 auto trace=store.Trace("f3");require(trace.ancestors.size()==1&&trace.ancestors[0]=="f1","lineage trace mismatch");
 q={};q.subject="alice";q.as_of=3.0;auto active=store.Retrieve(q);require(active.size()==1&&active[0].id=="f3","latest revision not selected");
 const auto snapshot=store.snapshot();store.Activate("f3",false);
 require(store.Retrieve(q).empty(),"deactivating a revision must not resurrect superseded history");
 store.restore(snapshot);require(store.Retrieve(q).size()==1,"store snapshot failed to restore activation");
 auto stats=store.Inspect();require(stats.fact_count==3&&stats.revision_count==1,"store statistics mismatch");
 bool rejected=false;try{store.insert({"f3","x","r","y","s",0,0,std::nullopt,std::nullopt});}catch(const std::invalid_argument&){rejected=true;}
 require(rejected,"duplicate fact ID was not rejected");
 std::cout<<"Relational contracts passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
