#include "ana_relational.hpp"
#include <cassert>
#include <stdexcept>
using namespace ana::relational;
int main() {
    RelationSchema schema;
    schema.compositions[{"parent","located_in"}]="ancestor_location";
    Store store(schema);
    store.insert({"f1","alice","parent","bob","src-a",1.0,1.1,std::nullopt,std::nullopt});
    store.insert({"f2","bob","located_in","accra","src-b",1.2,1.3,5.0,std::nullopt});
    assert(store.Resolve("alice") && !store.Resolve("nobody"));
    auto composed=store.Compose("f1","f2");
    assert(composed && composed->subject=="alice" && composed->object=="accra");
    RetrievalQuery q; q.subject="bob"; q.as_of=4.0;
    assert(store.Retrieve(q).size()==1);
    q.as_of=5.0; assert(store.Retrieve(q).empty());
    auto revised=store.Revise("f1","carol",2.0,2.1,"f3");
    assert(revised.supersedes && *revised.supersedes=="f1");
    auto trace=store.Trace("f3");
    assert(trace.ancestors.size()==1 && trace.ancestors[0]=="f1");
    q={}; q.subject="alice"; q.as_of=3.0;
    auto active=store.Retrieve(q);
    assert(active.size()==1 && active[0].id=="f3");
    store.Activate("f3",false);
    assert(store.Retrieve(q).empty());
    auto stats=store.Inspect(); assert(stats.fact_count==3 && stats.revision_count==1);
    bool rejected=false;
    try { store.insert({"f3","x","r","y","s",0,0,std::nullopt,std::nullopt}); }
    catch(const std::invalid_argument&) { rejected=true; }
    assert(rejected);
    return 0;
}
