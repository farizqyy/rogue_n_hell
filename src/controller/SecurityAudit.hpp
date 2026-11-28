#pragma once

#include <string>
#include <vector>

namespace rogue {

// Satu butir pemeriksaan keamanan.
struct SecurityCheck {
  std::string id;
  std::string label;
  bool passed = false;
  std::string detail;
};

// Hasil lengkap audit.
struct SecurityReport {
  std::vector<SecurityCheck> checks;
  bool allPassed() const;
};

// Audit keamanan offline untuk berkas skor dan input pemain. Tidak membuka
// jaringan dan tidak membutuhkan display, sehingga aman dijalankan di CI.
class SecurityAudit {
 public:
  explicit SecurityAudit(std::string scorePath);

  SecurityReport run() const;

 private:
  std::string scorePath_;
};

}  // namespace rogue
