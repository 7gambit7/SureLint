#pragma once

#include <functional>
#include <string_view>
#include <uhdm/uhdm.h>

// -------------------------------------------------------
// UhdmWalker
//
// Ключевое отличие от предыдущей версии:
//
//   В UHDM (chipsalliance) нет класса assignment_pattern.
//   Паттерн присваивания '{ ... } представлен как
//   UHDM::operation с VpiOpType() == vpiAssignmentPatternOp.
//   Элементы паттерна — это Operands() этой операции,
//   каждый из которых может быть tagged_pattern (именованный)
//   или произвольным выражением (позиционный).
//
//   Колбэк PatternCb получает:
//     • const UHDM::operation*  — сама операция-паттерн
//     • const UHDM::typespec*   — typespec цели (может быть nullptr)
// -------------------------------------------------------
class UhdmWalker {
public:
    using PatternCb = std::function<void(const UHDM::operation*,
                                         const UHDM::typespec*)>;

    void onAssignmentPattern(PatternCb cb) { patternCb_ = std::move(cb); }

    void walk(const UHDM::design* design);

private:
    PatternCb patternCb_;

    // Обход тела модуля/интерфейса/программы/пакета
    void walkModule(const UHDM::module_inst* m);
    void walkPackage(const UHDM::package* p);

    // Рекурсивный обход выражения
    void walkExpr(const UHDM::any* expr, const UHDM::typespec* hint);

    // Обработать одно присваивание: walkExpr(rhs, typespecOf(lhs))
    void walkAssign(const UHDM::any* rhs, const UHDM::any* lhs);

    // Получить typespec из LHS выражения
    static const UHDM::typespec* typespecOf(const UHDM::any* lhs);

    // Разыменовать ref_typespec → actual_typespec.
    // ref_typespec::Actual_typespec() возвращает typespec* напрямую
    // в новых версиях UHDM.
    static const UHDM::typespec* resolve(const UHDM::ref_typespec* ref);
    static const UHDM::typespec* resolveTs(const UHDM::typespec* ts);

    // Обход вложенных элементов паттерна с пробросом hint
    void walkPatternOperands(const UHDM::operation* pat,
                              const UHDM::typespec* hint);
};