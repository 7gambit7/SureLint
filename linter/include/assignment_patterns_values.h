#pragma once
#include "ILintRule.h"

// ASSIGNMENT_PATTERN_VALUES
// "Expecting # value(s), found #"
//
// Позиционный паттерн присваивания содержит не то количество
// элементов, которое ожидает целевой тип (struct/array/vector).
class LintRuleAssignmentPatternValues : public ILintRule {
public:
    void run(const UHDM::design* design) override;
    std::string id() const override { return "ASSIGNMENT_PATTERN_VALUES"; }

private:
    void check(const UHDM::operation* pat,
               const UHDM::typespec* ts);

    // Ожидаемое число элементов для данного typespec.
    // Возвращает -1, если определить невозможно (dynamic и т.п.)
    static int32_t expectedCount(const UHDM::typespec* ts);

    // Паттерн содержит именованные или default-ключи?
    // Такие паттерны этим правилом не проверяются.
    static bool hasKeys(const UHDM::operation* pat);
};