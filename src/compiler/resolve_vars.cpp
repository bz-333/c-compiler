#include "compiler/resolve_vars.hpp"

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "compiler/compiler.hpp"
#include "compiler/unique_names.hpp"

namespace compiler {

namespace {

struct MapEntry {
  std::string unique_name;
  bool from_current_block = false;
};

using VariableMap = std::map<std::string, MapEntry>;

VariableMap make_nested_scope(VariableMap variable_map) {
  for (auto& entry : variable_map) {
    entry.second.from_current_block = false;
  }
  return variable_map;
}

class VarResolver {
 public:
  Program resolve(const Program& program) {
    VariableMap variable_map;
    Block body = resolve_block(program.func.body, variable_map);
    return Program{Function{program.func.name, std::move(body)}};
  }

 private:
  Block resolve_block(const Block& block, VariableMap& variable_map) {
    std::vector<BlockItem> body;
    for (const BlockItem& item : block.body) {
      body.push_back(resolve_block_item(item, variable_map));
    }
    return Block{std::move(body)};
  }

  BlockItem resolve_block_item(const BlockItem& item,
                               VariableMap& variable_map) {
    return std::visit(Overloaded{
                          [&](const Declaration& d) -> BlockItem {
                            return resolve_declaration(d, variable_map);
                          },
                          [&](const Stmt& s) -> BlockItem {
                            return resolve_statement(s, variable_map);
                          },
                      },
                      item);
  }

  Declaration resolve_declaration(const Declaration& decl,
                                  VariableMap& variable_map) {
    auto it = variable_map.find(decl.name);
    if (it != variable_map.end() && it->second.from_current_block) {
      throw CompileError("duplicate declaration of variable: " + decl.name);
    }
    std::string unique_name = make_unique_name(decl.name);
    variable_map[decl.name] = MapEntry{unique_name, true};
    std::optional<Exp> init;
    if (decl.init) {
      init = resolve_exp(*decl.init, variable_map);
    }
    return Declaration{unique_name, std::move(init)};
  }

  Stmt resolve_statement(const Stmt& stmt, VariableMap& variable_map) {
    return std::visit(
        Overloaded{
            [&](const Return& r) -> Stmt {
              return Return{resolve_exp(r.exp, variable_map)};
            },
            [&](const Expression& e) -> Stmt {
              return Expression{resolve_exp(e.exp, variable_map)};
            },
            [&](const Null&) -> Stmt { return Null{}; },
            [&](const Goto& g) -> Stmt { return Goto{g.name}; },
            [&](const std::unique_ptr<Labeled>& l) -> Stmt {
              return Stmt{std::make_unique<Labeled>(Labeled{
                  l->name, resolve_statement(l->statement, variable_map)})};
            },
            [&](const std::unique_ptr<Compound>& c) -> Stmt {
              VariableMap inner_map = make_nested_scope(variable_map);
              Block block = resolve_block(c->block, inner_map);
              return Stmt{
                  std::make_unique<Compound>(Compound{std::move(block)})};
            },
            [&](const Break&) -> Stmt { return Break{}; },
            [&](const Continue&) -> Stmt { return Continue{}; },
            [&](const std::unique_ptr<While>& w) -> Stmt {
              Exp condition = resolve_exp(w->condition, variable_map);
              Stmt body = resolve_statement(w->body, variable_map);
              return Stmt{std::make_unique<While>(
                  While{std::move(condition), std::move(body)})};
            },
            [&](const std::unique_ptr<DoWhile>& d) -> Stmt {
              Stmt body = resolve_statement(d->body, variable_map);
              Exp condition = resolve_exp(d->condition, variable_map);
              return Stmt{std::make_unique<DoWhile>(
                  DoWhile{std::move(body), std::move(condition)})};
            },
            [&](const std::unique_ptr<For>& f) -> Stmt {
              VariableMap inner_map = make_nested_scope(variable_map);
              ForInit init = resolve_for_init(f->init, inner_map);
              std::optional<Exp> condition =
                  resolve_optional_exp(f->condition, inner_map);
              std::optional<Exp> post =
                  resolve_optional_exp(f->post, inner_map);
              Stmt body = resolve_statement(f->body, inner_map);
              return Stmt{std::make_unique<For>(
                  For{std::move(init), std::move(condition), std::move(post),
                      std::move(body)})};
            },
            [&](const std::unique_ptr<If>& i) -> Stmt {
              Exp condition = resolve_exp(i->condition, variable_map);
              Stmt then = resolve_statement(i->then, variable_map);
              std::optional<Stmt> else_stmt;
              if (i->else_) {
                else_stmt = resolve_statement(*i->else_, variable_map);
              }
              return Stmt{
                  std::make_unique<If>(If{std::move(condition), std::move(then),
                                          std::move(else_stmt)})};
            },
        },
        stmt);
  }

  ForInit resolve_for_init(const ForInit& init, VariableMap& variable_map) {
    return std::visit(
        Overloaded{[&](const InitDecl& d) -> ForInit {
                     return InitDecl{
                         resolve_declaration(d.declaration, variable_map)};
                   },
                   [&](const InitExp& e) -> ForInit {
                     return InitExp{resolve_optional_exp(e.exp, variable_map)};
                   }},
        init);
  }

  Exp resolve_exp(const Exp& exp, VariableMap& variable_map) {
    return std::visit(
        Overloaded{
            [&](const Constant& c) -> Exp { return c; },
            [&](const Var& v) -> Exp {
              auto it = variable_map.find(v.name);
              if (it == variable_map.end()) {
                throw CompileError("undeclared variable: " + v.name);
              }
              return Var{it->second.unique_name};
            },
            [&](const std::unique_ptr<Unary>& u) -> Exp {
              return Exp{std::make_unique<Unary>(
                  Unary{u->op, resolve_exp(u->operand, variable_map)})};
            },
            [&](const std::unique_ptr<Binary>& b) -> Exp {
              return Exp{std::make_unique<Binary>(
                  Binary{b->op, resolve_exp(b->lhs, variable_map),
                         resolve_exp(b->rhs, variable_map)})};
            },
            [&](const std::unique_ptr<Assignment>& a) -> Exp {
              if (!std::holds_alternative<Var>(a->lhs)) {
                throw CompileError("invalid lvalue in assignment");
              }
              return Exp{std::make_unique<Assignment>(
                  Assignment{resolve_exp(a->lhs, variable_map),
                             resolve_exp(a->rhs, variable_map)})};
            },
            [&](const std::unique_ptr<CompoundAssignment>& c) -> Exp {
              if (!std::holds_alternative<Var>(c->lhs)) {
                throw CompileError("invalid lvalue in assignment");
              }
              return Exp{std::make_unique<CompoundAssignment>(
                  CompoundAssignment{c->op, resolve_exp(c->lhs, variable_map),
                                     resolve_exp(c->rhs, variable_map)})};
            },
            [&](const std::unique_ptr<Prefix>& p) -> Exp {
              Exp operand = resolve_exp(p->operand, variable_map);
              if (!std::holds_alternative<Var>(operand)) {
                throw CompileError("invalid lvalue in increment/decrement");
              }
              return Exp{
                  std::make_unique<Prefix>(Prefix{p->op, std::move(operand)})};
            },
            [&](const std::unique_ptr<Postfix>& p) -> Exp {
              Exp operand = resolve_exp(p->operand, variable_map);
              if (!std::holds_alternative<Var>(operand)) {
                throw CompileError("invalid lvalue in increment/decrement");
              }
              return Exp{std::make_unique<Postfix>(
                  Postfix{p->op, std::move(operand)})};
            },
            [&](const std::unique_ptr<Conditional>& c) -> Exp {
              return Exp{std::make_unique<Conditional>(
                  Conditional{resolve_exp(c->condition, variable_map),
                              resolve_exp(c->then_exp, variable_map),
                              resolve_exp(c->else_exp, variable_map)})};
            },
        },
        exp);
  }

  std::optional<Exp> resolve_optional_exp(
      const std::optional<Exp>& optional_exp, VariableMap& variable_map) {
    std::optional<Exp> resolved;
    if (optional_exp) {
      resolved = resolve_exp(*optional_exp, variable_map);
    }
    return resolved;
  }
};

}  // namespace

Program resolve_vars(Program program) { return VarResolver().resolve(program); }

}  // namespace compiler
