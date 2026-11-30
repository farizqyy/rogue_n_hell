// Tes SecurityAudit: path skor, format, izin berkas, validasi input, dan
// postur jaringan. Tidak memerlukan jendela maupun display.
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "check.hpp"
#include "controller/SecurityAudit.hpp"

#ifndef _WIN32
#include <sys/stat.h>
#endif

using namespace rogue;
namespace fs = std::filesystem;

namespace {

fs::path tempPath(const std::string& name) {
  return fs::temp_directory_path() / ("rogue_security_" + name);
}

void writeValid(const fs::path& path) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out << "12|Budi|Gelar\n";
}

const SecurityCheck* findCheck(const SecurityReport& report,
                               const std::string& id) {
  for (const SecurityCheck& check : report.checks) {
    if (check.id == id) return &check;
  }
  return nullptr;
}

bool passed(const SecurityReport& report, const std::string& id) {
  const SecurityCheck* check = findCheck(report, id);
  return check != nullptr && check->passed;
}

void clearNetworkMode() {
#ifdef _WIN32
  _putenv_s("ROGUE_N_HELL_NETWORK", "");
#else
  unsetenv("ROGUE_N_HELL_NETWORK");
#endif
}

void setNetworkMode(const char* value) {
#ifdef _WIN32
  _putenv_s("ROGUE_N_HELL_NETWORK", value);
#else
  setenv("ROGUE_N_HELL_NETWORK", value, 1);
#endif
}

void testSafeFilePasses() {
  clearNetworkMode();
  const fs::path file = tempPath("safe.txt");
  fs::remove(file);
  writeValid(file);

  const SecurityReport report = SecurityAudit(file.string()).run();
  CHECK_EQ(report.checks.size(), static_cast<std::size_t>(5));
  CHECK(report.allPassed());
  CHECK(passed(report, "score-path"));
  CHECK(passed(report, "score-format"));
  CHECK(passed(report, "score-permissions"));
  CHECK(passed(report, "input-validation"));
  CHECK(passed(report, "network-mode"));
  fs::remove(file);
}

void testMissingFileIsSafe() {
  clearNetworkMode();
  const fs::path file = tempPath("missing.txt");
  fs::remove(file);
  const SecurityReport report = SecurityAudit(file.string()).run();
  CHECK(report.allPassed());
}

void testDirectoryPathFails() {
  clearNetworkMode();
  const fs::path dir = tempPath("dir");
  fs::remove_all(dir);
  fs::create_directories(dir);
  const SecurityReport report = SecurityAudit(dir.string()).run();
  CHECK(!report.allPassed());
  CHECK(!passed(report, "score-path"));
  fs::remove_all(dir);
}

void testCorruptFormatFails() {
  clearNetworkMode();
  const fs::path file = tempPath("corrupt.txt");
  {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << "bukan skor\n";
  }
  const SecurityReport report = SecurityAudit(file.string()).run();
  CHECK(!passed(report, "score-format"));
  fs::remove(file);
}

// Satu baris rusak di antara baris sah tetap harus gagal audit (mode ketat).
void testSingleCorruptLineFailsAudit() {
  clearNetworkMode();
  const fs::path file = tempPath("one_bad_line.txt");
  {
    std::ofstream out(file, std::ios::binary | std::ios::trunc);
    out << "12|Budi|Gelar\nbaris rusak\n30|Sari|Gelar\n";
  }
  const SecurityReport report = SecurityAudit(file.string()).run();
  CHECK(!passed(report, "score-format"));
  fs::remove(file);
}

void testNetworkModeMustBeOffline() {
  const fs::path file = tempPath("network.txt");
  fs::remove(file);

  setNetworkMode("online");
  SecurityReport online = SecurityAudit(file.string()).run();
  CHECK(!passed(online, "network-mode"));

  setNetworkMode("offline");
  SecurityReport offline = SecurityAudit(file.string()).run();
  CHECK(offline.allPassed());

  clearNetworkMode();
}

#ifndef _WIN32
void testSymlinkFails() {
  clearNetworkMode();
  const fs::path target = tempPath("target.txt");
  const fs::path link = tempPath("link.txt");
  fs::remove(target);
  fs::remove(link);
  writeValid(target);
  fs::create_symlink(target, link);

  const SecurityReport report = SecurityAudit(link.string()).run();
  CHECK(!passed(report, "score-path"));
  fs::remove(link);
  fs::remove(target);
}

void testWorldWritableFails() {
  clearNetworkMode();
  const fs::path file = tempPath("writable.txt");
  fs::remove(file);
  writeValid(file);
  ::chmod(file.c_str(), S_IRUSR | S_IWUSR | S_IWGRP | S_IWOTH);

  const SecurityReport report = SecurityAudit(file.string()).run();
  CHECK(!passed(report, "score-permissions"));
  fs::remove(file);
}
#endif

}  // namespace

int main() {
  testSafeFilePasses();
  testMissingFileIsSafe();
  testDirectoryPathFails();
  testCorruptFormatFails();
  testSingleCorruptLineFailsAudit();
  testNetworkModeMustBeOffline();
#ifndef _WIN32
  testSymlinkFails();
  testWorldWritableFails();
#endif
  return check_summary();
}
