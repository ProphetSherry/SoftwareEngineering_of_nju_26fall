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
      const auto versions = f.service.Versions(f.event);
      Check(!versions.empty(), "version missing");
      Check(Value(versions.front(), "snapshot").find("UNASSIGNED_LOCATION_MARKER") != std::string::npos,
            "candidate not reproduced: no unassigned-session content");
      std::cout << "LLM-01 REPRODUCED: checker Sessions=1, Versions snapshot exposes unassigned session location and full event configuration\n";
      f.Login("p1");
      const auto first = f.service.Register(f.ticket, RequestId());
      f.now += 1801;
      f.Login("p2");
      const auto second = f.service.Register(f.ticket, RequestId());
      Check(Value(f.service.Registrations().front(), "status") == "waiting", "candidate not reproduced: new registration not waiting");
      f.Login("owner");
      const auto before = f.service.Registrations(f.event);
      Check(before.size() == 2 && Value(before.front(), "id") == first && Value(before.front(), "status") == "pending", "expired record already released");
      f.service.Tick();
      const auto after = f.service.Registrations(f.event);
      Check(Value(after[0], "status") == "cancelled" && Value(after[1], "id") == second && Value(after[1], "status") == "pending", "Tick did not recover states");
      std::cout << "LLM-02 REPRODUCED: at payment_due+1 expired=pending,new=waiting; after Tick expired=cancelled,new=pending\n";
    }
    {
      Fixture f((dir/"export.db").string());
      f.Login("owner");
      f.service.ExportCsv(f.event, f.path);
      std::ifstream input(f.path, std::ios::binary);
      std::string prefix(3, '\0');
      input.read(prefix.data(), 3);
      Check(prefix == "\xEF\xBB\xBF", "candidate not reproduced: database header intact");
      std::cout << "LLM-03 REPRODUCED: ExportCsv returned success with destination=active database; database header replaced by CSV UTF-8 BOM\n";
    }
    {
      Fixture f((dir/"backup.db").string());
      const auto backup = f.path + ".daily-" + campus::TimeText(f.now).substr(0,10) + ".bak";
      { std::ofstream empty(backup); }
      f.service.Tick();
      Check(std::filesystem::file_size(backup) == 0, "candidate not reproduced: invalid backup replaced");
      f.service.Tick();
      Check(std::filesystem::file_size(backup) == 0, "second Tick repaired invalid backup");
      std::cout << "LLM-04 REPRODUCED: preexisting 0-byte daily backup remains 0 bytes after two successful Tick calls\n";
    }
    std::cout << "4/4 candidate behaviors reproduced; application source unchanged\n";
    return 0;
  } catch (const std::exception& e) { std::cerr << "PROBE FAILED: " << e.what() << '\n'; return 1; }
}
