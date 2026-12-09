#include "compiler/check_loops.hpp"

#include <memory>
#include <variant>

#include "compiler/compiler.hpp"

namespace compiler {

namespace {

class LoopChecker {
 public:
  void check(const Program& program) { check_block(program.func.body, 0, 0); }

 private:
  void check_block(const Block& block, int loop_count, int switch_count) {
    for (const BlockItem& item : block.body) {
      std::visit(Overloaded{
                     [&](const Declaration&) {},
                     [&](const Stmt& stmt) {
                       check_statement(stmt, loop_count, switch_count);
                     },
                 },
                 item);
    }
  }

  void check_statement(const Stmt& stmt, int loop_count, int switch_count) {
    std::visit(
        Overloaded{
            [&](const Return&) {},
            [&](const Expression&) {},
            [&](const Null&) {},
            [&](const std::unique_ptr<If>& i) {
              check_statement(i->then, loop_count, switch_count);
              if (i->else_) {
                check_statement(*i->else_, loop_count, switch_count);
              }
            },
            [&](const Goto&) {},
            [&](const std::unique_ptr<Labeled>& l) {
              check_statement(l->statement, loop_count, switch_count);
            },
            [&](const std::unique_ptr<Compound>& c) {
              check_block(c->block, loop_count, switch_count);
            },
            [&](const Break&) {
              if (loop_count == 0 && switch_count == 0) {
                throw CompileError(
                    "invalid break: break not in loop or switch");
              }
            },
            [&](const Continue&) {
              if (loop_count == 0) {
                throw CompileError("invalid continue: continue not in loop");
              }
            },
            [&](const std::unique_ptr<While>& w) {
              check_statement(w->body, loop_count + 1, switch_count);
            },
            [&](const std::unique_ptr<DoWhile>& d) {
              check_statement(d->body, loop_count + 1, switch_count);
            },
            [&](const std::unique_ptr<For>& f) {
              check_statement(f->body, loop_count + 1, switch_count);
            },
        },
        stmt);
  }
};

}  // namespace

Program check_loops(Program program) {
  LoopChecker().check(program);
  return program;
}

}  // namespace compiler
