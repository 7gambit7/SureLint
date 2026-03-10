#include "UHDM_WALKER.h"
#include <uhdm/struct_net.h>


// -------------------------------------------------------
// resolve: ref_typespec → typespec*
// Actual_typespec() возвращает typespec* напрямую ✓
// -------------------------------------------------------
static const UHDM::typespec* resolveRef(const UHDM::ref_typespec* ref) {
    if (!ref) return nullptr;
    return ref->Actual_typespec();
}

// resolveTs: если ts сам является ref_typespec — разыменовать
static const UHDM::typespec* resolveTs(const UHDM::typespec* ts) {
    if (!ts) return nullptr;
    // ref_typespec не наследуется от typespec через static_cast,
    // используем UhdmType для проверки
    if (ts->UhdmType() == UHDM::uhdmref_typespec) {
        // UhdmType совпадает — безопасно использовать reinterpret через any_cast
        // или просто обойти через VpiType
        const auto* ref = reinterpret_cast<const UHDM::ref_typespec*>(ts);
        return resolveRef(ref);
    }
    return ts;
}

// resolveRefTs: принимает ref_typespec*, возвращает typespec*
static const UHDM::typespec* resolveRefTs(const UHDM::ref_typespec* ref) {
    return resolveRef(ref);
}

// -------------------------------------------------------
// typespecOf: извлечь typespec из LHS выражения
// -------------------------------------------------------
const UHDM::typespec* UhdmWalker::typespecOf(const UHDM::any* lhs) {
    if (!lhs) return nullptr;
    switch (lhs->UhdmType()) {
    case UHDM::uhdmref_obj: {
        const auto* ref = static_cast<const UHDM::ref_obj*>(lhs);
        // ref_obj::Typespec() возвращает ref_typespec*
        if (ref->Typespec()) return resolveRefTs(ref->Typespec());
        return nullptr;
    }
    case UHDM::uhdmstruct_net: {
        const auto* sn = static_cast<const UHDM::struct_net*>(lhs);
        if (sn->Typespec()) return resolveRefTs(sn->Typespec());
        return nullptr;
    }
    case UHDM::uhdmhier_path: {
        const auto* hp = static_cast<const UHDM::hier_path*>(lhs);
        if (auto* elems = hp->Path_elems(); elems && !elems->empty())
            return typespecOf(elems->back());
        return nullptr;
    }
    case UHDM::uhdmbit_select:
        return typespecOf(static_cast<const UHDM::bit_select*>(lhs)->VpiParent());
    case UHDM::uhdmpart_select:
        return typespecOf(static_cast<const UHDM::part_select*>(lhs)->VpiParent());
    default:
        return nullptr;
    }
}

// -------------------------------------------------------
// walkPatternOperands
//
// tagged_pattern API (из tagged_pattern.h):
//   VpiName()  → std::string_view  (ключ: имя поля или "default")
//   Pattern()  → any*              (значение)
//   Typespec() → ref_typespec*     (тип, если есть)
// -------------------------------------------------------
void UhdmWalker::walkPatternOperands(const UHDM::operation* pat,
                                      const UHDM::typespec* hint) {
    const auto* operands = pat->Operands();
    if (!operands) return;

    const UHDM::struct_typespec* sTs = nullptr;
    if (hint && hint->UhdmType() == UHDM::uhdmstruct_typespec)
        sTs = static_cast<const UHDM::struct_typespec*>(hint);

    for (size_t i = 0; i < operands->size(); ++i) {
        const auto* e = (*operands)[i];
        if (!e) continue;

        const UHDM::typespec* elemHint = nullptr;

        if (e->UhdmType() == UHDM::uhdmtagged_pattern) {
            const auto* tp = static_cast<const UHDM::tagged_pattern*>(e);
            // VpiName() — это и есть ключ (имя поля или "default")
            std::string_view key = tp->VpiName();
            if (sTs && !key.empty() && key != "default") {
                if (auto* mems = sTs->Members()) {
                    for (auto* m : *mems) {
                        if (m->VpiName() == key && m->Typespec())
                            elemHint = resolveRefTs(m->Typespec());
                    }
                }
            }
            walkExpr(tp->Pattern(), elemHint);
        } else {
            if (sTs) {
                if (auto* mems = sTs->Members();
                    mems && i < mems->size() && (*mems)[i]->Typespec())
                    elemHint = resolveRefTs((*mems)[i]->Typespec());
            }
            walkExpr(e, elemHint);
        }
    }
}

// -------------------------------------------------------
// walkExpr
// -------------------------------------------------------
void UhdmWalker::walkExpr(const UHDM::any* expr, const UHDM::typespec* hint) {
    if (!expr || !patternCb_) return;

    if (expr->UhdmType() == UHDM::uhdmoperation) {
        const auto* op = static_cast<const UHDM::operation*>(expr);
        if (op->VpiOpType() == vpiAssignmentPatternOp) {
            patternCb_(op, hint);
            walkPatternOperands(op, hint);
            return;
        }
        if (auto* ops = op->Operands())
            for (auto* o : *ops) walkExpr(o, nullptr);
        return;
    }
    if (expr->UhdmType() == UHDM::uhdmassignment) {
        const auto* a = static_cast<const UHDM::assignment*>(expr);
        walkExpr(a->Rhs(), typespecOf(a->Lhs()));
        return;
    }
    if (expr->UhdmType() == UHDM::uhdmbegin) {
        const auto* blk = static_cast<const UHDM::begin*>(expr);
        if (auto* stmts = blk->Stmts())
            for (auto* s : *stmts) walkExpr(s, nullptr);
        return;
    }
    if (expr->UhdmType() == UHDM::uhdmif_else) {
        const auto* ife = static_cast<const UHDM::if_else*>(expr);
        walkExpr(ife->VpiStmt(),     nullptr);
        walkExpr(ife->VpiElseStmt(), nullptr);
        return;
    }
    if (expr->UhdmType() == UHDM::uhdmif_stmt) {
        walkExpr(static_cast<const UHDM::if_stmt*>(expr)->VpiStmt(), nullptr);
        return;
    }
    if (expr->UhdmType() == UHDM::uhdmfor_stmt) {
        walkExpr(static_cast<const UHDM::for_stmt*>(expr)->VpiStmt(), nullptr);
        return;
    }
    if (expr->UhdmType() == UHDM::uhdmfunc_call) {
        const auto* fc = static_cast<const UHDM::func_call*>(expr);
        if (auto* args = fc->Tf_call_args())
            for (auto* a : *args) walkExpr(a, nullptr);
        return;
    }
}

// -------------------------------------------------------
// walkModule — обход module_inst
// Cont_assigns() есть (подтверждено из module_inst.h).
// Always/Initial/Functions/Task — ждём вывод grep,
// пока используем безопасные имена из стандарта UHDM.
// -------------------------------------------------------
void UhdmWalker::walkModule(const UHDM::module_inst* m) {
    if (!m) return;

    if (auto* cas = m->Cont_assigns())
        for (auto* ca : *cas)
            if (ca) walkExpr(ca->Rhs(), typespecOf(ca->Lhs()));

    if (auto* vars = m->Variables())
        for (auto* v : *vars)
            if (v && v->Expr())
                walkExpr(v->Expr(),
                         v->Typespec() ? resolveRefTs(v->Typespec()) : nullptr);

    if (auto* params = m->Param_assigns())
        for (auto* pa : *params)
            if (pa) walkExpr(pa->Rhs(), typespecOf(pa->Lhs()));
}

// -------------------------------------------------------
// walkPackage
// -------------------------------------------------------
void UhdmWalker::walkPackage(const UHDM::package* p) {
    if (!p) return;

    if (auto* vars = p->Variables())
        for (auto* v : *vars)
            if (v && v->Expr())
                walkExpr(v->Expr(),
                         v->Typespec() ? resolveRefTs(v->Typespec()) : nullptr);

    if (auto* params = p->Param_assigns())
        for (auto* pa : *params)
            if (pa) walkExpr(pa->Rhs(), typespecOf(pa->Lhs()));
}

// -------------------------------------------------------
// walk
// -------------------------------------------------------
void UhdmWalker::walk(const UHDM::design* design) {
    if (!design) return;

    if (auto* modules = design->TopModules())
        for (auto* m : *modules) walkModule(m);

    if (auto* pkgs = design->AllPackages())
        for (auto* p : *pkgs) walkPackage(p);

    if (auto* ifaces = design->AllInterfaces())
        for (auto* iface : *ifaces) {
            if (!iface) continue;
            if (auto* cas = iface->Cont_assigns())
                for (auto* ca : *cas)
                    if (ca) walkExpr(ca->Rhs(), typespecOf(ca->Lhs()));
            if (auto* vars = iface->Variables())
                for (auto* v : *vars)
                    if (v && v->Expr())
                        walkExpr(v->Expr(),
                                 v->Typespec() ? resolveRefTs(v->Typespec()) : nullptr);
        }

    if (auto* progs = design->AllPrograms())
        for (auto* prog : *progs) {
            if (!prog) continue;
            if (auto* vars = prog->Variables())
                for (auto* v : *vars)
                    if (v && v->Expr())
                        walkExpr(v->Expr(),
                                 v->Typespec() ? resolveRefTs(v->Typespec()) : nullptr);
        }
}