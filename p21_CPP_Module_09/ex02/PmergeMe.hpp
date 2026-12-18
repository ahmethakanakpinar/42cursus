#ifndef PMERGEME_HPP
#define PMERGEME_HPP

#include <cstddef>
#include <deque>
#include <vector>

// Sorts the same sequence with the Ford-Johnson (merge-insertion) algorithm
// on two different containers and compares how long each one takes.
class PmergeMe {
 public:
  PmergeMe();
  PmergeMe(const PmergeMe& other);
  PmergeMe& operator=(const PmergeMe& other);
  ~PmergeMe();

  // Stores argv[1..argc-1] in _vec and _deq. Returns false on invalid input.
  bool parse(int argc, char** argv);

  // Sorts both containers and prints the sequences and the timings.
  void run();

 private:
  std::vector<int> _vec;
  std::deque<int> _deq;

  // --- Ford-Johnson on std::vector ---
  void sortVector(std::vector<int>& v);
  void insertPendVector(std::vector<int>& chain, const std::vector<int>& pend);
  size_t binarySearchVector(const std::vector<int>& chain, int value,
                            size_t hi) const;

  // --- Ford-Johnson on std::deque (twin of the vector version) ---
  void sortDeque(std::deque<int>& d);
  void insertPendDeque(std::deque<int>& chain, const std::deque<int>& pend);
  size_t binarySearchDeque(const std::deque<int>& chain, int value,
                           size_t hi) const;
};

#endif
