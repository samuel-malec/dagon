#pragma once

#include <vector>

#include "../frontend/ast.hpp"

namespace qthu::js2ct::hir {
    // How control can leave a statement. `break` and `continue` count only when they
    // target a loop outside the statement.
    struct exits {
        bool falls_through = true; // runs to its end and on to the next statement
        bool returns = false;
        bool breaks = false;
        bool continues = false;

        bool any() const { return returns || breaks || continues; }
    };

    inline exits find_exits(const ast::stmt &s);

    inline exits find_exits(const std::vector<ast::stmt *> &stmts) {
        exits res{};
        for (const ast::stmt *s: stmts) {
            const exits e = find_exits(*s);
            res.returns |= e.returns;
            res.breaks |= e.breaks;
            res.continues |= e.continues;
            if (!e.falls_through) {
                res.falls_through = false;
                break;
            }
        }
        return res;
    }

    inline std::vector<ast::stmt *> stmt_pointers(const std::vector<ast::stmt_ptr> &stmts) {
        std::vector<ast::stmt *> res;
        for (auto &s: stmts)
            res.push_back(s.get());
        return res;
    }

    inline exits find_exits(const ast::stmt &s) {
        auto loop = [](const ast::stmt &body) { return exits{.returns = find_exits(body).returns}; };

        return std::visit(overloaded{
                              [](const ast::ret &) { return exits{.falls_through = false, .returns = true}; },
                              [](const ast::brk &) { return exits{.falls_through = false, .breaks = true}; },
                              [](const ast::cont &) { return exits{.falls_through = false, .continues = true}; },
                              [](const ast::block &b) { return find_exits(stmt_pointers(b.stmts)); },
                              [](const ast::if_stmt &i) {
                                  const exits t = find_exits(*i.then_branch);
                                  const exits f = i.else_branch ? find_exits(*i.else_branch) : exits{};
                                  return exits{
                                      .falls_through = t.falls_through || f.falls_through,
                                      .returns = t.returns || f.returns,
                                      .breaks = t.breaks || f.breaks,
                                      .continues = t.continues || f.continues,
                                  };
                              },
                              [&](const ast::while_stmt &l) { return loop(*l.body); },
                              [&](const ast::do_while_stmt &l) { return loop(*l.body); },
                              [&](const ast::for_stmt &l) { return loop(*l.body); },
                              [](const ast::var_declaration &) { return exits{}; },
                              [](const ast::fn_declaration &) { return exits{}; },
                              [](const ast::expr_stmt &) { return exits{}; },
                          }, s.data);
    }
}
