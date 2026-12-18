#ifndef BITCOINEXCHANGE_HPP
#define BITCOINEXCHANGE_HPP

#include <map>
#include <string>

// Holds the Bitcoin exchange rate database and evaluates "date | value" lines.
class BitcoinExchange {
 public:
  BitcoinExchange();
  BitcoinExchange(const BitcoinExchange& other);
  BitcoinExchange& operator=(const BitcoinExchange& other);
  ~BitcoinExchange();

  // Reads data.csv into _rates. Returns false if the file cannot be opened.
  bool loadDatabase(const std::string& path);

  // Evaluates one line of the input file and prints the result or an error.
  void processLine(const std::string& line) const;

 private:
  // Key: "YYYY-MM-DD", value: that day's rate. std::map keeps its keys sorted
  // (and these dates sort correctly as strings), so the closest earlier date
  // is found in O(log n).
  std::map<std::string, double> _rates;

  bool findRate(const std::string& date, double& rate) const;
};

#endif
