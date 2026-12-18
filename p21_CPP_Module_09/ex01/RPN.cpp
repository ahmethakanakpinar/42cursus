#include "RPN.hpp"

#include <cctype>
#include <climits>
#include <sstream>

// Is the token a single digit? (subject: input numbers are always below 10)
static bool isNumberToken(const std::string& token) {
  return token.size() == 1 && std::isdigit(static_cast<unsigned char>(token[0]));
}

// Is the token one of the four supported operators?
static bool isOperatorToken(const std::string& token) {
  if (token.size() != 1) {
    return false;
  }
  return token[0] == '+' || token[0] == '-' || token[0] == '*' ||
         token[0] == '/';
}

RPN::RPN() : _values() {}

RPN::RPN(const RPN& other) : _values(other._values) {}

RPN& RPN::operator=(const RPN& other) {
  if (this != &other) {
    _values = other._values;
  }
  return *this;
}

RPN::~RPN() {}

bool RPN::evaluate(const std::string& expr, int& result) {
  while (!_values.empty()) {  // start empty so the same object can be reused
    _values.pop();
  }

  std::istringstream iss(expr);
  std::string token;

  while (iss >> token) {
    if (isNumberToken(token)) {
      _values.push(token[0] - '0');
      continue;
    }
    if (!isOperatorToken(token)) {
      return false;  // unknown token: letter, bracket, multi-digit number...
    }
    if (!applyOperator(token[0])) {
      return false;  // not enough operands, division by zero or overflow
    }
  }

  // A valid expression leaves exactly one value on the stack.
  if (_values.size() != 1) {
    return false;
  }

  result = _values.top();
  return true;
}

// Pops two operands, applies the operator and pushes the result back.
// Only a character that passed isOperatorToken() can get here.
bool RPN::applyOperator(char op) {
  if (_values.size() < 2) {
    return false;
  }

  // Careful: the value popped first (the top) is the right-hand operand.
  int rhs = _values.top();
  _values.pop();
  int lhs = _values.top();
  _values.pop();

  if (op == '/' && rhs == 0) {
    return false;
  }

  // Computed in long so a result that does not fit in an int is rejected
  // instead of overflowing (INT_MIN / -1 would even crash with SIGFPE).
  long value;
  if (op == '+') {
    value = static_cast<long>(lhs) + rhs;
  } else if (op == '-') {
    value = static_cast<long>(lhs) - rhs;
  } else if (op == '*') {
    value = static_cast<long>(lhs) * rhs;
  } else {
    value = static_cast<long>(lhs) / rhs;
  }

  if (value < INT_MIN || value > INT_MAX) {
    return false;
  }
  _values.push(static_cast<int>(value));
  return true;
}
