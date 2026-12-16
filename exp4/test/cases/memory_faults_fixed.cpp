// Corrected counterpart of the deliberately faulty evaluation sample.
#include <cstdlib>
static void LeakFixed() {
  char* buffer = static_cast<char*>(std::malloc(64));
  if (!buffer) return;
  buffer[0] = 'A';
  std::free(buffer);
}
static void DoubleFreeFixed() {
  char* buffer = static_cast<char*>(std::malloc(64));
  if (!buffer) return;
  std::free(buffer);
  buffer = nullptr;
  std::free(buffer);  // freeing nullptr is defined and harmless
}
static void NullWriteFixed() {
  char* buffer = nullptr;
  if (buffer) buffer[0] = 'A';
}
int main() { LeakFixed(); DoubleFreeFixed(); NullWriteFixed(); return 0; }
