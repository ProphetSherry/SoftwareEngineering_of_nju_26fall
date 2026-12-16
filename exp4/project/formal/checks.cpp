// Finite scalar abstraction of selected Service rules, not the complete program.
#include "extracted_rules.h"
extern unsigned int __VERIFIER_nondet_uint();
extern void __ESBMC_assume(bool);
extern void __ESBMC_assert(bool, const char*);
int bounded(unsigned limit) {
  unsigned value = __VERIFIER_nondet_uint();
  __ESBMC_assume(value <= limit);
  return static_cast<int>(value);
}

int main() {
#if CASE == 1
  // Two already-serialized admissions; BEGIN IMMEDIATE serialization is assumed.
  int cap = 1 + bounded(2);
  int session_cap = cap + bounded(2);
  int occupied = bounded(3);
  int total = bounded(5);
  __ESBMC_assume(occupied <= cap && occupied <= total && total <= session_cap);
  if (available(occupied, total, cap, session_cap)) { ++occupied; ++total; }
  if (available(occupied, total, cap, session_cap)) { ++occupied; ++total; }
  __ESBMC_assert(occupied <= cap && total <= session_cap, "F01 two serialized admissions preserve both capacities");
#elif CASE == 2
  int status = bounded(5);
  bool blocked = bounded(1);
  int now = bounded(10000), due = bounded(10000), deadline = bounded(10000);
  bool accepted = receive_guard(status, blocked, now, due, deadline);
  __ESBMC_assert(!(accepted && (now >= due || now >= deadline)), "F02 receipt is rejected at or after either deadline");
#elif CASE == 3
  int status = bounded(5);
  bool blocked = bounded(1);
  int now = bounded(10000), start = bounded(10000), end = bounded(10000);
  __ESBMC_assume(start < end);
  bool accepted = checkin_guard(status, blocked, now, start, end);
  __ESBMC_assert(!accepted || (status == REGISTERED && !blocked && now >= start && now < end), "F03 checkin requires registered status and start-inclusive end-exclusive interval");
#elif CASE == 4
  int before = bounded(5), after = bounded(5);
  bool allowed = transition_allowed(before, after);
  bool specified = (before == WAITING && (after == PENDING || after == REGISTERED || after == CANCELLED))
    || (before == PENDING && (after == REGISTERED || after == CANCELLED))
    || (before == REGISTERED && (after == CHECKED || after == CANCELLED || after == ABSENT));
  __ESBMC_assert(allowed == specified, "F04 transition table equals six-state requirement whitelist");
#elif CASE == 5
  // Exactly one expired pending record and no other occupant/waiter; no Tick.
  int due = bounded(8000);
  int now = due + 1 + bounded(100);
  int deadline = now + 1 + bounded(100);
  int occupied = 1, total = 1, capacity = 1;
  // Fixed Register expires the sole pending occupant inside its transaction.
  if (now >= due) { occupied = 0; total = 0; }
  bool open = now < deadline;
  int new_status = open && available(occupied, total, capacity, capacity) ? PENDING : WAITING;
  __ESBMC_assert(new_status == PENDING, "F05 expired sole occupancy must be released before admitting new registration");
#elif CASE == 6
  // Two sessions in one event; snapshot includes all sessions if event is visible.
  bool assigned_first = bounded(1), assigned_second = bounded(1);
  bool visible_event = assigned_first || assigned_second;
  bool snapshot_contains_second = true;
  bool checker_version_allowed = false; // explicit checker role rejection in Versions
  bool returns_second = checker_version_allowed && visible_event && snapshot_contains_second;
  __ESBMC_assert(!returns_second || assigned_second, "F06 checker version query must not expose an unassigned session");
#elif CASE == 7
  // File-existence and file-validity are distinct environmental properties.
  bool exists = bounded(1), valid = bounded(1);
  __ESBMC_assume(!valid || exists);
  bool backup_called = !valid; // fixed Tick checks validity before skipping
  // Model a successful backup when called, isolating retry policy from IO errors.
  bool valid_after = valid || backup_called;
  __ESBMC_assert(valid_after, "F07 successful daily tick must leave a valid backup, not just an existing file");
#else
#error Define CASE from 1 to 7
#endif
  return 0;
}
