#pragma once

#include <memory>
#include <optional>
#include <set>
#include <utility>

#include "../../common/error.hpp"
#include "../../common/visit.hpp"
#include "exits.hpp"
#include "hir.hpp"
#include "../sema/analysis.hpp"

namespace qthu::js2ct::hir {
    struct lowerer {
        sema::analysis_result &sema;

        // HIR has no break or continue, and return only as the last thing a function does. Everything else
        // is rewritten while lowering:
        //   - statements after an `if` with one branch that always leaves move into the other branch;
        //   - `break`, and `return` inside a loop, set the flag `brk`, which the loop condition tests;
        //   - when a statement only might leave, a flag records that it did and guards what follows:
        //     `go` for the rest of a loop body, `ret` (with the value in `val`) for the rest of a function.
        struct loop_ctx {
            std::optional<sema::binding_id> brk;
            std::optional<sema::binding_id> go;
        };

        struct func_ctx {
            function fn;
            std::vector<loop_ctx> loops{};
            bool flagged = false; // inside a statement whose exits must be recorded in go / ret
            std::optional<sema::binding_id> ret{};
            std::optional<sema::binding_id> val{};
        };

        ast::stmt implicit_return{.data = ast::ret{}};
        std::set<uint32_t> lowered_functions{};

        expr_id append_expr(func_ctx &fc, expr e) {
            expr_id id{static_cast<uint32_t>(fc.fn.expressions.size())};
            fc.fn.expressions.push_back(std::move(e));
            return id;
        }

        stmt_id append_stmt(func_ctx &fc, stmt s) {
            stmt_id id{static_cast<uint32_t>(fc.fn.statements.size())};
            fc.fn.statements.push_back(std::move(s));
            return id;
        }

        expr_id lower_expr(func_ctx &fc, ast::expr &e) {
            expr res{.typ = type::jsvalue};
            std::optional<expr_id> folded;

            std::visit(overloaded{
                           [ & ](ast::num_lit &il) {
                               res.data = expr::num_lit{.value = il.value};
                           },
                           [ & ](ast::bool_lit &bl) {
                               res.data = expr::bool_lit{.value = bl.value};
                           },
                           [ & ](ast::str_lit &sl) {
                               res.data = expr::str_lit{.value = sl.value};
                           },
                           [ & ](ast::undefined_lit &) {
                               res.data = expr::undefined_lit{};
                           },
                           [ & ](ast::var &) {
                               res.data = expr::var{.id = sema.identifier_bindings.at(&e)};
                           },
                           [ & ](ast::unary &u) {
                               expr_id sub = lower_expr(fc, *u.sub);
                               if (u.op == ADD) {
                                   // +x converts x to a number, and so does x * 1
                                   if (std::holds_alternative<expr::num_lit>(fc.fn.get(sub).data))
                                       folded = sub;
                                   else
                                       res.data = expr::binary{.op = MUL, .left = sub, .right = number(fc, 1)};
                                   return;
                               }
                               res.data = expr::unary{.op = u.op, .sub = sub};
                           },
                           [ & ](ast::binary &b) {
                               expr_id left = lower_expr(fc, *b.left);
                               expr_id right = lower_expr(fc, *b.right);
                               res.data = expr::binary{.op = b.op, .left = left, .right = right};
                           },
                           [ & ](ast::assign &a) {
                               if (std::holds_alternative<ast::var>(a.target)) {
                                   expr_id value = lower_expr(fc, *a.value);
                                   res.data = expr::assign{.target = sema.assign_bindings.at(&e), .value = value};
                               } else {
                                   auto &m = std::get<ast::member>(a.target);
                                   expr_id key = lower_expr(fc, *m.key);
                                   expr_id value = lower_expr(fc, *a.value);
                                   res.data = expr::member_assign{
                                       .object = sema.assign_bindings.at(&e),
                                       .key = key,
                                       .value = value,
                                   };
                               }
                           },
                           [ & ](ast::call &c) {
                               sema::function_id fid = sema.direct_calls.at(&e);
                               std::vector<expr_id> args;
                               for (auto &arg: c.args)
                                   args.push_back(lower_expr(fc, *arg));
                               res.data = expr::call{.target = fid, .args = std::move(args)};
                           },
                           [ & ](ast::member &m) {
                               expr_id object = lower_expr(fc, *m.object);
                               expr_id key = lower_expr(fc, *m.key);
                               res.data = expr::member{.object = object, .key = key};
                           },
                           [ & ](ast::object_lit &ol) {
                               std::vector<std::pair<std::string_view, expr_id> > props;
                               for (auto &[key, val]: ol.props)
                                   props.emplace_back(key, lower_expr(fc, *val));
                               res.data = expr::object_lit{.props = std::move(props)};
                           },
                           [ & ](ast::array_lit &al) {
                               std::vector<expr_id> elements;
                               for (auto &elem: al.elements)
                                   elements.push_back(lower_expr(fc, *elem));
                               res.data = expr::array_lit{.elements = std::move(elements)};
                           },
                       }, e.data);

            if (folded)
                return *folded;
            return append_expr(fc, std::move(res));
        }

        stmt_id make_block(func_ctx &fc, std::vector<stmt_id> stmts) {
            return append_stmt(fc, stmt{.data = stmt::block{std::move(stmts)}});
        }

        expr_id number(func_ctx &fc, double value) {
            return append_expr(fc, expr{.typ = type::jsvalue, .data = expr::num_lit{.value = value}});
        }

        expr_id boolean(func_ctx &fc, bool value) {
            return append_expr(fc, expr{.typ = type::jsvalue, .data = expr::bool_lit{.value = value}});
        }

        expr_id undefined(func_ctx &fc) {
            return append_expr(fc, expr{.typ = type::jsvalue, .data = expr::undefined_lit{}});
        }

        expr_id read(func_ctx &fc, sema::binding_id bid) {
            return append_expr(fc, expr{.typ = type::jsvalue, .data = expr::var{.id = bid}});
        }

        expr_id negate(func_ctx &fc, expr_id sub) {
            return append_expr(fc, expr{.typ = type::jsvalue, .data = expr::unary{.op = NOT, .sub = sub}});
        }

        sema::binding_id fresh_binding() {
            const sema::binding_id bid{static_cast<uint32_t>(sema.bindings.size())};
            sema.bindings.push_back({
                .id = bid, .kind = ast::var_declaration::kind_t::let, .declared_in = {0}, .initialized = true
            });
            return bid;
        }

        stmt_id declare(func_ctx &fc, sema::binding_id bid, expr_id value) {
            return append_stmt(fc, stmt{
                                   .data = stmt::let_stmt{.typ = type::jsvalue, .target = bid, .value = value}
                               });
        }

        stmt_id set(func_ctx &fc, sema::binding_id bid, expr_id value) {
            const expr_id assign = append_expr(fc, expr{
                                                   .typ = type::jsvalue,
                                                   .data = expr::assign{.target = bid, .value = value}
                                               });
            return append_stmt(fc, stmt{.data = stmt::expr_stmt{assign}});
        }

        stmt_id make_if(func_ctx &fc, expr_id cond, std::vector<stmt_id> then_b, std::vector<stmt_id> else_b) {
            const stmt_id then_id = make_block(fc, std::move(then_b));
            std::optional<stmt_id> else_id;
            if (!else_b.empty())
                else_id = make_block(fc, std::move(else_b));
            return append_stmt(fc, stmt{.data = stmt::if_stmt{cond, then_id, else_id}});
        }

        std::optional<stmt_id> lower_stmt_opt(func_ctx &fc, ast::stmt &s, module &mod) {
            if (std::get_if<ast::fn_declaration>(&s.data)) {
                lower_function(s, fc.fn.id, mod);
                return std::nullopt;
            }
            return lower_stmt(fc, s, mod);
        }

        // Unreachable statements produce no code, but functions declared among them can still be called.
        void lower_unreachable(func_ctx &fc, const std::vector<ast::stmt *> &stmts, module &mod) {
            for (ast::stmt *s: stmts)
                if (std::holds_alternative<ast::fn_declaration>(s->data))
                    lower_function(*s, fc.fn.id, mod);
        }

        static bool returns_directly(const func_ctx &fc) {
            return fc.loops.empty() && !fc.flagged;
        }

        void end_iteration(func_ctx &fc, std::vector<stmt_id> &out) {
            if (fc.loops.empty() || !fc.flagged)
                return;

            auto &go = fc.loops.back().go;
            if (!go)
                go = fresh_binding();
            out.push_back(set(fc, *go, boolean(fc, false)));
        }

        void end_loop(func_ctx &fc, std::vector<stmt_id> &out) {
            if (fc.loops.empty())
                return;

            out.push_back(set(fc, *fc.loops.back().brk, boolean(fc, true)));
            end_iteration(fc, out);
        }

        void lower_return(func_ctx &fc, ast::ret &r, std::vector<stmt_id> &out) {
            const expr_id value = r.value ? lower_expr(fc, *r.value) : undefined(fc);
            if (returns_directly(fc)) {
                out.push_back(append_stmt(fc, stmt{.data = stmt::ret_stmt{value}}));
                return;
            }

            out.push_back(set(fc, *fc.val, value));
            out.push_back(set(fc, *fc.ret, boolean(fc, true)));
            end_loop(fc, out);
        }

        // `rest` follows a statement that may have set `ret`: finish the return, or go on.
        void lower_after_return_flag(func_ctx &fc, const std::vector<ast::stmt *> &rest, module &mod,
                                     std::vector<stmt_id> &out) {
            const expr_id returned = read(fc, *fc.ret);

            std::vector<stmt_id> leave;
            if (returns_directly(fc))
                leave.push_back(append_stmt(fc, stmt{.data = stmt::ret_stmt{read(fc, *fc.val)}}));
            else
                end_loop(fc, leave);

            std::vector<stmt_id> go_on = lower_stmts(fc, rest, mod);
            if (!leave.empty())
                out.push_back(make_if(fc, returned, std::move(leave), std::move(go_on)));
            else if (!go_on.empty())
                out.push_back(make_if(fc, negate(fc, returned), std::move(go_on), {}));
        }

        std::vector<stmt_id> lower_stmts(func_ctx &fc, const std::vector<ast::stmt *> &stmts, module &mod) {
            std::vector<stmt_id> out;

            for (std::size_t idx = 0; idx < stmts.size(); ++idx) {
                ast::stmt &s = *stmts[idx];
                if (!find_exits(s).any()) {
                    if (auto id = lower_stmt_opt(fc, s, mod))
                        out.push_back(*id);
                    continue;
                }

                // `s` can leave this list, so it also decides how the statements after it are lowered
                const std::vector<ast::stmt *> rest(stmts.begin() + static_cast<std::ptrdiff_t>(idx) + 1, stmts.end());
                lower_leaving(fc, s, rest, mod, out);
                break;
            }

            return out;
        }

        void lower_leaving(func_ctx &fc, ast::stmt &s, const std::vector<ast::stmt *> &rest, module &mod,
                           std::vector<stmt_id> &out) {
            auto append_rest = [&](std::vector<ast::stmt *> stmts) {
                stmts.insert(stmts.end(), rest.begin(), rest.end());
                return stmts;
            };

            if (auto *b = std::get_if<ast::block>(&s.data)) {
                for (stmt_id id: lower_stmts(fc, append_rest(stmt_pointers(b->stmts)), mod))
                    out.push_back(id);
                return;
            }

            if (auto *r = std::get_if<ast::ret>(&s.data)) {
                lower_return(fc, *r, out);
                return lower_unreachable(fc, rest, mod);
            }

            if (std::holds_alternative<ast::brk>(s.data)) {
                end_loop(fc, out);
                return lower_unreachable(fc, rest, mod);
            }

            if (std::holds_alternative<ast::cont>(s.data)) {
                end_iteration(fc, out);
                return lower_unreachable(fc, rest, mod);
            }

            auto *ifs = std::get_if<ast::if_stmt>(&s.data);
            std::vector<ast::stmt *> then_stmts, else_stmts;
            bool may_continue_after_both = false;

            if (ifs) {
                then_stmts.push_back(ifs->then_branch.get());
                if (ifs->else_branch)
                    else_stmts.push_back(ifs->else_branch.get());

                const bool then_falls = find_exits(then_stmts).falls_through;
                const bool else_falls = find_exits(else_stmts).falls_through;
                may_continue_after_both = then_falls && else_falls && !rest.empty();

                if (!may_continue_after_both) {
                    if (then_falls)
                        then_stmts = append_rest(then_stmts);
                    else if (else_falls)
                        else_stmts = append_rest(else_stmts);

                    const expr_id cond = lower_expr(fc, ifs->cond);
                    std::vector<stmt_id> then_b = lower_stmts(fc, then_stmts, mod);
                    std::vector<stmt_id> else_b = lower_stmts(fc, else_stmts, mod);
                    out.push_back(make_if(fc, cond, std::move(then_b), std::move(else_b)));

                    if (!then_falls && !else_falls)
                        lower_unreachable(fc, rest, mod);
                    return;
                }
            }

            if (returns_directly(fc)) {
                fc.ret = fresh_binding();
                fc.val = fresh_binding();
                out.push_back(declare(fc, *fc.ret, boolean(fc, false)));
                out.push_back(declare(fc, *fc.val, undefined(fc)));
            }

            if (!ifs) { // a loop with a return inside
                out.push_back(lower_stmt(fc, s, mod));
                return lower_after_return_flag(fc, rest, mod, out);
            }

            const expr_id cond = lower_expr(fc, ifs->cond);
            const bool was_flagged = std::exchange(fc.flagged, true);
            std::vector<stmt_id> then_b = lower_stmts(fc, then_stmts, mod);
            std::vector<stmt_id> else_b = lower_stmts(fc, else_stmts, mod);
            fc.flagged = was_flagged;
            out.push_back(make_if(fc, cond, std::move(then_b), std::move(else_b)));

            if (fc.loops.empty())
                return lower_after_return_flag(fc, rest, mod, out);

            const expr_id go = read(fc, *fc.loops.back().go);
            out.push_back(make_if(fc, go, lower_stmts(fc, rest, mod), {}));
        }

        // The flag a loop needs if its body can leave it early.
        std::optional<sema::binding_id> make_break_flag(ast::stmt &body) {
            const exits e = find_exits(body);
            if (e.breaks || e.returns)
                return fresh_binding();
            return std::nullopt;
        }

        stmt_id lower_loop_body(func_ctx &fc, ast::stmt &body, std::optional<sema::binding_id> brk, module &mod,
                                ast::expr *update = nullptr) {
            fc.loops.push_back({.brk = brk});
            const bool was_flagged = std::exchange(fc.flagged, false);
            std::vector<stmt_id> out = lower_stmts(fc, {&body}, mod);
            fc.flagged = was_flagged;

            if (auto go = fc.loops.back().go)
                out.insert(out.begin(), declare(fc, *go, boolean(fc, true)));
            fc.loops.pop_back();

            if (update) {
                const stmt_id step = append_stmt(fc, stmt{.data = stmt::expr_stmt{lower_expr(fc, *update)}});
                out.push_back(brk ? make_if(fc, negate(fc, read(fc, *brk)), {step}, {}) : step);
            }
            return make_block(fc, std::move(out));
        }

        expr_id lower_loop_cond(func_ctx &fc, ast::expr *cond, std::optional<sema::binding_id> brk) {
            if (!brk)
                return cond ? lower_expr(fc, *cond) : boolean(fc, true);

            const expr_id running = negate(fc, read(fc, *brk));
            if (!cond)
                return running;
            const expr_id right = lower_expr(fc, *cond);
            return append_expr(fc, expr{
                                   .typ = type::jsvalue,
                                   .data = expr::binary{.op = AND, .left = running, .right = right}
                               });
        }

        stmt_id lower_stmt(func_ctx &fc, ast::stmt &s, module &mod) {
            return std::visit(overloaded{
                                  [ & ](ast::block &b) -> stmt_id {
                                      return make_block(fc, lower_stmts(fc, stmt_pointers(b.stmts), mod));
                                  },
                                  [ & ](ast::var_declaration &vd) -> stmt_id {
                                      std::vector<stmt_id> out;
                                      for (auto &dec: vd.declarators) {
                                          std::optional<expr_id> value;
                                          if (dec.init)
                                              value = lower_expr(fc, dec.init.value());
                                          else
                                              value = append_expr(
                                                  fc, expr{.typ = type::jsvalue, .data = expr::undefined_lit{}});

                                          sema::binding_id bid = sema.declarator_bindings.at(&dec);
                                          stmt::let_stmt ls{.typ = type::jsvalue, .target = bid, .value = value};
                                          out.push_back(append_stmt(fc, stmt{.data = std::move(ls)}));
                                      }

                                      return out.size() == 1 ? out[0] : make_block(fc, std::move(out));
                                  },
                                  [ & ](ast::fn_declaration &) -> stmt_id {
                                      error("unhandled statement kind in lowering");
                                      return stmt_id{.id = 69};
                                  },
                                  [ & ](ast::if_stmt &i) -> stmt_id {
                                      expr_id cond = lower_expr(fc, i.cond);
                                      stmt_id then_b = lower_stmt(fc, *i.then_branch, mod);
                                      std::optional<stmt_id> else_b;
                                      if (i.else_branch)
                                          else_b = lower_stmt(fc, *i.else_branch, mod);
                                      return append_stmt(fc, stmt{.data = stmt::if_stmt{cond, then_b, else_b}});
                                  },
                                  [ & ](ast::do_while_stmt &dw) -> stmt_id {
                                      auto brk = make_break_flag(*dw.body);
                                      std::vector<stmt_id> out;
                                      if (brk)
                                          out.push_back(declare(fc, *brk, boolean(fc, false)));
                                      out.push_back(lower_loop_body(fc, *dw.body, brk, mod));

                                      expr_id cond = lower_loop_cond(fc, &dw.cond, brk);
                                      stmt_id body = lower_loop_body(fc, *dw.body, brk, mod);
                                      out.push_back(append_stmt(fc, stmt{.data = stmt::loop_stmt{cond, body}}));
                                      return make_block(fc, std::move(out));
                                  },
                                  [ & ](ast::while_stmt &w) -> stmt_id {
                                      auto brk = make_break_flag(*w.body);
                                      std::vector<stmt_id> out;
                                      if (brk)
                                          out.push_back(declare(fc, *brk, boolean(fc, false)));

                                      expr_id cond = lower_loop_cond(fc, &w.cond, brk);
                                      stmt_id body = lower_loop_body(fc, *w.body, brk, mod);
                                      out.push_back(append_stmt(fc, stmt{.data = stmt::loop_stmt{cond, body}}));
                                      return make_block(fc, std::move(out));
                                  },
                                  [ & ](ast::for_stmt &fl) -> stmt_id {
                                      auto brk = make_break_flag(*fl.body);
                                      std::vector<stmt_id> out;
                                      if (fl.init)
                                          out.push_back(lower_stmt(fc, *fl.init, mod));
                                      if (brk)
                                          out.push_back(declare(fc, *brk, boolean(fc, false)));

                                      expr_id cond = lower_loop_cond(fc, fl.cond.get(), brk);
                                      stmt_id body = lower_loop_body(fc, *fl.body, brk, mod, fl.update.get());
                                      out.push_back(append_stmt(fc, stmt{.data = stmt::loop_stmt{cond, body}}));
                                      return make_block(fc, std::move(out));
                                  },
                                  [ & ](ast::expr_stmt &es) -> stmt_id {
                                      if (auto *call = std::get_if<ast::call>(&es.value.data)) {
                                          if (auto *callee_var = std::get_if<ast::var>(&call->callee->data);
                                              callee_var && callee_var->name == "assert") {
                                              expr_id arg = lower_expr(fc, *call->args[0]);
                                              return append_stmt(fc, stmt{.data = stmt::assert_stmt{arg}});
                                          }
                                      }

                                      expr_id e = lower_expr(fc, es.value);
                                      return append_stmt(fc, stmt{.data = stmt::expr_stmt{e}});
                                  },
                                  // lower_stmts hands these to lower_leaving instead
                                  [ & ](ast::ret &) -> stmt_id { throw std::logic_error("unexpected return"); },
                                  [ & ](ast::brk &) -> stmt_id { throw std::logic_error("unexpected break"); },
                                  [ & ](ast::cont &) -> stmt_id { throw std::logic_error("unexpected continue"); },
                              }, s.data);
        }

        void lower_function(ast::stmt &s, sema::function_id parent, module &mod) {
            func_ctx fc{};
            fc.fn.id = sema.stmt_functions.at(&s);
            if (!lowered_functions.insert(fc.fn.id.value).second)
                return; // declared in a do-while body, which is lowered twice
            fc.fn.lexical_parent = parent;

            ast::fn_declaration &fd = std::get<ast::fn_declaration>(s.data);
            for (auto &param: fd.params)
                fc.fn.parameters.push_back(sema.param_bindings.at(&param));

            std::vector<ast::stmt *> body = stmt_pointers(fd.body.stmts);
            if (const exits e = find_exits(body); e.returns && e.falls_through)
                body.push_back(&implicit_return);

            std::vector<stmt_id> body_stmts = lower_stmts(fc, body, mod);
            fc.fn.body_root = make_block(fc, std::move(body_stmts));
            mod.functions.push_back(std::move(fc.fn));
        }

        hir::module lower(ast::program &ast) {
            hir::module mod{};
            func_ctx fc{};
            fc.fn.id = sema.global_function;
            fc.fn.lexical_parent = std::nullopt;

            std::vector<stmt_id> top = lower_stmts(fc, stmt_pointers(ast.statements), mod);
            fc.fn.body_root = make_block(fc, std::move(top));
            mod.script = std::move(fc.fn);
            return mod;
        }
    };
}
