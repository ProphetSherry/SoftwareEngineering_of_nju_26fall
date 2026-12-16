// Deliberate faults for tools/evaluate-memory.sh only. Never link into the app.
#include <cstdlib>

static void Leak() {
  char* buffer = static_cast<char*>(std::malloc(64));
  if (!buffer) return;
  buffer[0] = 'A';
}

static void DoubleFree() {
  char* buffer = static_cast<char*>(std::malloc(64));
  if (!buffer) return;
  std::free(buffer);
  std::free(buffer);
}

static void NullWrite() {
  char* buffer = nullptr;
  buffer[0] = 'A';
}

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  switch (argv[1][0]) {
    case '1': Leak(); break;
    case '2': DoubleFree(); break;
    case '3': NullWrite(); break;
    default: return 2;
  }
}
