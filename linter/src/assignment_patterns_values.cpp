#include "assignment_patterns_values.h"
#include "UHDM_WALKER.h"

#include <string>

// -------------------------------------------------------
// Ширина packed-диапазона [hi:lo]
// VpiValue() теперь возвращает string_view формата "INT:42"
// -------------------------------------------------------
static int32_t rangeWidth(const UHDM::range* r) {
    if (!r) return -1;
    auto* L = r->Left_expr();
    auto* R = r->Right_expr();
    if (!L || !R) return -1;
    if (L->UhdmType() != UHDM::uhdmconstant) return -1;
    if (R->UhdmType() != UHDM::uhdmconstant) return -1;

    auto parseVal = [](const UHDM::constant* c) -> int64_t {
        std::string_view sv = c->VpiValue();  // string_view в новом UHDM
        auto pos = sv.find(':');
        if (pos == std::string_view::npos) return 0;
        try { return std::stoll(std::string(sv.substr(pos + 1))); }
        catch (...) { return 0; }
    };

    int64_t hi = parseVal(static_cast<const UHDM::constant*>(L));
    int64_t lo = parseVal(static_cast<const UHDM::constant*>(R));
    if (hi < lo) std::swap(hi, lo);
    return static_cast<int32_t>(hi - lo + 1);
}

// -------------------------------------------------------
// hasKeys — есть ли в паттерне tagged_pattern (именованные/default)
// -------------------------------------------------------
bool LintRuleAssignmentPatternValues::hasKeys(const UHDM::operation* pat) {
    const auto* ops = pat->Operands();
    if (!ops) return false;
    for (const auto* e : *ops)
        if (e && e->UhdmType() == UHDM::uhdmtagged_pattern)
            return true;
    return false;
}

// -------------------------------------------------------
// expectedCount
// -------------------------------------------------------
int32_t LintRuleAssignmentPatternValues::expectedCount(
        const UHDM::typespec* ts) {
    if (!ts) return -1;
    switch (ts->UhdmType()) {
    case UHDM::uhdmstruct_typespec: {
        const auto* s = static_cast<const UHDM::struct_typespec*>(ts);
        const auto* m = s->Members();
        return m ? static_cast<int32_t>(m->size()) : 0;
    }
    case UHDM::uhdmunion_typespec:
        return 1;
    case UHDM::uhdmarray_typespec: {
        const auto* a = static_cast<const UHDM::array_typespec*>(ts);
        const auto* ranges = a->Ranges();
        if (!ranges || ranges->empty()) return -1;
        return rangeWidth((*ranges)[0]);
    }
    case UHDM::uhdmpacked_array_typespec: {
        const auto* pa = static_cast<const UHDM::packed_array_typespec*>(ts);
        const auto* ranges = pa->Ranges();
        if (!ranges || ranges->empty()) return -1;
        return rangeWidth((*ranges)[0]);
    }
    case UHDM::uhdmlogic_typespec: {
        const auto* l = static_cast<const UHDM::logic_typespec*>(ts);
        const auto* ranges = l->Ranges();
        if (!ranges || ranges->empty()) return -1;
        return rangeWidth((*ranges)[0]);
    }
    case UHDM::uhdmbit_typespec: {
        const auto* b = static_cast<const UHDM::bit_typespec*>(ts);
        const auto* ranges = b->Ranges();
        return (ranges && !ranges->empty()) ? rangeWidth((*ranges)[0]) : 1;
    }
    default:
        return -1;
    }
}

// -------------------------------------------------------
// check
// -------------------------------------------------------
void LintRuleAssignmentPatternValues::check(
        const UHDM::operation* pat,
        const UHDM::typespec* ts) {
    if (hasKeys(pat)) return;  // только позиционные
    if (!ts) return;

    int32_t expected = expectedCount(ts);
    if (expected < 0) return;

    const auto* ops = pat->Operands();
    int32_t actual = ops ? static_cast<int32_t>(ops->size()) : 0;

    if (actual != expected) {
        report(pat,
               "Expecting " + std::to_string(expected) +
               " value(s), found " + std::to_string(actual));
    }
}

// -------------------------------------------------------
// run
// -------------------------------------------------------
void LintRuleAssignmentPatternValues::run(const UHDM::design* design) {
    UhdmWalker walker;
    walker.onAssignmentPattern(
        [this](const UHDM::operation* pat, const UHDM::typespec* ts) {
            check(pat, ts);
        });
    walker.walk(design);
}