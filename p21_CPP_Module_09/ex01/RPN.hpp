#ifndef RPN_HPP
#define RPN_HPP

#include <list>
#include <stack>
#include <string>

class RPN {
 public:
  RPN();
  RPN(const RPN& other);
  RPN& operator=(const RPN& other);
  ~RPN();

  bool evaluate(const std::string& expr, int& result);

 private:
  // Operands pile up here; each operator pops the top two and pushes the result.
  // std::stack keeps its elements in a std::deque unless told otherwise, and
  // ex02 uses std::deque, so this stack is explicitly built on a std::list.
  std::stack<int, std::list<int> > _values;

  bool applyOperator(char op);
};

#endif
