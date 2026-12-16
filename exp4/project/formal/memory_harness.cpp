#define main sample_main
#include "../tests/memory_faults.cpp"
#undef main
int main() {
  char program[] = "sample";
  char selection[] = {static_cast<char>('0' + MODE), '\0'};
  char* arguments[] = {program, selection};
  return sample_main(2, arguments);
}
