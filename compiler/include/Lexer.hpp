#pragma once
#include <istream>
#include <string>
#include <unordered_map>

enum class TOKEN_TYPE {
  // Identifiers & keywords
  IDENTIFIER,
  DATATYPE_INT,
  DATATYPE_FLOAT,
  DATATYPE_STRING,
  DATATYPE_VOID,
  DATATYPE_WAITGROUP,
  FUNCTION,
  RETURN,
  IF,
  ELSE,
  WHILE,
  BREAK,
  CONTINUE,
  SIZEOF,
  GO,

  // Literals
  INTEGER_LITERAL,
  FLOAT_LITERAL,
  STRING_LITERAL,

  // Operators
  PLUS,      // +
  MINUS,     // -
  ASTERISK,  // *
  AMPERSAND, // &
  SLASH,     // /
  ASSIGN,    // =

  EQUAL,     // ==
  NOT_EQUAL, // !=
  LESS,      // <
  GREATER,   // >
  OR,        // ||
  AND,       // &&

  // Delimiters
  LPAREN,    // (
  RPAREN,    // )
  SEMICOLON, // ;
  COMMA,     // ,
  LCURLY,    // {
  RCURLY,    // }

  END_OF_FILE,
  UNKNOWN
};

struct SourceLocation {
  int line = 1;
  int column = 1;
};

struct Token {
  std::string lexeme;
  TOKEN_TYPE type;
  SourceLocation loc{};
};

class Lexer {
private:
  std::istream &input;
  int currentChar;
  int line = 1;
  int column = 0;

  bool isEOF();
  void advance();
  void skipWhitespace();

public:
  Lexer(std::istream &in);
  Token nextToken();
};