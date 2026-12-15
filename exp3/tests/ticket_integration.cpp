#include "campus/service.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
using campus::RequestId;
using campus::Value;

void Check(bool ok, const std::string& label) {
  if (!ok) throw std::runtime_error(label);
  std::cout << "PASS " << label << '\n';
}

template <typename Operation>
void Reject(Operation operation, const std::string& expected) {
  try {
    operation();
  } catch (const campus::Error& error) {
    if (error.what() == expected) return;
    throw;
  }
  throw std::runtime_error("Expected rejection: " + expected);
}

campus::Row Only(const campus::Rows& rows) {
  if (rows.size() != 1) throw std::runtime_error("Expected exactly one record");
  return rows.front();
}

void Run(const std::string& directory) {
  const auto path = directory + "/tickets.db";
  const auto csv = directory + "/list.csv";
  std::int64_t now = 1900000000;
  const auto start = now + 7200;
  const auto clock = [&] { return now; };
  const std::string password = "TestPass2026!";
  std::string event, session, ticket, registration;
  {
    campus::Service app(path, clock);
    app.Bootstrap("admin", password);
    app.Login("admin", password);
    app.CreateUser("owner", "社团", "organizer", password, RequestId());
    app.CreateUser("student", "李同学", "participant", password, RequestId());
    const auto gate = app.CreateUser("gate", "检票员", "checker", password, RequestId());
    app.Login("owner", password);
    event = app.CreateEvent("音乐会", "文艺", "校园音乐会", RequestId());
    session = app.AddSession(event, {"晚场", "礼堂", now + 3600, start, start + 3600, 1},
                             RequestId());
    ticket = app.AddTicket(session, "普通票", 2000, 1, {"A01"}, RequestId());
    const auto review = app.Submit(event, RequestId());
    app.Login("student", password);
    Check(app.Events().empty(), "participant cannot see unapproved event");
    app.Login("admin", password);
    app.Decide(review, true, "通过", RequestId());
    app.Assign(session, gate, false, RequestId());
    app.Login("student", password);
    Check(Value(Only(app.Events()), "id") == event &&
              Value(Only(app.Sessions(event)), "id") == session &&
              Value(Only(app.Tickets(session)), "id") == ticket,
          "approved event, session and ticket visible");
    registration = app.Register(ticket, RequestId());
    app.Login("owner", password);
    auto order = [&] { return Only(app.Registrations(event)); };
    const auto pending = order();
    Check(Value(pending, "id") == registration && Value(pending, "status") == "pending",
          "participant order visible to organizer as pending");
    Reject([&] { app.Receive(registration, 1999, RequestId()); }, "实收金额应等于票价（分）");
    Check(order() == pending, "underpayment rejected with unchanged registration and receipts");
    app.Receive(registration, 2000, RequestId());
    Check(Value(order(), "status") == "registered" && Value(order(), "received") == "2000",
          "exact payment confirms registration");
    now = start - 3600;
    app.Tick();
    Check(Value(order(), "seat") == "A01", "scheduler assigns seat at deadline");
    app.Login("gate", password);
    now = start - 1;
    Reject([&] { app.CheckIn(registration, RequestId()); }, "请求失败");
    Check(Value(Only(app.Registrations()), "status") == "registered", "early check-in rejected");
    now = start;
    app.CheckIn(registration, RequestId());
    ++now;
    Reject([&] { app.CheckIn(registration, RequestId()); }, "请求失败");
    const auto checked = Only(app.Registrations());
    Check(Value(checked, "status") == "checked" && !checked.count("received"),
          "check-in accepted at start, duplicate rejected, payment hidden from checker");
  }
  campus::Service reopened(path, clock);
  reopened.Login("owner", password);
  const auto row = Only(reopened.Registrations(event));
  Check(Value(row, "id") == registration && Value(row, "checked_at") == std::to_string(start),
        "first check-in time survives database reopen");
  const auto stats = Only(reopened.Statistics(event));
  Check(Value(stats, "id") == ticket && Value(stats, "checked") == "1" &&
            Value(stats, "occupied") == "1" && Value(stats, "remaining") == "0",
        "statistics count one checked seat");
  reopened.ExportCsv(event, csv, session, ticket, "checked");
  std::ifstream input(csv, std::ios::binary);
  std::string header, data, extra;
  const auto expected = "\"" + registration +
      "\",\"李同学\",\"晚场\",\"普通票\",\"A01\",\"已签到\",\"2000\",\"0\",\"0\",\"" +
      campus::TimeText(start) + "\"\r";
  Check(std::getline(input, header) && std::getline(input, data) && data == expected &&
            !std::getline(input, extra),
        "filtered CSV contains exactly the original paid and checked order");
}
}  // namespace

int main() {
  const auto dir = std::filesystem::temp_directory_path() / ("ticket-flow-" + RequestId());
  if (!std::filesystem::create_directory(dir)) return 1;
  int result = 0;
  try {
    Run(dir.string());
  } catch (const std::exception& error) {
    std::cerr << "FAIL " << error.what() << '\n';
    result = 1;
  }
  std::filesystem::remove_all(dir);
  return result;
}
