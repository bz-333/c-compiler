#include "compiler/check_labels.hpp"

#include <memory>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "compiler/compiler.hpp"

namespace compiler {

namespace {

class LabelChecker {
 public:
  void check(const Program& program) {
    collect_block(program.func.body);
    for (const std::string& target : gotos_) {
      if (labels_.count(target) == 0) {
        throw CompileError("undefined label: " + target);
      }
    }
  }

 private:
  std::set<std::string> labels_;
  std::vector<std::string> gotos_;

  void collect_block(const Block& block) {
    for (const BlockItem& item : block.body) {
      std::visit(Overloaded{
                     [&](const Declaration&) {},
                     [&](const Stmt& stmt) { collect_statement(stmt); },
                 },
                 item);
    }
  }

  void collect_statement(const Stmt& stmt) {
    std::visit(
        Overloaded{
            [&](const Return&) {},
            [&](const Expression&) {},
            [&](const Null&) {},
            [&](const std::unique_ptr<If>& i) {
              collect_statement(i->then);
              if (i->else_) {
                collect_statement(*i->else_);
              }
            },
            [&](const Goto& g) { gotos_.push_back(g.name); },
            [&](const std::unique_ptr<Labeled>& l) {
              if (labels_.count(l->name) != 0) {
                throw CompileError("duplicate label: " + l->name);
              }
              labels_.insert(l->name);
              collect_statement(l->statement);
            },
            [&](const std::unique_ptr<Compound>& c) {
              collect_block(c->block);
            },
            [&](const Break&) {},
            [&](const Continue&) {},
            [&](const std::unique_ptr<While>& w) {
              collect_statement(w->body);
            },
            [&](const std::unique_ptr<DoWhile>& d) {
              collect_statement(d->body);
            },
            [&](const std::unique_ptr<For>& f) { collect_statement(f->body); },
        },
        stmt);
  }
};

}  // namespace

Program check_labels(Program program) {
  LabelChecker().check(program);
  return program;
}

}  // namespace compiler
