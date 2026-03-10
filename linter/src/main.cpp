#include "assignment_patterns_values.h"
#include "incomplete_assignment_pattern.h"

#include <Surelog/surelog.h>
#include <Surelog/API/Surelog.h>

#include <uhdm/uhdm.h>
#include <uhdm/vpi_uhdm.h>

#include <iostream>
#include <memory>
#include <vector>

static std::vector<std::unique_ptr<ILintRule>> makeRules() {
    std::vector<std::unique_ptr<ILintRule>> rules;
    rules.push_back(std::make_unique<LintRuleAssignmentPatternValues>());
    rules.push_back(std::make_unique<LintRuleIncompleteAssignmentPattern>());
    return rules;
}

static void printViolations(const std::vector<Violation>& vs) {
    for (const auto& v : vs)
        std::cout << v.file << ":" << v.line << ":" << v.column
                  << ": warning [" << v.ruleId << "]: " << v.message << "\n";
}

int main(int argc, const char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: semantic_lint <file.sv> [-nobuiltin ...]\n";
        return 1;
    }

    auto* symTable = new SURELOG::SymbolTable();
    auto* errors   = new SURELOG::ErrorContainer(symTable);
    auto* clp      = new SURELOG::CommandLineParser(errors, symTable, false, false);

    if (!clp->parseCommandLine(argc, argv)) {
        std::cerr << "Command line parse error\n";
        return 1;
    }

    // Правильный API: start_compiler / get_uhdm_design / shutdown_compiler
    SURELOG::scompiler* compiler = SURELOG::start_compiler(clp);

    vpiHandle handle = SURELOG::get_uhdm_design(compiler);
    if (!handle) {
        std::cerr << "No elaborated UHDM design\n";
        SURELOG::shutdown_compiler(compiler);
        delete clp; delete errors; delete symTable;
        return 1;
    }

    const auto* uhdm = static_cast<const UHDM::design*>(
        ((uhdm_handle*)handle)->object);

    auto rules = makeRules();
    int total  = 0;
    for (auto& rule : rules) {
        rule->run(uhdm);
        printViolations(rule->violations());
        total += static_cast<int>(rule->violations().size());
    }
    SURELOG::shutdown_compiler(compiler);
    delete clp; delete errors; delete symTable;
    return total > 0 ? 2 : 0;
}