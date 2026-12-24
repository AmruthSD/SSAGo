#include <Parser.hpp>

std::unique_ptr<Statement> Parser::parseIfElseStatement() {
  auto loc = currentToken.loc;
  advance();
  expect(TOKEN_TYPE::LPAREN, "start of condition");
  std::unique_ptr<Expr> ifexpr = parseExpression();
  expect(TOKEN_TYPE::RPAREN, "end of condition");

  std::unique_ptr<Statement> ifstmt = parseStatement();
  std::unique_ptr<Statement> elsestmt = nullptr;
  if (match(TOKEN_TYPE::ELSE)) {
    elsestmt = parseStatement();
  }

  return makeNode<IfStmt>(loc, std::move(ifexpr), std::move(ifstmt),
                          std::move(elsestmt));
}

std::unique_ptr<Statement> Parser::parseWhileStatement() {
  auto loc = currentToken.loc;
  advance();
  expect(TOKEN_TYPE::LPAREN, "start of condition");
  std::unique_ptr<Expr> conditionexpr = parseExpression();
  expect(TOKEN_TYPE::RPAREN, "end of condition");
  std::unique_ptr<Statement> thenblock = parseStatement();

  return makeNode<WhileStmt>(loc, std::move(conditionexpr),
                             std::move(thenblock));
}

std::unique_ptr<Statement> Parser::parseBreakStatement() {
  auto loc = currentToken.loc;
  expect(TOKEN_TYPE::BREAK, "Expected break");
  expect(TOKEN_TYPE::SEMICOLON, "Semicolon after break");
  return makeNode<BreakStmt>(loc);
}

std::unique_ptr<Statement> Parser::parseContinueStatement() {
  auto loc = currentToken.loc;
  expect(TOKEN_TYPE::CONTINUE, "Expected break");
  expect(TOKEN_TYPE::SEMICOLON, "Semicolon after break");
  return makeNode<ContinueStmt>(loc);
}