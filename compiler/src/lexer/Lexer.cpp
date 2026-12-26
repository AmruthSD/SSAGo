#include <Lexer.hpp>
#include <cctype>
#include <iostream>

namespace {

const std::unordered_map<std::string, TOKEN_TYPE> &keywords() {
  static const std::unordered_map<std::string, TOKEN_TYPE> kMap = {
      {"int", TOKEN_TYPE::DATATYPE_INT},
      {"float", TOKEN_TYPE::DATATYPE_FLOAT},
      {"string", TOKEN_TYPE::DATATYPE_STRING},
      {"function", TOKEN_TYPE::FUNCTION},
      {"void", TOKEN_TYPE::DATATYPE_VOID},
      {"return", TOKEN_TYPE::RETURN},
      {"if", TOKEN_TYPE::IF},
      {"else", TOKEN_TYPE::ELSE},
      {"while", TOKEN_TYPE::WHILE},
      {"continue", TOKEN_TYPE::CONTINUE},
      {"break", TOKEN_TYPE::BREAK},
      {"sizeof", TOKEN_TYPE::SIZEOF},
      {"go", TOKEN_TYPE::GO},
      {"WaitGrp", TOKEN_TYPE::DATATYPE_WAITGROUP}};
  return kMap;
}

constexpr int kEOF = std::char_traits<char>::eof();

bool isSpace(int c) {
  return c != kEOF && std::isspace(static_cast<unsigned char>(c));
}
bool isAlpha(int c) {
  return c != kEOF && std::isalpha(static_cast<unsigned char>(c));
}
bool isAlnum(int c) {
  return c != kEOF && std::isalnum(static_cast<unsigned char>(c));
}
bool isDigit(int c) {
  return c != kEOF && std::isdigit(static_cast<unsigned char>(c));
}
} // namespace

Lexer::Lexer(std::istream &in) : input(in), currentChar(0) { advance(); }

bool Lexer::isEOF() { return currentChar == kEOF; }
void Lexer::advance() {
  if (isEOF())
    return;
  if (currentChar == '\n') {
    line++;
    column = 0;
  }
  currentChar = input.get();
  column++;
}

void Lexer::skipWhitespace() {
  while (true) {
    while (std::isspace(currentChar)) {
      advance();
    }

    if (currentChar == '/' && input.peek() == '/') {
      while (!isEOF() && currentChar != '\n') {
        advance();
      }
      continue;
    }
    break;
  }
}

Token Lexer::nextToken() {
  skipWhitespace();
  SourceLocation startLoc{line, column};

  if (isEOF())
    return {"", TOKEN_TYPE::END_OF_FILE, startLoc};

  if (std::isalpha(currentChar) || currentChar == '_') {
    std::string lexeme;

    while (std::isalnum(currentChar) || currentChar == '_') {
      lexeme += currentChar;
      advance();
    }

    auto it = keywords().find(lexeme);
    if (it != keywords().end()) {
      return {lexeme, it->second, startLoc};
    }
    return {lexeme, TOKEN_TYPE::IDENTIFIER, startLoc};
  }

  if (std::isdigit(currentChar)) {
    std::string lexeme;
    bool isFloat = false;

    while (std::isdigit(currentChar)) {
      lexeme += currentChar;
      advance();
    }

    if (currentChar == '.') {
      isFloat = true;
      lexeme += currentChar;
      advance();

      if (!std::isdigit(currentChar)) {
        throw std::runtime_error("Invalid float literal");
      }

      while (std::isdigit(currentChar)) {
        lexeme += currentChar;
        advance();
      }
    }

    if (isFloat) {
      return {lexeme, TOKEN_TYPE::FLOAT_LITERAL, startLoc};
    } else {
      return {lexeme, TOKEN_TYPE::INTEGER_LITERAL, startLoc};
    }
  }

  switch (currentChar) {

  case '+':
    advance();
    return {"+", TOKEN_TYPE::PLUS, startLoc};

  case '-':
    advance();
    return {"-", TOKEN_TYPE::MINUS, startLoc};

  case '*':
    advance();
    return {"*", TOKEN_TYPE::ASTERISK, startLoc};

  case '/':
    advance();
    return {"/", TOKEN_TYPE::SLASH, startLoc};

  case '=': {
    advance();
    if (currentChar == '=') {
      advance();
      return {"==", TOKEN_TYPE::EQUAL, startLoc};
    }
    return {"=", TOKEN_TYPE::ASSIGN, startLoc};
  }

  case '!': {
    advance();
    if (currentChar == '=') {
      advance();
      return {"!=", TOKEN_TYPE::NOT_EQUAL, startLoc};
    }
    return {"!", TOKEN_TYPE::UNKNOWN, startLoc};
  }

  case '<':
    advance();
    return {"<", TOKEN_TYPE::LESS, startLoc};

  case '>':
    advance();
    return {">", TOKEN_TYPE::GREATER, startLoc};

  case '(':
    advance();
    return {"(", TOKEN_TYPE::LPAREN, startLoc};

  case ')':
    advance();
    return {")", TOKEN_TYPE::RPAREN, startLoc};

  case ';':
    advance();
    return {";", TOKEN_TYPE::SEMICOLON, startLoc};

  case ',':
    advance();
    return {",", TOKEN_TYPE::COMMA, startLoc};

  case '{':
    advance();
    return {"{", TOKEN_TYPE::LCURLY, startLoc};

  case '}':
    advance();
    return {"}", TOKEN_TYPE::RCURLY, startLoc};

  case '|': {
    advance();
    if (currentChar == '|') {
      advance();
      return {"||", TOKEN_TYPE::OR, startLoc};
    }
    return {"|", TOKEN_TYPE::UNKNOWN, startLoc};
  }

  case '&': {
    advance();
    if (currentChar == '&') {
      advance();
      return {"&&", TOKEN_TYPE::AND, startLoc};
    }
    return {"&", TOKEN_TYPE::AMPERSAND, startLoc};
  }
  }

  if (currentChar == '"') {
    std::string lexeme;
    advance();

    while (!input.eof() && currentChar != '"') {

      if (currentChar == '\\') {
        advance();

        switch (currentChar) {
        case 'n':
          lexeme += '\n';
          break;

        case 't':
          lexeme += '\t';
          break;

        case 'r':
          lexeme += '\r';
          break;

        case '\\':
          lexeme += '\\';
          break;

        case '"':
          lexeme += '"';
          break;

        default:
          lexeme += currentChar;
          break;
        }

        advance();
        continue;
      }

      lexeme += currentChar;
      advance();
    }

    if (currentChar == '"') {
      advance();
      return {lexeme, TOKEN_TYPE::STRING_LITERAL, startLoc};
    }

    return {lexeme, TOKEN_TYPE::UNKNOWN, startLoc};
  }
  char unknownChar = currentChar;
  advance();
  return {std::string(1, unknownChar), TOKEN_TYPE::UNKNOWN, startLoc};
}
