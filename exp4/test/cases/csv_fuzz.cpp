#include "campus/database.h"
#include <cassert>
#include <iostream>
#include <iterator>
#include <string>
int main() {
  std::string text((std::istreambuf_iterator<char>(std::cin)), {});
  if (text.size() > 1024) return 0;
  const auto csv = campus::CsvCell(text);
  assert(csv.size() >= 2 && csv.front() == '"' && csv.back() == '"');
  std::string decoded;
  for (std::size_t i = 1; i + 1 < csv.size(); ++i) {
    if (csv[i] == '"') { assert(i + 2 < csv.size() && csv[i + 1] == '"'); ++i; }
    decoded += csv[i];
  }
  const bool risky = !text.empty() && std::string("=+-@\t\r").find(text.front()) != std::string::npos;
  assert(decoded == (risky ? "'" + text : text));
}
