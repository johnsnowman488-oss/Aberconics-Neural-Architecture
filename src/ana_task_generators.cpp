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
                      std::uint32_t depth,
                      AnswerPolicy policy = AnswerPolicy::OpenWorld) {
    TaskInstance task;
    task.id = id;
    task.world_id = w.id();
    task.spec = TaskSpec{id, 1, family, policy, query_type,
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

GeneratedTask make_f3_revision(std::uint64_t seed, const std::string& world_id,
                               world::RevisionOperation scenario) {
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
    w.add_fact({old_fact, subject, "managed_by", world::EntityReference{old_value},
                ev_old, 1, 1, std::nullopt, std::nullopt});
    std::string answer;
    std::vector<std::string> witnesses;
    AnswerPolicy policy = AnswerPolicy::OpenWorld;
    std::string rationale;
    if (scenario == world::RevisionOperation::Replace || scenario == world::RevisionOperation::Correct) {
        w.add_evidence(evidence(ev_new, "replacement assignment observation"));
        w.add_evidence(evidence(ev_revision, "formal replacement/correction record"));
        w.add_fact({new_fact, subject, "managed_by", world::EntityReference{new_value},
                    ev_new, 2, 2, std::nullopt, old_fact});
        w.add_revision({"revision-" + nonce, world::RevisionTargetKind::Fact, old_fact,
                        scenario, 3, 2, ev_revision, new_fact});
        answer = new_value;
        witnesses = {ev_new, ev_revision};
        rationale = "The explicit replacement/correction revision links the original claim to its successor.";
    } else if (scenario == world::RevisionOperation::Retract) {
        w.add_evidence(evidence(ev_revision, "formal retraction record"));
        w.add_revision({"revision-" + nonce, world::RevisionTargetKind::Fact, old_fact,
                        scenario, 3, 1, ev_revision, std::nullopt});
        policy = AnswerPolicy::ClosedWorld;
        rationale = "The only assignment is explicitly retracted under a complete evidence policy.";
    } else if (scenario == world::RevisionOperation::Reinstate) {
        const auto ev_reinstate = "evidence-" + nonce + "-d";
        w.add_evidence(evidence(ev_revision, "formal retraction record"));
        w.add_evidence(evidence(ev_reinstate, "formal reinstatement record"));
        w.add_revision({"revision-retract-" + nonce, world::RevisionTargetKind::Fact, old_fact,
                        world::RevisionOperation::Retract, 3, 1, ev_revision, std::nullopt});
        w.add_revision({"revision-reinstate-" + nonce, world::RevisionTargetKind::Fact, old_fact,
                        world::RevisionOperation::Reinstate, 4, 1, ev_reinstate, std::nullopt});
        answer = old_value;
        witnesses = {ev_old, ev_reinstate};
        rationale = "The later reinstatement restores the original assignment after its retraction.";
    } else {
        throw std::invalid_argument("unsupported F3 revision scenario");
    }
    w.validate();
    auto task = task_for(w, "task-" + nonce, TaskFamily::F3Revision,
                         "current_after_revision", "Resolve managed_by after revision history",
                         std::nullopt, 1, policy);
    GroundTruth truth;
    truth.task_instance_id = task.id;
    truth.evaluator_rationale = rationale;
    if (scenario == world::RevisionOperation::Retract) {
        truth.status = AnswerStatus::NoMatch;
    } else {
        truth = truth_for(task, "answer_entity", answer, witnesses, rationale);
    }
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
    std::vector<std::string> active;
    for (const auto* fact : candidates) active.push_back(fact->id);
    for (const auto& revision : w.revisions()) {
        if (revision.target_kind != world::RevisionTargetKind::Fact) continue;
        if (revision.operation == world::RevisionOperation::Replace ||
            revision.operation == world::RevisionOperation::Correct) {
            active.erase(std::remove(active.begin(), active.end(), revision.target_id), active.end());
            if (revision.replacement_id &&
                std::find_if(candidates.begin(), candidates.end(), [&](const world::FactRecord* f) {
                    return f->id == *revision.replacement_id && f->supersedes &&
                           *f->supersedes == revision.target_id;
                }) != candidates.end())
                active.push_back(*revision.replacement_id);
        } else if (revision.operation == world::RevisionOperation::Retract) {
            active.erase(std::remove(active.begin(), active.end(), revision.target_id), active.end());
        } else if (revision.operation == world::RevisionOperation::Reinstate) {
            if (std::find(active.begin(), active.end(), revision.target_id) == active.end())
                active.push_back(revision.target_id);
        }
    }
    std::vector<std::string> values;
    for (const auto& id : active) {
        const auto found = std::find_if(candidates.begin(), candidates.end(),
            [&](const world::FactRecord* fact) { return fact->id == id; });
        if (found != candidates.end()) values.push_back(entity_object((*found)->object));
    }
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
    return values.size() == 1 ? values.front() : std::string{};
}

} // namespace ana::task::generators

namespace ana::task::generators {

GeneratedTask make_f4_combined(std::uint64_t seed, const std::string& world_id) {
    StableRng rng(seed);
    const auto nonce = rng.token();
    world::SyntheticWorld w(world_id, seed, GeneratorVersion);
    const std::string person = "entity-" + nonce + "-person";
    const std::string employer = "entity-" + nonce + "-employer";
    const std::string former_owner = "entity-" + nonce + "-former-owner";
    const std::string project = "entity-" + nonce + "-project";
    const std::string manager = "entity-" + nonce + "-manager";
    const std::string ev_join = "evidence-" + nonce + "-join";
    const std::string ev_old = "evidence-" + nonce + "-old-owner";
    const std::string ev_new = "evidence-" + nonce + "-new-owner";
    const std::string ev_revision = "evidence-" + nonce + "-correction";
    const std::string ev_manager = "evidence-" + nonce + "-manager";
    const std::string f_join = "fact-" + nonce + "-join";
    const std::string f_old = "fact-" + nonce + "-old-owner";
    const std::string f_new = "fact-" + nonce + "-new-owner";
    const std::string f_manager = "fact-" + nonce + "-manager";
    constexpr world::LogicalTime query_time = 6;

    w.add_entity({person, "person", std::nullopt});
    w.add_entity({employer, "organisation", std::nullopt});
    w.add_entity({former_owner, "organisation", std::nullopt});
    w.add_entity({project, "project", std::nullopt});
    w.add_entity({manager, "person", std::nullopt});

    w.add_evidence(evidence(ev_join, "employment relation effective at the query tick"));
    w.add_evidence(evidence(ev_old, "earlier project ownership assertion"));
    w.add_evidence(evidence(ev_new, "corrected project ownership assertion"));
    w.add_evidence(evidence(ev_revision, "backdated correction of ownership effective time"));
    w.add_evidence(evidence(ev_manager, "project management assertion"));

    w.add_fact({f_join, person, "employed_by", world::EntityReference{employer},
                ev_join, query_time, query_time,
                world::ValidityInterval{query_time, std::nullopt}, std::nullopt});
    w.add_fact({f_old, project, "owned_by", world::EntityReference{former_owner},
                ev_old, 1, 1, world::ValidityInterval{1, std::nullopt}, std::nullopt});
    w.add_fact({f_new, project, "owned_by", world::EntityReference{employer},
                ev_new, 5, 8, world::ValidityInterval{5, std::nullopt}, f_old});
    // The correction makes the successor's effective start tick 5, before the
    // query at tick 6. Revision resolution must therefore precede temporal filtering.
    w.add_revision({"revision-" + nonce, world::RevisionTargetKind::Fact, f_old,
                    world::RevisionOperation::Correct, 9, 5, ev_revision, f_new});
    w.add_fact({f_manager, project, "managed_by", world::EntityReference{manager},
                ev_manager, query_time, query_time,
                world::ValidityInterval{query_time, std::nullopt}, std::nullopt});
    w.validate();

    auto task = task_for(w, "task-" + nonce, TaskFamily::F4Combined,
                         "combined_temporal_relational_revision",
                         "Which project was owned by the person's employer when the person joined, and who managed it then?",
                         query_time, 3);
    std::vector<std::string> witnesses{ev_join, ev_new, ev_revision, ev_manager};
    std::sort(witnesses.begin(), witnesses.end());
    auto truth = truth_for(task, "project_entity", project, witnesses,
                           "Resolve the backdated ownership correction, apply the query-time filter, then compose the employment/ownership/management path.");
    truth.required_answers.push_back({"manager_entity", manager});
    task.validate_against(w);
    truth.validate_against(task, w);
    return GeneratedTask(std::move(w), std::move(task), std::move(truth));
}

GeneratedTask make_f4_structural_transfer(std::uint64_t seed, const std::string& world_id) {
    StableRng rng(seed);
    const auto nonce = rng.token();
    world::SyntheticWorld w(world_id, seed, GeneratorVersion);
    const std::string person = "transfer-person-" + nonce;
    const std::string subsidiary = "transfer-subsidiary-" + nonce;
    const std::string parent = "transfer-parent-" + nonce;
    const std::string former_parent = "transfer-former-parent-" + nonce;
    const std::string project = "transfer-project-" + nonce;
    const std::string manager = "transfer-manager-" + nonce;
    const std::string ev_employment = "transfer-evidence-employment-" + nonce;
    const std::string ev_affiliation = "transfer-evidence-affiliation-" + nonce;
    const std::string ev_decoy_affiliation = "transfer-evidence-decoy-affiliation-" + nonce;
    const std::string ev_old_owner = "transfer-evidence-old-owner-" + nonce;
    const std::string ev_new_owner = "transfer-evidence-new-owner-" + nonce;
    const std::string ev_revision = "transfer-evidence-correction-" + nonce;
    const std::string ev_manager = "transfer-evidence-manager-" + nonce;
    const std::string f_old = "transfer-fact-old-owner-" + nonce;
    const std::string f_new = "transfer-fact-new-owner-" + nonce;
    constexpr world::LogicalTime query_time = 7;

    w.add_entity({person, "person", std::nullopt});
    w.add_entity({subsidiary, "organisation", std::nullopt});
    w.add_entity({parent, "organisation", std::nullopt});
    w.add_entity({former_parent, "organisation", std::nullopt});
    w.add_entity({project, "project", std::nullopt});
    w.add_entity({manager, "person", std::nullopt});

    w.add_evidence(evidence(ev_employment, "person employed by subsidiary at query time"));
    w.add_evidence(evidence(ev_affiliation, "subsidiary is affiliated with parent organisation"));
    w.add_evidence(evidence(ev_decoy_affiliation, "subsidiary has a second apparent parent affiliation"));
    w.add_evidence(evidence(ev_old_owner, "earlier project ownership assertion"));
    w.add_evidence(evidence(ev_new_owner, "corrected project ownership assertion"));
    w.add_evidence(evidence(ev_revision, "formal backdated correction of project ownership"));
    w.add_evidence(evidence(ev_manager, "project management assertion"));

    w.add_fact({"transfer-employment-" + nonce, person, "employed_by",
                world::EntityReference{subsidiary}, ev_employment, query_time, query_time,
                world::ValidityInterval{query_time, std::nullopt}, std::nullopt});
    w.add_fact({"transfer-affiliation-" + nonce, subsidiary, "subsidiary_of",
                world::EntityReference{parent}, ev_affiliation, 2, 2,
                world::ValidityInterval{2, std::nullopt}, std::nullopt});
    // This second path is only disambiguated when revision resolution removes the
    // former-parent ownership before the temporal/relational composition is evaluated.
    w.add_fact({"transfer-decoy-affiliation-" + nonce, subsidiary, "subsidiary_of",
                world::EntityReference{former_parent}, ev_decoy_affiliation, 2, 2,
                world::ValidityInterval{2, std::nullopt}, std::nullopt});
    w.add_fact({f_old, project, "owned_by", world::EntityReference{former_parent},
                ev_old_owner, 1, 1, world::ValidityInterval{1, std::nullopt}, std::nullopt});
    w.add_fact({f_new, project, "owned_by", world::EntityReference{parent},
                ev_new_owner, 6, 9, world::ValidityInterval{6, std::nullopt}, f_old});
    w.add_revision({"transfer-revision-" + nonce, world::RevisionTargetKind::Fact, f_old,
                    world::RevisionOperation::Correct, 10, 6, ev_revision, f_new});
    w.add_fact({"transfer-management-" + nonce, project, "managed_by",
                world::EntityReference{manager}, ev_manager, query_time, query_time,
                world::ValidityInterval{query_time, std::nullopt}, std::nullopt});
    w.validate();

    auto task = task_for(w, "task-transfer-" + nonce, TaskFamily::F4Combined,
                         "four_hop_structural_transfer",
                         "Which project owned by the parent of the person's employer was managed at the query time?",
                         query_time, 4);
    std::vector<std::string> witnesses{ev_employment, ev_affiliation, ev_new_owner,
                                        ev_revision, ev_manager};
    std::sort(witnesses.begin(), witnesses.end());
    auto truth = truth_for(task, "project_entity", project, witnesses,
                           "The held-out motif composes employment through a subsidiary-parent edge, then resolves corrected ownership before temporal filtering and management lookup.");
    truth.required_answers.push_back({"manager_entity", manager});
    task.validate_against(w);
    truth.validate_against(task, w);
    return GeneratedTask(std::move(w), std::move(task), std::move(truth));
}

F4OracleResult oracle_f4_combined(const world::SyntheticWorld& w,
                                  const std::string& person,
                                  world::LogicalTime query_time) {
    // First resolve revision history over canonical facts. Only then apply time filters.
    std::vector<const world::FactRecord*> active;
    for (const auto& fact : w.facts()) active.push_back(&fact);
    for (const auto& revision : w.revisions()) {
        if (revision.target_kind != world::RevisionTargetKind::Fact) continue;
        if (revision.operation == world::RevisionOperation::Replace ||
            revision.operation == world::RevisionOperation::Correct) {
            active.erase(std::remove_if(active.begin(), active.end(), [&](const world::FactRecord* f) {
                return f->id == revision.target_id;
            }), active.end());
            if (revision.replacement_id) {
                const auto replacement = std::find_if(w.facts().begin(), w.facts().end(),
                    [&](const world::FactRecord& f) { return f.id == *revision.replacement_id; });
                if (replacement != w.facts().end()) active.push_back(&*replacement);
            }
        } else if (revision.operation == world::RevisionOperation::Retract) {
            active.erase(std::remove_if(active.begin(), active.end(), [&](const world::FactRecord* f) {
                return f->id == revision.target_id;
            }), active.end());
        } else if (revision.operation == world::RevisionOperation::Reinstate) {
            const auto target = std::find_if(w.facts().begin(), w.facts().end(),
                [&](const world::FactRecord& f) { return f.id == revision.target_id; });
            if (target != w.facts().end() &&
                std::find(active.begin(), active.end(), &*target) == active.end())
                active.push_back(&*target);
        }
    }
    const auto valid_at = [&](const world::FactRecord& fact) {
        return !fact.validity || fact.validity->contains(query_time);
    };
    const auto object_id = [](const world::FactRecord& fact) {
        return entity_object(fact.object);
    };
    F4OracleResult result;
    struct Match { std::string project; std::string manager; std::vector<std::string> witnesses; };
    std::vector<Match> matches;
    for (const auto* employment : active) {
        if (employment->subject_id != person || employment->predicate != "employed_by" ||
            !valid_at(*employment)) continue;
        const auto employer = object_id(*employment);
        if (employer.empty()) continue;
        for (const auto* ownership : active) {
            if (ownership->subject_id.empty() || ownership->predicate != "owned_by" ||
                object_id(*ownership) != employer || !valid_at(*ownership)) continue;
            const auto project = ownership->subject_id;
            for (const auto* management : active) {
                if (management->subject_id != project || management->predicate != "managed_by" ||
                    !valid_at(*management)) continue;
                const auto manager = object_id(*management);
                if (manager.empty()) continue;
                Match match{project, manager,
                    {employment->evidence_id, ownership->evidence_id, management->evidence_id}};
                for (const auto& revision : w.revisions())
                    if (revision.target_kind == world::RevisionTargetKind::Fact &&
                        revision.target_id == ownership->supersedes.value_or(std::string{}) &&
                        revision.replacement_id && *revision.replacement_id == ownership->id)
                        match.witnesses.push_back(revision.evidence_id);
                std::sort(match.witnesses.begin(), match.witnesses.end());
                match.witnesses.erase(std::unique(match.witnesses.begin(), match.witnesses.end()),
                                      match.witnesses.end());
                matches.push_back(std::move(match));
            }
        }
    }
    std::sort(matches.begin(), matches.end(), [](const Match& a, const Match& b) {
        return a.project == b.project ? a.manager < b.manager : a.project < b.project;
    });
    matches.erase(std::unique(matches.begin(), matches.end(), [](const Match& a, const Match& b) {
        return a.project == b.project && a.manager == b.manager;
    }), matches.end());
    if (matches.empty()) {
        result.status = AnswerStatus::InsufficientEvidence;
        return result;
    }
    if (matches.size() > 1) {
        result.status = AnswerStatus::Ambiguous;
        for (const auto& match : matches) {
            result.answers.push_back({"project_entity", match.project});
            result.answers.push_back({"manager_entity", match.manager});
            result.acceptable_witness_sets.push_back(match.witnesses);
        }
        return result;
    }
    result.status = AnswerStatus::Resolved;
    result.answers = {{"project_entity", matches.front().project},
                      {"manager_entity", matches.front().manager}};
    result.acceptable_witness_sets.push_back(matches.front().witnesses);
    return result;
}

F4OracleResult oracle_f4_structural_transfer(const world::SyntheticWorld& w,
                                             const std::string& person,
                                             world::LogicalTime query_time) {
    // Independent reference path for a held-out four-edge motif:
    // employment -> subsidiary_of -> owned_by -> managed_by.
    std::vector<const world::FactRecord*> active;
    for (const auto& fact : w.facts()) active.push_back(&fact);
    for (const auto& revision : w.revisions()) {
        if (revision.target_kind != world::RevisionTargetKind::Fact) continue;
        if (revision.operation == world::RevisionOperation::Replace ||
            revision.operation == world::RevisionOperation::Correct) {
            active.erase(std::remove_if(active.begin(), active.end(), [&](const world::FactRecord* fact) {
                return fact->id == revision.target_id;
            }), active.end());
            if (revision.replacement_id) {
                const auto replacement = std::find_if(w.facts().begin(), w.facts().end(),
                    [&](const world::FactRecord& fact) { return fact.id == *revision.replacement_id; });
                if (replacement != w.facts().end()) active.push_back(&*replacement);
            }
        } else if (revision.operation == world::RevisionOperation::Retract) {
            active.erase(std::remove_if(active.begin(), active.end(), [&](const world::FactRecord* fact) {
                return fact->id == revision.target_id;
            }), active.end());
        } else if (revision.operation == world::RevisionOperation::Reinstate) {
            const auto target = std::find_if(w.facts().begin(), w.facts().end(),
                [&](const world::FactRecord& fact) { return fact.id == revision.target_id; });
            if (target != w.facts().end() &&
                std::find(active.begin(), active.end(), &*target) == active.end())
                active.push_back(&*target);
        }
    }
    const auto object_id = [](const world::FactRecord& fact) {
        const auto* reference = std::get_if<world::EntityReference>(&fact.object);
        return reference ? reference->entity_id : std::string{};
    };
    const auto valid = [&](const world::FactRecord& fact) {
        return !fact.validity || fact.validity->contains(query_time);
    };
    struct Match { std::string project; std::string manager; std::vector<std::string> witnesses; };
    std::vector<Match> matches;
    for (const auto* employment : active) {
        if (employment->subject_id != person || employment->predicate != "employed_by" ||
            !valid(*employment)) continue;
        const auto subsidiary = object_id(*employment);
        if (subsidiary.empty()) continue;
        for (const auto* affiliation : active) {
            if (affiliation->subject_id != subsidiary || affiliation->predicate != "subsidiary_of" ||
                !valid(*affiliation)) continue;
            const auto parent = object_id(*affiliation);
            if (parent.empty()) continue;
            for (const auto* ownership : active) {
                if (ownership->predicate != "owned_by" || object_id(*ownership) != parent ||
                    !valid(*ownership)) continue;
                const auto project = ownership->subject_id;
                for (const auto* management : active) {
                    if (management->subject_id != project || management->predicate != "managed_by" ||
                        !valid(*management)) continue;
                    const auto manager = object_id(*management);
                    if (manager.empty()) continue;
                    Match match{project, manager,
                        {employment->evidence_id, affiliation->evidence_id,
                         ownership->evidence_id, management->evidence_id}};
                    for (const auto& revision : w.revisions())
                        if (revision.target_kind == world::RevisionTargetKind::Fact &&
                            revision.target_id == ownership->supersedes.value_or(std::string{}) &&
                            revision.replacement_id && *revision.replacement_id == ownership->id)
                            match.witnesses.push_back(revision.evidence_id);
                    std::sort(match.witnesses.begin(), match.witnesses.end());
                    match.witnesses.erase(std::unique(match.witnesses.begin(), match.witnesses.end()),
                                          match.witnesses.end());
                    matches.push_back(std::move(match));
                }
            }
        }
    }
    std::sort(matches.begin(), matches.end(), [](const Match& a, const Match& b) {
        return a.project == b.project ? a.manager < b.manager : a.project < b.project;
    });
    matches.erase(std::unique(matches.begin(), matches.end(), [](const Match& a, const Match& b) {
        return a.project == b.project && a.manager == b.manager;
    }), matches.end());
    F4OracleResult result;
    if (matches.empty()) {
        result.status = AnswerStatus::InsufficientEvidence;
        return result;
    }
    if (matches.size() > 1) {
        result.status = AnswerStatus::Ambiguous;
        for (const auto& match : matches) {
            result.answers.push_back({"project_entity", match.project});
            result.answers.push_back({"manager_entity", match.manager});
            result.acceptable_witness_sets.push_back(match.witnesses);
        }
        return result;
    }
    result.status = AnswerStatus::Resolved;
    result.answers = {{"project_entity", matches.front().project},
                      {"manager_entity", matches.front().manager}};
    result.acceptable_witness_sets.push_back(matches.front().witnesses);
    return result;
}

} // namespace ana::task::generators
