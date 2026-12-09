#include "compiler/lexer.hpp"

#include <cctype>
#include <cstdlib>
#include <string>

#include "compiler/compiler.hpp"

namespace compiler {

namespace {

bool is_ident_start(char c) {
  return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_';
}

bool is_ident_char(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
}

Token::Kind keyword_kind(const std::string& word) {
  if (word == "int") {
    return Token::Kind::Keyword_Int;
  }
  if (word == "void") {
    return Token::Kind::Keyword_Void;
  }
  if (word == "return") {
    return Token::Kind::Keyword_Return;
  }
  if (word == "if") {
    return Token::Kind::Keyword_If;
  }
  if (word == "else") {
    return Token::Kind::Keyword_Else;
  }
  if (word == "goto") {
    return Token::Kind::Keyword_Goto;
  }
  if (word == "for") {
    return Token::Kind::Keyword_For;
  }
  if (word == "while") {
    return Token::Kind::Keyword_While;
  }
  if (word == "do") {
    return Token::Kind::Keyword_Do;
  }
  if (word == "break") {
    return Token::Kind::Keyword_Break;
  }
  if (word == "continue") {
    return Token::Kind::Keyword_Continue;
  }
  return Token::Kind::Identifier;
}

}  // namespace

std::vector<Token> lex(const std::string& source) {
  std::vector<Token> tokens;
  std::size_t i = 0;

  while (i < source.size()) {
    const char c = source[i];

    if (std::isspace(static_cast<unsigned char>(c)) != 0) {
      ++i;
      continue;
    }

    if (is_ident_start(c)) {
      std::size_t start = i;
      while (i < source.size() && is_ident_char(source[i])) {
        ++i;
      }
      std::string word = source.substr(start, i - start);
      Token::Kind kind = keyword_kind(word);
      if (kind == Token::Kind::Identifier) {
        tokens.push_back({Token::Kind::Identifier, word});
      } else {
        tokens.push_back({kind});
      }
      continue;
    }

    if (std::isdigit(static_cast<unsigned char>(c)) != 0) {
      std::size_t start = i;
      while (i < source.size() &&
             std::isdigit(static_cast<unsigned char>(source[i])) != 0) {
        ++i;
      }
      if (i < source.size() && is_ident_char(source[i])) {
        throw CompileError("invalid constant: " +
                           source.substr(start, i - start + 1));
      }
      std::string digits = source.substr(start, i - start);
      tokens.push_back({Token::Kind::Constant, "", std::stoi(digits)});
      continue;
    }

    switch (c) {
      case '(':
        tokens.push_back({Token::Kind::OpenParen});
        break;
      case ')':
        tokens.push_back({Token::Kind::CloseParen});
        break;
      case '{':
        tokens.push_back({Token::Kind::OpenBrace});
        break;
      case '}':
        tokens.push_back({Token::Kind::CloseBrace});
        break;
      case ';':
        tokens.push_back({Token::Kind::Semicolon});
        break;
      case '-':
        if (i + 1 < source.size() && source[i + 1] == '-') {
          tokens.push_back({Token::Kind::DoubleMinus});
          ++i;
        } else if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::MinusEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Minus});
        }
        break;
      case '~':
        tokens.push_back({Token::Kind::Tilde});
        break;
      case '+':
        if (i + 1 < source.size() && source[i + 1] == '+') {
          tokens.push_back({Token::Kind::DoublePlus});
          ++i;
        } else if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::PlusEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Plus});
        }
        break;
      case '*':
        if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::StarEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Star});
        }
        break;
      case '/':
        if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::SlashEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Slash});
        }
        break;
      case '%':
        if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::PercentEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Percent});
        }
        break;
      case '!':
        if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::NotEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Not});
        }
        break;
      case '&':
        if (i + 1 < source.size() && source[i + 1] == '&') {
          tokens.push_back({Token::Kind::DoubleAmpersand});
          ++i;
        } else if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::AmpersandEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Ampersand});
        }
        break;
      case '|':
        if (i + 1 < source.size() && source[i + 1] == '|') {
          tokens.push_back({Token::Kind::DoublePipe});
          ++i;
        } else if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::PipeEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Pipe});
        }
        break;
      case '=':
        if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::DoubleEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Equals});
        }
        break;
      case '^':
        if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::CaretEquals});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Caret});
        }
        break;
      case '<':
        if (i + 2 < source.size() && source[i + 1] == '<' &&
            source[i + 2] == '=') {
          tokens.push_back({Token::Kind::LeftShiftEquals});
          i += 2;
        } else if (i + 1 < source.size() && source[i + 1] == '<') {
          tokens.push_back({Token::Kind::LeftShift});
          ++i;
        } else if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::LessEqual});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Less});
        }
        break;
      case '>':
        if (i + 2 < source.size() && source[i + 1] == '>' &&
            source[i + 2] == '=') {
          tokens.push_back({Token::Kind::RightShiftEquals});
          i += 2;
        } else if (i + 1 < source.size() && source[i + 1] == '>') {
          tokens.push_back({Token::Kind::RightShift});
          ++i;
        } else if (i + 1 < source.size() && source[i + 1] == '=') {
          tokens.push_back({Token::Kind::GreaterEqual});
          ++i;
        } else {
          tokens.push_back({Token::Kind::Greater});
        }
        break;
      case '?':
        tokens.push_back({Token::Kind::Question});
        break;
      case ':':
        tokens.push_back({Token::Kind::Colon});
        break;
      default:
        throw CompileError(std::string("unexpected character: '") + c + "'");
    }
    ++i;
  }

  tokens.push_back({Token::Kind::Eof});
  return tokens;
}

}  // namespace compiler
