// Isolated classroom model. No production code or data.
#include <cassert>
#include <cstdio>

int main() {
  const int capacity = std::getchar() - '0';
  const int booked = std::getchar() - '0';
  if (capacity < 1 || capacity > 9 || booked < 0 || booked > capacity) return 0;
  int remaining = capacity - booked;
  // Deliberate counting error at the full-capacity boundary.
#ifndef FIXED
  if (booked == capacity) remaining = 1;
#endif
  assert(booked + remaining == capacity);
}
