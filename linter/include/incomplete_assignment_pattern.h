#pragma once
#include "ILintRule.h"

// INCOMPLETE_ASSIGNMENT_PATTERN
// "Assignment pattern for struct # is missing association(s) to member(s) #"
//
// Именованный паттерн для структуры не покрывает все поля.
class LintRuleIncompleteAssignmentPattern : public ILintRule {
public:
    void run(const UHDM::design* design) override;
    std::string id() const override { return "INCOMPLETE_ASSIGNMENT_PATTERN"; }

private:
    void check(const UHDM::operation* pat,
               const UHDM::typespec* ts);
};