#include "ana_task_generators.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ana::task::generators {
namespace {
class StableRng {
public:
    explicit StableRng(std::uint64_t seed) : state_(seed) {}
    std::uint64_t next() {
        state_ += 0x9e3779b97f4a7c15ull;
        std::uint64_t z = state_;
        z = (z ^ (z >> 30u)) * 0xbf58476d1ce4e5b9ull;
        z = (z ^ (z >> 27u)) * 0x94d049bb133111ebull;
        return z ^ (z >> 31u);
    }
    std::string token() {
        static const char alphabet[] = "0123456789abcdef";
        const auto value = next();
        std::string out(16, '0');
        for (std::size_t i = 0; i < out.size(); ++i)
            out[i] = alphabet[(value >> (i * 4u)) & 0x0fu];
        return out;
    }
private:
    std::uint64_t state_;
};

world::EvidenceRecord evidence(const std::string& id, const std::string& text) {
    return {id, "source-" + id, "synthetic-generator", text, "generator-visible-v1"};
}

TaskInstance task_for(const world::SyntheticWorld& w, const std::string& id,
                      TaskFamily family, const std::string& query_type,
                      const std::string& query_text,
                      std::optional<world::LogicalTime> query_time,
                      std::uint32_t depth) {
    TaskInstance task;
    task.id = id;
    task.world_id = w.id();
    task.spec = TaskSpec{id, 1, family, AnswerPolicy::OpenWorld, query_type,
                         query_text, query_time, depth, "generator-visible-v1"};
    for (const auto& item : w.evidence()) task.permitted_evidence_ids.push_back(item.id);
    task.permitted_input = make_evidence_packet(w, task.permitted_evidence_ids);
    return task;
}

GroundTruth truth_for(const TaskInstance& task, const std::string& slot,
                      const std::string& answer,
                      const std::vector<std::string>& witnesses,
                      const std::string& rationale) {
    GroundTruth truth;
    truth.task_instance_id = task.id;
    truth.status = AnswerStatus::Resolved;
    truth.required_answers.push_back({slot, answer});
    truth.acceptable_witness_sets.push_back(witnesses);
    truth.evaluator_rationale = rationale;
    return truth;
}

std::string entity_object(const world::ObjectValue& object) {
    const auto* ref = std::get_if<world::EntityReference>(&object);
    return ref ? ref->entity_id : std::string{};
}
}

GeneratedTask make_f1_relational(std::uint64_t seed, const std::string& world_id) {
    StableRng rng(seed);
    const auto nonce = rng.token();
    world::SyntheticWorld w(world_id, seed, GeneratorVersion);
    const std::string person = "entity-" + nonce + "-a";
    const std::string organisation = "entity-" + nonce + "-b";
    const std::string country = "entity-" + nonce + "-c";
    const std::string ev1 = "evidence-" + nonce + "-a";
    const std::string ev2 = "evidence-" + nonce + "-b";
    const std::string f1 = "fact-" + nonce + "-a";
    const std::string f2 = "fact-" + nonce + "-b";
    w.add_entity({person, "person", std::nullopt});
    w.add_entity({organisation, "organisation", std::nullopt});
    w.add_entity({country, "country", std::nullopt});
    w.add_evidence(evidence(ev1, "person is employed by organisation"));
    w.add_evidence(evidence(ev2, "organisation is located in country"));
    w.add_fact({f1, person, "employed_by", world::EntityReference{organisation},
                ev1, 1, 1, std::nullopt, std::nullopt});
    w.add_fact({f2, organisation, "located_in", world::EntityReference{country},
                ev2, 1, 1, std::nullopt, std::nullopt});
    w.validate();
    auto task = task_for(w, "task-" + nonce, TaskFamily::F1Relational,
                         "two_hop_relation", "Follow employed_by then located_in",
                         std::nullopt, 2);
    auto truth = truth_for(task, "answer_entity", country, {ev1, ev2},
                           "The two typed edges form the unique requested path.");
    task.validate_against(w); truth.validate_against(task, w);
    return GeneratedTask(std::move(w), std::move(task), std::move(truth));
}

GeneratedTask make_f2_temporal(std::uint64_t seed, const std::string& world_id) {
    StableRng rng(seed);
    const auto nonce = rng.token();
    const auto query_time = static_cast<world::LogicalTime>(2 + (rng.next() % 6));
    const auto end_time = query_time + 2;
    world::SyntheticWorld w(world_id, seed, GeneratorVersion);
    const std::string person = "entity-" + nonce + "-a";
    const std::string employer = "entity-" + nonce + "-b";
    const std::string ev = "evidence-" + nonce + "-a";
    w.add_entity({person, "person", std::nullopt});
    w.add_entity({employer, "organisation", std::nullopt});
    w.add_evidence(evidence(ev, "employment assertion with bounded validity"));
    w.add_fact({"fact-" + nonce, person, "employed_by",
                world::EntityReference{employer}, ev, query_time - 1, query_time - 1,
                world::ValidityInterval{query_time - 1, end_time}, std::nullopt});
    w.validate();
    auto task = task_for(w, "task-" + nonce, TaskFamily::F2Temporal,
                         "relation_at_time", "Resolve employed_by at query time",
                         query_time, 1);
    auto truth = truth_for(task, "answer_entity", employer, {ev},
                           "The fact validity interval contains the query tick.");
    task.validate_against(w); truth.validate_against(task, w);
    return GeneratedTask(std::move(w), std::move(task), std::move(truth));
}

GeneratedTask make_f3_revision(std::uint64_t seed, const std::string& world_id) {
    StableRng rng(seed);
    const auto nonce = rng.token();
    world::SyntheticWorld w(world_id, seed, GeneratorVersion);
    const std::string subject = "entity-" + nonce + "-a";
    const std::string old_value = "entity-" + nonce + "-b";
    const std::string new_value = "entity-" + nonce + "-c";
    const std::string ev_old = "evidence-" + nonce + "-a";
    const std::string ev_new = "evidence-" + nonce + "-b";
    const std::string ev_revision = "evidence-" + nonce + "-c";
    const std::string old_fact = "fact-" + nonce + "-a";
    const std::string new_fact = "fact-" + nonce + "-b";
    w.add_entity({subject, "project", std::nullopt});
    w.add_entity({old_value, "person", std::nullopt});
    w.add_entity({new_value, "person", std::nullopt});
    w.add_evidence(evidence(ev_old, "initial assignment observation"));
    w.add_evidence(evidence(ev_new, "replacement assignment observation"));
    w.add_evidence(evidence(ev_revision, "formal correction record"));
    w.add_fact({old_fact, subject, "managed_by", world::EntityReference{old_value},
                ev_old, 1, 1, std::nullopt, std::nullopt});
    w.add_fact({new_fact, subject, "managed_by", world::EntityReference{new_value},
                ev_new, 2, 2, std::nullopt, old_fact});
    w.add_revision({"revision-" + nonce, world::RevisionTargetKind::Fact, old_fact,
                    world::RevisionOperation::Correct, 3, 2, ev_revision, new_fact});
    w.validate();
    auto task = task_for(w, "task-" + nonce, TaskFamily::F3Revision,
                         "current_after_revision", "Resolve managed_by after correction",
                         std::nullopt, 1);
    auto truth = truth_for(task, "answer_entity", new_value, {ev_new, ev_revision},
                           "The correction revision links the original claim to its replacement.");
    task.validate_against(w); truth.validate_against(task, w);
    return GeneratedTask(std::move(w), std::move(task), std::move(truth));
}

std::string oracle_f1_two_hop(const world::SyntheticWorld& w, const std::string& subject,
                              const std::string& first, const std::string& second) {
    std::vector<std::string> answers;
    for (const auto& a : w.facts()) {
        if (a.subject_id != subject || a.predicate != first) continue;
        const auto middle = entity_object(a.object);
        if (middle.empty()) continue;
        for (const auto& b : w.facts())
            if (b.subject_id == middle && b.predicate == second) {
                const auto answer = entity_object(b.object);
                if (!answer.empty()) answers.push_back(answer);
            }
    }
    std::sort(answers.begin(), answers.end());
    answers.erase(std::unique(answers.begin(), answers.end()), answers.end());
    return answers.size() == 1 ? answers.front() : std::string{};
}

std::string oracle_f2_at_time(const world::SyntheticWorld& w, const std::string& subject,
                              const std::string& predicate, world::LogicalTime time) {
    std::vector<std::string> answers;
    for (const auto& fact : w.facts()) {
        if (fact.subject_id != subject || fact.predicate != predicate) continue;
        if (fact.validity && !fact.validity->contains(time)) continue;
        const auto answer = entity_object(fact.object);
        if (!answer.empty()) answers.push_back(answer);
    }
    std::sort(answers.begin(), answers.end());
    answers.erase(std::unique(answers.begin(), answers.end()), answers.end());
    return answers.size() == 1 ? answers.front() : std::string{};
}

std::string oracle_f3_current_value(const world::SyntheticWorld& w, const std::string& subject,
                                    const std::string& predicate) {
    std::vector<const world::FactRecord*> candidates;
    for (const auto& fact : w.facts())
        if (fact.subject_id == subject && fact.predicate == predicate) candidates.push_back(&fact);
    std::vector<std::string> revised_targets;
    for (const auto& revision : w.revisions()) {
        if (revision.target_kind != world::RevisionTargetKind::Fact || !revision.replacement_id) continue;
        if (revision.operation != world::RevisionOperation::Replace &&
            revision.operation != world::RevisionOperation::Correct) continue;
        const auto replacement = std::find_if(candidates.begin(), candidates.end(),
            [&](const world::FactRecord* item) { return item->id == *revision.replacement_id; });
        if (replacement != candidates.end() && (*replacement)->supersedes &&
            *(*replacement)->supersedes == revision.target_id)
            revised_targets.push_back(revision.target_id);
    }
    std::vector<std::string> values;
    for (const auto* fact : candidates)
        if (std::find(revised_targets.begin(), revised_targets.end(), fact->id) == revised_targets.end())
            values.push_back(entity_object(fact->object));
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
    return values.size() == 1 ? values.front() : std::string{};
}

} // namespace ana::task::generators
