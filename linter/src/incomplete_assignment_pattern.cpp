#include "incomplete_assignment_pattern.h"
#include "UHDM_WALKER.h"

#include <set>
#include <sstream>
#include <string>
#include <string_view>

// tagged_pattern::VpiName() — это и есть ключ (имя поля или "default")
static bool isDefault(const UHDM::tagged_pattern* tp) {
    return tp->VpiName() == "default";
}

static bool hasDefaultKey(const UHDM::operation* pat) {
    const auto* ops = pat->Operands();
    if (!ops) return false;
    for (const auto* e : *ops) {
        if (!e || e->UhdmType() != UHDM::uhdmtagged_pattern) continue;
        if (isDefault(static_cast<const UHDM::tagged_pattern*>(e))) return true;
    }
    return false;
}

static bool allNamed(const UHDM::operation* pat) {
    const auto* ops = pat->Operands();
    if (!ops || ops->empty()) return false;
    for (const auto* e : *ops) {
        if (!e || e->UhdmType() != UHDM::uhdmtagged_pattern) return false;
        if (isDefault(static_cast<const UHDM::tagged_pattern*>(e))) return false;
    }
    return true;
}

void LintRuleIncompleteAssignmentPattern::check(
    const UHDM::operation* pat, const UHDM::typespec* ts) {
    if (!ts || ts->UhdmType() != UHDM::uhdmstruct_typespec) return;
    if (hasDefaultKey(pat)) return;
    if (!allNamed(pat)) return;

    const auto* sTs  = static_cast<const UHDM::struct_typespec*>(ts);
    const auto* mems = sTs->Members();
    if (!mems || mems->empty()) return;

    std::set<std::string> expected;
    for (auto* m : *mems)
        if (!m->VpiName().empty())
            expected.insert(std::string(m->VpiName()));

    const auto* ops = pat->Operands();
    if (ops) {
        for (const auto* e : *ops) {
            if (!e || e->UhdmType() != UHDM::uhdmtagged_pattern) continue;
            const auto* tp = static_cast<const UHDM::tagged_pattern*>(e);

            // Имя поля в VpiName() или в Typespec()->Actual_typespec()->VpiName()
            std::string key = std::string(tp->VpiName());
            if (key.empty() && tp->Typespec()) {
                const auto* actual = tp->Typespec()->Actual_typespec();
                if (actual) key = std::string(actual->VpiName());
            }
            if (!key.empty())
                expected.erase(key);
        }
    }

    if (expected.empty()) return;

    std::string structName = std::string(ts->VpiName());
    if (structName.empty()) structName = "<anonymous>";

    std::ostringstream missing;
    bool first = true;
    for (const auto& f : expected) {
        if (!first) missing << ", ";
        missing << f;
        first = false;
    }
    report(pat, "Assignment pattern for struct '" + structName +
           "' is missing member(s): " + missing.str());
}

void LintRuleIncompleteAssignmentPattern::run(const UHDM::design* design) {
    UhdmWalker walker;
    walker.onAssignmentPattern(
        [this](const UHDM::operation* pat, const UHDM::typespec* ts) {
            check(pat, ts);
        });
    walker.walk(design);
}