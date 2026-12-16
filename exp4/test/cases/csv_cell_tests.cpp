#include "campus/database.h"

#include <iomanip>
#include <iostream>
#include <string>

int main() {
  struct Case {
    const char* name;
    std::string input;
    std::string expected;
  };
  const std::string long_field(4096, 'x');
  const Case cases[] = {
      {"empty", "", "\"\""},
      {"single", "a", "\"a\""},
      {"utf8", "校园活动", "\"校园活动\""},
      {"comma", "a,b", "\"a,b\""},
      {"quote", "\"", std::string(4, '"')},
      {"adjacent_quotes", "\"\"", std::string(6, '"')},
      {"mixed", "a,\"b\"", "\"a,\"\"b\"\"\""},
      {"embedded_crlf", "a\r\nb", "\"a\r\nb\""},
      {"equals_only", "=", "\"'=\""},
      {"plus", "+1", "\"'+1\""},
      {"minus", "-1", "\"'-1\""},
      {"at", "@x", "\"'@x\""},
      {"tab", "\tx", "\"'\tx\""},
      {"carriage_return", "\rx", "\"'\rx\""},
      {"internal_equals", "x=y", "\"x=y\""},
      {"already_prefixed", "'=1", "\"'=1\""},
      {"formula_quotes", "=\"x\"", "\"'=\"\"x\"\"\""},
      {"long_field", long_field, "\"" + long_field + "\""},
  };
  int failed = 0;
  for (const auto& test : cases) {
    const auto actual = campus::CsvCell(test.input);
    if (actual != test.expected) {
      ++failed;
      std::cerr << "FAIL " << test.name << " expected " << std::quoted(test.expected)
                << " got " << std::quoted(actual) << '\n';
    } else {
      std::cout << "PASS " << test.name << '\n';
    }
  }
  return failed == 0 ? 0 : 1;
}
