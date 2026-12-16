#include "campus/service.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

using campus::RequestId;
using campus::Value;
void Check(bool condition, const std::string& message) {
  if (!condition) throw std::runtime_error(message);
}
struct Fixture {
  std::int64_t now = 1900000000;
  std::string path;
  campus::Service service;
  std::string event, session, ticket, checker;
  explicit Fixture(const std::string& file) : path(file), service(file, [this] { return now; }) {
    service.Bootstrap("admin", "TestPass2026!");
    Login("admin");
    service.CreateUser("owner", "owner", "organizer", "TestPass2026!", RequestId());
    checker = service.CreateUser("checker", "checker", "checker", "TestPass2026!", RequestId());
    for (const auto& p : {"p1", "p2"})
      service.CreateUser(p, p, "participant", "TestPass2026!", RequestId());
    Login("owner");
    event = service.CreateEvent("test", "test", "test", RequestId());
    session = service.AddSession(event, {"assigned", "public", now+3600, now+7200, now+10800, 1}, RequestId());
    ticket = service.AddTicket(session, "paid", 100, 1, {"A01"}, RequestId());
    const auto other = service.AddSession(event, {"unassigned", "UNASSIGNED_LOCATION_MARKER", now+3600, now+7200, now+10800, 1}, RequestId());
    service.AddTicket(other, "unassigned-price", 777, 1, {"B01"}, RequestId());
    const auto review = service.Submit(event, RequestId());
    Login("admin");
    service.Decide(review, true, "ok", RequestId());
    service.Assign(session, checker, false, RequestId());
  }
  void Login(const std::string& name) { service.Login(name, "TestPass2026!"); }
};
int main(int argc, char** argv) {
  try {
    Check(argc == 2, "temporary directory required");
    const std::filesystem::path dir(argv[1]);
    Check(std::filesystem::is_directory(dir), "directory does not exist");
    {
      Fixture f((dir/"access.db").string());
      f.Login("checker");
      Check(f.service.Sessions(f.event).size() == 1, "control: only assigned session should be visible");
      bool rejected = false;
      try { f.service.Versions(f.event); } catch (const campus::Error&) { rejected = true; }
      Check(rejected, "unassigned configuration must not be exposed through versions");
      std::cout << "PASS R01 checker cannot read complete version snapshots\n";
      f.Login("p1");
      const auto first = f.service.Register(f.ticket, RequestId());
      f.now += 1801;
      f.Login("p2");
      const auto second = f.service.Register(f.ticket, RequestId());
      Check(Value(f.service.Registrations().front(), "status") == "pending", "expired slot must be available without Tick");
      f.Login("owner");
      const auto after = f.service.Registrations(f.event);
      Check(Value(after[0], "id") == first && Value(after[0], "status") == "cancelled" &&
            Value(after[1], "id") == second && Value(after[1], "status") == "pending", "expiry and admission must commit together");
      std::cout << "PASS R02 expiry releases capacity before admission without Tick\n";
    }
    {
      Fixture f((dir/"export.db").string());
      f.Login("owner");
      int refused = 0;
      for (const auto& destination : {f.path, f.path + "-wal", f.path + "-shm"}) {
        try { f.service.ExportCsv(f.event, destination); } catch (const campus::Error&) { ++refused; }
      }
      const auto alias = (dir/"db-hardlink.csv").string();
      std::filesystem::create_hard_link(f.path, alias);
      try { f.service.ExportCsv(f.event, alias); } catch (const campus::Error&) { ++refused; }
      const auto symbolic = (dir/"db-symlink.csv").string();
      std::filesystem::create_symlink(f.path, symbolic);
      try { f.service.ExportCsv(f.event, symbolic); } catch (const campus::Error&) { ++refused; }
      Check(refused == 5, "all database aliases and sidecars must be rejected");
      f.Login("admin");
      f.service.CheckIntegrity();
      std::cout << "PASS R03 five protected paths rejected; database integrity preserved\n";
    }
    {
      Fixture f((dir/"backup.db").string());
      const auto backup = f.path + ".daily-" + campus::TimeText(f.now).substr(0,10) + ".bak";
      { std::ofstream empty(backup); }
      f.service.Tick();
      Check(std::filesystem::file_size(backup) > 0, "invalid backup must be replaced");
      const auto size = std::filesystem::file_size(backup);
      f.service.Tick();
      Check(std::filesystem::file_size(backup) == size, "valid daily backup must remain stable");
      campus::Service restored(backup, [&f] { return f.now; });
      restored.Login("admin", "TestPass2026!");
      restored.CheckIntegrity();
      std::cout << "PASS R04 zero-byte backup repaired, reopened and integrity checked\n";
    }
    std::cout << "4/4 fixed behaviors verified\n";
    return 0;
  } catch (const std::exception& e) { std::cerr << "PROBE FAILED: " << e.what() << '\n'; return 1; }
}
