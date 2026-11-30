#include "controller/SecurityAudit.hpp"

#include <cstdlib>
#include <filesystem>
#include <string>
#include <system_error>
#include <utility>

#include "controller/InputValidator.hpp"
#include "core/Exceptions.hpp"
#include "core/FileScoreStore.hpp"

#ifndef _WIN32
#include <sys/stat.h>
#endif

namespace rogue {

namespace {

namespace fs = std::filesystem;

SecurityCheck pathCheck(const std::string& path) {
  SecurityCheck check{"score-path", "score file path", false, ""};
  std::error_code ec;
  const fs::file_status status = fs::symlink_status(fs::path(path), ec);
  if (ec && ec != std::errc::no_such_file_or_directory) {
    check.detail = "cannot inspect path: " + ec.message();
    return check;
  }
  if (ec || !fs::exists(status)) {
    check.passed = true;
    check.detail = "absent; created on first save";
    return check;
  }
  if (fs::is_symlink(status)) {
    check.detail = "path is a symlink";
    return check;
  }
  if (!fs::is_regular_file(status)) {
    check.detail = "path is not a regular file";
    return check;
  }
  check.passed = true;
  check.detail = "regular file";
  return check;
}

SecurityCheck formatCheck(const std::string& path) {
  SecurityCheck check{"score-format", "score file format", false, ""};
  std::error_code ec;
  if (!fs::exists(fs::path(path), ec)) {
    check.passed = true;
    check.detail = "not present; nothing to parse";
    return check;
  }
  try {
    FileScoreStore store(path);
    (void)store.loadStrict();
    check.passed = true;
    check.detail = "parsed without errors";
  } catch (const GameException& error) {
    check.detail = error.what();
  }
  return check;
}

SecurityCheck permissionsCheck(const std::string& path) {
  SecurityCheck check{"score-permissions", "score file permissions", false, ""};
#ifdef _WIN32
  check.passed = true;
  check.detail = "not applicable on Windows";
  return check;
#else
  struct stat info {};
  if (::stat(path.c_str(), &info) != 0) {
    std::error_code ec;
    if (!fs::exists(fs::path(path), ec)) {
      check.passed = true;
      check.detail = "absent; no permissions to audit";
    } else {
      check.detail = "cannot read file permissions";
    }
    return check;
  }
  if ((info.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
    check.detail = "file is group or world writable";
    return check;
  }
  check.passed = true;
  check.detail = "owner-only write";
  return check;
#endif
}

SecurityCheck inputValidationCheck() {
  SecurityCheck check{"input-validation", "player input validation", true,
                      "validators reject invalid input and accept valid input"};
  try {
    (void)InputValidator::validateName("Budi");
  } catch (const GameException&) {
    check.passed = false;
    check.detail = "valid name was rejected";
    return check;
  }
  try {
    (void)InputValidator::validateName("");
    check.passed = false;
    check.detail = "empty name was accepted";
    return check;
  } catch (const InvalidInputException&) {
  }
  try {
    (void)InputValidator::parseSeed("abc");
    check.passed = false;
    check.detail = "non-numeric seed was accepted";
    return check;
  } catch (const InvalidInputException&) {
  }
  return check;
}

SecurityCheck networkModeCheck() {
  SecurityCheck check{"network-mode", "network posture", false, ""};
  const char* mode = std::getenv("ROGUE_N_HELL_NETWORK");
  if (mode == nullptr || *mode == '\0' || std::string(mode) == "offline") {
    check.passed = true;
    check.detail = "offline";
    return check;
  }
  check.detail = "network mode is not audited: " + std::string(mode);
  return check;
}

}  // namespace

SecurityAudit::SecurityAudit(std::string scorePath)
    : scorePath_(std::move(scorePath)) {}

bool SecurityReport::allPassed() const {
  if (checks.empty()) return false;
  for (const SecurityCheck& check : checks) {
    if (!check.passed) return false;
  }
  return true;
}

SecurityReport SecurityAudit::run() const {
  SecurityReport report;
  report.checks.push_back(pathCheck(scorePath_));
  report.checks.push_back(formatCheck(scorePath_));
  report.checks.push_back(permissionsCheck(scorePath_));
  report.checks.push_back(inputValidationCheck());
  report.checks.push_back(networkModeCheck());
  return report;
}

}  // namespace rogue
