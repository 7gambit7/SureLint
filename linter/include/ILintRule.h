#pragma once

#include <string>
#include <string_view>
#include <vector>

#include <uhdm/uhdm.h>

// -------------------------------------------------------
// Violation — одна диагностика
// -------------------------------------------------------
struct Violation {
    std::string ruleId;
    std::string message;
    std::string file;
    uint32_t    line   = 0;
    uint32_t    column = 0;
};

// -------------------------------------------------------
// ILintRule — базовый интерфейс для всех UHDM-правил.
//
// Чтобы добавить новое правило:
//   1. Создать LintRuleXxx.h / LintRuleXxx.cpp
//   2. Унаследоваться от ILintRule
//   3. Реализовать run() и id()
//   4. Добавить экземпляр в main.cpp
// -------------------------------------------------------
class ILintRule {
public:
    virtual ~ILintRule() = default;

    virtual void run(const UHDM::design* design) = 0;
    virtual std::string id() const = 0;

    const std::vector<Violation>& violations() const { return violations_; }

protected:
    // VpiFile()/VpiName() в новых версиях UHDM возвращают string_view
    void report(const UHDM::BaseClass* node, const std::string& msg) {
        Violation v;
        v.ruleId  = id();
        v.message = msg;
        if (node) {
            // string_view → string через явное преобразование
            v.file   = std::string(node->VpiFile());
            v.line   = static_cast<uint32_t>(node->VpiLineNo());
            v.column = static_cast<uint32_t>(node->VpiColumnNo());
        }
        violations_.push_back(std::move(v));
    }

    std::vector<Violation> violations_;
};