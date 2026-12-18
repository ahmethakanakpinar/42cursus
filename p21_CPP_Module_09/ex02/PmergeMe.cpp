#include "PmergeMe.hpp"

#include <sys/time.h>

#include <cctype>
#include <climits>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>

// Current wall-clock time in microseconds. <chrono> is C++11 and cannot be
// used here; std::clock() would measure CPU time rather than elapsed time.
static double nowMicroseconds() {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return static_cast<double>(tv.tv_sec) * 1000000.0 +
         static_cast<double>(tv.tv_usec);
}

// Is the token a valid positive integer? Only digits are accepted, so "-1",
// "+5", "abc" and "3.5" are all rejected. Values above INT_MAX are caught here.
static bool parseNumber(const char* token, int& value) {
  std::string s(token);
  if (s.empty()) {
    return false;
  }
  for (size_t i = 0; i < s.size(); ++i) {
    if (!std::isdigit(static_cast<unsigned char>(s[i]))) {
      return false;
    }
  }

  std::istringstream iss(s);
  long parsed = 0;
  iss >> parsed;
  if (iss.fail() || !iss.eof() || parsed > INT_MAX) {
    return false;
  }

  value = static_cast<int>(parsed);
  return true;
}

PmergeMe::PmergeMe() : _vec(), _deq() {}

PmergeMe::PmergeMe(const PmergeMe& other) : _vec(other._vec), _deq(other._deq) {}

PmergeMe& PmergeMe::operator=(const PmergeMe& other) {
  if (this != &other) {
    _vec = other._vec;
    _deq = other._deq;
  }
  return *this;
}

PmergeMe::~PmergeMe() {}

// Every number goes into both containers. Duplicates are KEPT, because the
// output must contain exactly as many elements as the input.
bool PmergeMe::parse(int argc, char** argv) {
  if (argc < 2) {
    return false;
  }

  for (int i = 1; i < argc; ++i) {
    int value = 0;
    if (!parseNumber(argv[i], value)) {
      return false;
    }
    _vec.push_back(value);
    _deq.push_back(value);
  }
  return true;
}

// Returns the index in chain[0, hi) where value has to be inserted.
// Classic binary search: the range is halved at every step, O(log n) comparisons.
size_t PmergeMe::binarySearchVector(const std::vector<int>& chain, int value,
                                    size_t hi) const {
  size_t lo = 0;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    if (chain[mid] < value) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  return lo;
}

// pend[i] is the smaller value that was paired with chain[i].
// b1 is known to be no larger than a1, so it goes to the front without a search.
// The rest are inserted in Jacobsthal order: this order keeps every search
// range within 2^k - 1 elements, the most that k comparisons can handle, so
// the number of comparisons stays minimal.
void PmergeMe::insertPendVector(std::vector<int>& chain,
                                const std::vector<int>& pend) {
  size_t m = pend.size();
  if (m == 0) {
    return;
  }

  chain.insert(chain.begin(), pend[0]);

  // pos[i] is the CURRENT index of a_i in the chain. b_i always ends up to the
  // left of a_i, so this index is the upper bound of b_i's search.
  std::vector<size_t> pos(m);
  for (size_t i = 0; i < m; ++i) {
    pos[i] = i + 1;
  }

  // Jacobsthal numbers: 1, 3, 5, 11, 21, 43...  t(k+1) = t(k) + 2*t(k-1)
  size_t prev = 1;
  size_t curr = 3;
  while (prev < m) {
    size_t last = curr < m ? curr : m;
    for (size_t k = last; k > prev; --k) {  // each group is walked backwards
      size_t i = k - 1;
      size_t p = binarySearchVector(chain, pend[i], pos[i]);
      chain.insert(chain.begin() + static_cast<ptrdiff_t>(p), pend[i]);
      for (size_t j = 0; j < m; ++j) {
        if (pos[j] >= p) {
          ++pos[j];
        }
      }
    }
    size_t next = curr + 2 * prev;
    prev = curr;
    curr = next;
  }
}

// Ford-Johnson (merge-insertion):
//   1) pair the elements up and find the larger value of each pair
//   2) sort the larger values with the SAME algorithm (recursion)
//   3) reattach every sorted larger value to its partner
//   4) insert the smaller values into the chain by binary search, in
//      Jacobsthal order
void PmergeMe::sortVector(std::vector<int>& v) {
  if (v.size() < 2) {
    return;
  }

  bool hasOdd = (v.size() % 2 != 0);
  int odd = hasOdd ? v.back() : 0;

  // 1) (larger, smaller) pairs
  std::vector<std::pair<int, int> > pairs;
  for (size_t i = 0; i + 1 < v.size(); i += 2) {
    if (v[i] > v[i + 1]) {
      pairs.push_back(std::make_pair(v[i], v[i + 1]));
    } else {
      pairs.push_back(std::make_pair(v[i + 1], v[i]));
    }
  }

  // 2) The larger values form the main chain; sort it recursively
  std::vector<int> chain;
  for (size_t i = 0; i < pairs.size(); ++i) {
    chain.push_back(pairs[i].first);
  }
  sortVector(chain);

  // 3) Sorting split the pairs up; give every larger value its partner back.
  //    Its slot in the chain is found by binary search; if that slot is
  //    already taken (the same value appears more than once), step right.
  std::vector<int> pend(pairs.size(), 0);
  std::vector<bool> taken(chain.size(), false);
  for (size_t j = 0; j < pairs.size(); ++j) {
    size_t k = binarySearchVector(chain, pairs[j].first, chain.size());
    while (taken[k]) {
      ++k;
    }
    taken[k] = true;
    pend[k] = pairs[j].second;
  }

  // 4) Insert the smaller values
  insertPendVector(chain, pend);

  // 5) With an odd count, the leftover element has no partner: it is
  //    searched for in the whole chain
  if (hasOdd) {
    size_t p = binarySearchVector(chain, odd, chain.size());
    chain.insert(chain.begin() + static_cast<ptrdiff_t>(p), odd);
  }

  v = chain;
}

// Everything below is the std::deque twin of the three functions above. The
// subject advises implementing the algorithm separately for each container,
// so they were not merged into one template; the duplication is deliberate.

size_t PmergeMe::binarySearchDeque(const std::deque<int>& chain, int value,
                                   size_t hi) const {
  size_t lo = 0;
  while (lo < hi) {
    size_t mid = lo + (hi - lo) / 2;
    if (chain[mid] < value) {
      lo = mid + 1;
    } else {
      hi = mid;
    }
  }
  return lo;
}

void PmergeMe::insertPendDeque(std::deque<int>& chain,
                               const std::deque<int>& pend) {
  size_t m = pend.size();
  if (m == 0) {
    return;
  }

  chain.push_front(pend[0]);

  std::deque<size_t> pos(m);
  for (size_t i = 0; i < m; ++i) {
    pos[i] = i + 1;
  }

  size_t prev = 1;
  size_t curr = 3;
  while (prev < m) {
    size_t last = curr < m ? curr : m;
    for (size_t k = last; k > prev; --k) {
      size_t i = k - 1;
      size_t p = binarySearchDeque(chain, pend[i], pos[i]);
      chain.insert(chain.begin() + static_cast<ptrdiff_t>(p), pend[i]);
      for (size_t j = 0; j < m; ++j) {
        if (pos[j] >= p) {
          ++pos[j];
        }
      }
    }
    size_t next = curr + 2 * prev;
    prev = curr;
    curr = next;
  }
}

void PmergeMe::sortDeque(std::deque<int>& d) {
  if (d.size() < 2) {
    return;
  }

  bool hasOdd = (d.size() % 2 != 0);
  int odd = hasOdd ? d.back() : 0;

  std::deque<std::pair<int, int> > pairs;
  for (size_t i = 0; i + 1 < d.size(); i += 2) {
    if (d[i] > d[i + 1]) {
      pairs.push_back(std::make_pair(d[i], d[i + 1]));
    } else {
      pairs.push_back(std::make_pair(d[i + 1], d[i]));
    }
  }

  std::deque<int> chain;
  for (size_t i = 0; i < pairs.size(); ++i) {
    chain.push_back(pairs[i].first);
  }
  sortDeque(chain);

  std::deque<int> pend(pairs.size(), 0);
  std::deque<bool> taken(chain.size(), false);
  for (size_t j = 0; j < pairs.size(); ++j) {
    size_t k = binarySearchDeque(chain, pairs[j].first, chain.size());
    while (taken[k]) {
      ++k;
    }
    taken[k] = true;
    pend[k] = pairs[j].second;
  }

  insertPendDeque(chain, pend);

  if (hasOdd) {
    size_t p = binarySearchDeque(chain, odd, chain.size());
    chain.insert(chain.begin() + static_cast<ptrdiff_t>(p), odd);
  }

  d = chain;
}

void PmergeMe::run() {
  std::cout << "Before:";
  for (size_t i = 0; i < _vec.size(); ++i) {
    std::cout << " " << _vec[i];
  }
  std::cout << std::endl;

  // The copy is part of the measured time: the subject says the data
  // management counts as well as the sorting.
  double start = nowMicroseconds();
  std::vector<int> v(_vec);
  sortVector(v);
  double vectorTime = nowMicroseconds() - start;

  start = nowMicroseconds();
  std::deque<int> d(_deq);
  sortDeque(d);
  double dequeTime = nowMicroseconds() - start;

  std::cout << "After:";
  for (size_t i = 0; i < v.size(); ++i) {
    std::cout << " " << v[i];
  }
  std::cout << std::endl;

  std::cout << std::fixed << std::setprecision(5);
  std::cout << "Time to process a range of " << _vec.size()
            << " elements with std::vector : " << vectorTime << " us"
            << std::endl;
  std::cout << "Time to process a range of " << _deq.size()
            << " elements with std::deque : " << dequeTime << " us"
            << std::endl;
}
