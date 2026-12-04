#include "ana_history.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
namespace {void req(bool b,const char*m){if(!b)throw std::runtime_error(m);}bool eq(double a,double b){return std::fabs(a-b)<1e-14*(1+std::fabs(a)+std::fabs(b));}}
int main(){try{
 const auto root=std::filesystem::temp_directory_path()/"ana-wp16-snapshot-test";std::filesystem::remove_all(root);
 ana::Config c{2,2,0.01,0.2,ana::Mode::NegativeFeedback};ana::Kernel k{{0.5,2.0},{0.3,0.2}};ana::State s{{0.2,-0.1},{0.01,0.02,-0.03,0.04},12.5};
 ana::temporal::Snapshot snap{c,k,s};ana::history::SnapshotIdentity id{"snap-1","stream-1","experience-1",7,"cycle-7",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"};
 ana::history::SnapshotStore store(root);auto ref=store.put(id,snap);store.verify(ref);auto got=store.read(ref);
 req(got.config.dimension==2&&got.config.channels==2&&got.config.mode==ana::Mode::NegativeFeedback,"config round trip");
 req(eq(got.config.dt,c.dt)&&eq(got.config.leak,c.leak)&&eq(got.kernel.gamma[1],k.gamma[1])&&eq(got.kernel.weights[0],k.weights[0]),"kernel/config values");
 req(eq(got.state.time,s.time)&&got.state.u==s.u&&got.state.chi==s.chi,"state round trip");
 auto same=store.put(id,snap);req(same.digest_sha256==ref.digest_sha256,"idempotent content-addressed put");
 auto bad=ref;bad.encounter_sequence++;bool rejected=false;try{(void)store.read(bad);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"reference identity mismatch rejected");
 auto changed=snap;changed.state.time+=1.0;rejected=false;try{(void)store.put(id,changed);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"snapshot ID cannot be rebound to different content");
 auto unsafe=ref;unsafe.digest_sha256="../../etc/passwd";rejected=false;try{(void)store.read(unsafe);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unsafe digest path rejected");
 auto invalid_mode=snap;invalid_mode.config.mode=static_cast<ana::Mode>(99);rejected=false;try{(void)store.put({"snap-invalid","stream-1","experience-1",8,"cycle-8",ana::history::CapturePoint::AfterCycle,"commit-abc","config-fp"},invalid_mode);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unknown SOE mode rejected");
 ana::history::HistoryPayloadStore payload_store(root/"opaque");
 const std::string trace_payload="{\\"cycle_id\\":\\"cycle-6\\",\\"trace\\":[0.25,-0.5],\\"seed\\":77}";
 auto trace=payload_store.put(ana::history::RecordKind::SoeCycleTrace,"trace-6","stream-1","experience-1",6,2,"cycle-6","ANA_WP16_DEFAULT",trace_payload);
 req(payload_store.read(trace)==trace_payload,"exact trace payload round trip");
 const std::string event_payload="{\\"event_id\\":\\"event-9\\",\\"event_type\\":\\"PREDICTION_COMMITTED\\"}";
 auto future=payload_store.put(ana::history::RecordKind::ExperienceEvent,"event-9","stream-1","experience-1",9,1,"","ANA_WP16_DEFAULT",event_payload);
 req(payload_store.read(future)==event_payload,"exact experience event payload round trip");
 bool payload_rebind_rejected=false;try{(void)payload_store.put(ana::history::RecordKind::SoeCycleTrace,"trace-6","stream-1","experience-1",6,2,"cycle-6","ANA_WP16_DEFAULT",trace_payload+" ");}catch(const std::invalid_argument&){payload_rebind_rejected=true;}req(payload_rebind_rejected,"opaque record ID cannot be rebound");
 ana::history::HistoryIndex index;index.add(ana::history::reference_for_snapshot(ref));index.add(trace);index.add(future);
 index.tombstone("trace-6","retention-test");
 ana::history::RetrievalRequest request;request.request_id="request-1";request.stream_id="stream-1";request.current_experience_id="experience-current";request.current_sequence=8;request.first_sequence=6;request.last_sequence=8;request.query_identity="query-fingerprint";request.allowed_kinds={ana::history::RecordKind::SoeStateSnapshot,ana::history::RecordKind::SoeCycleTrace};request.access_policy_id="ANA_WP16_DEFAULT";request.retrieval_policy_id="bounded-sequence-v1";request.max_candidates=10;request.max_reference_bytes=10000;request.max_work_units=100;
 auto receipt=index.retrieve(request);receipt.verify();req(receipt.selected.size()==1&&receipt.selected[0].record_id=="snap-1","bounded retrieval selected exact snapshot");
 req(receipt.excluded.size()==2,"tombstone and future encounter exclusions recorded");
 req(receipt.gaps.size()==1&&receipt.gaps[0].first_sequence==8&&receipt.gaps[0].last_sequence==8,"missing encounter sequence recorded as gap");
 auto receipt_again=index.retrieve(request);req(receipt.digest_sha256==receipt_again.digest_sha256,"retrieval receipt is deterministic");
 auto manifest=index.make_tail_manifest("tail-1",request,receipt);manifest.verify();req(manifest.members.size()==1&&manifest.gaps.size()==1,"exact-tail manifest preserves members and gaps");
 auto corrupt_receipt=receipt;corrupt_receipt.bytes_inspected++;rejected=false;try{corrupt_receipt.verify();}catch(const std::invalid_argument&){rejected=true;}req(rejected,"receipt tampering rejected");
 auto corrupt_manifest=manifest;corrupt_manifest.last_sequence++;rejected=false;try{corrupt_manifest.verify();}catch(const std::invalid_argument&){rejected=true;}req(rejected,"tail manifest tampering rejected");
 auto no_budget=request;no_budget.max_work_units=0;rejected=false;try{(void)index.retrieve(no_budget);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"unbounded retrieval request rejected");
 auto path=root/"objects"/(ref.digest_sha256+".snap");{std::ofstream out(path,std::ios::binary|std::ios::app);out.put('x');}
 rejected=false;try{store.verify(ref);}catch(const std::invalid_argument&){rejected=true;}req(rejected,"corruption rejected");
 req(store.stored_payload_bytes()>0,"storage accounting");
 std::filesystem::remove_all(root);std::cout<<"WP-16 exact snapshot store tests passed\n";return 0;
}catch(const std::exception&e){std::cerr<<e.what()<<'\n';return 1;}}
