#include "core/FileScoreStore.hpp"

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <utility>

#include "core/Exceptions.hpp"

namespace rogue {

namespace {

constexpr std::size_t kMaxScoreDigits = 9;

// Skor: tanda minus opsional, lalu 1..9 digit.
int parseScore(const std::string& text) {
  std::size_t i = 0;
  bool negative = false;
  if (!text.empty() && text[0] == '-') {
    negative = true;
    i = 1;
  }
  const std::size_t digits = text.size() - i;
  if (digits == 0 || digits > kMaxScoreDigits) {
    throw ScoreFileException("Score file is corrupt: invalid score.");
  }
  int value = 0;
  for (; i < text.size(); ++i) {
    if (text[i] < '0' || text[i] > '9') {
      throw ScoreFileException("Score file is corrupt: score is not a number.");
    }
    value = value * 10 + (text[i] - '0');
  }
  return negative ? -value : value;
}

ScoreEntry parseLine(const std::string& line) {
  const std::size_t first = line.find('|');
  const std::size_t second =
      (first == std::string::npos) ? std::string::npos : line.find('|', first + 1);
  if (first == std::string::npos || second == std::string::npos) {
    throw ScoreFileException("Score file is corrupt: bad line format.");
  }
  ScoreEntry entry;
  entry.score = parseScore(line.substr(0, first));
  entry.name = line.substr(first + 1, second - first - 1);
  entry.title = line.substr(second + 1);  // sisa baris, boleh memuat '|'
  return entry;
}

bool hasLineBreak(const std::string& text) {
  return text.find('\n') != std::string::npos ||
         text.find('\r') != std::string::npos;
}

}  // namespace

FileScoreStore::FileScoreStore(std::string path) : path_(std::move(path)) {}

std::vector<ScoreEntry> FileScoreStore::readEntries(bool strict) {
  std::error_code ec;
  const std::filesystem::path path(path_);
  if (!std::filesystem::exists(path, ec)) {
    if (ec) throw ScoreFileException("Score file cannot be read: " + ec.message());
    return {};  // belum ada skor
  }
  if (!std::filesystem::is_regular_file(path, ec)) {
    throw ScoreFileException("Score file cannot be read.");
  }

  std::ifstream in(path, std::ios::binary);
  if (!in.is_open()) {
    throw ScoreFileException("Score file cannot be opened.");
  }

  std::vector<ScoreEntry> entries;
  std::string line;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();  // CRLF
    if (line.empty()) continue;
    try {
      entries.push_back(parseLine(line));
    } catch (const ScoreFileException&) {
      if (strict) throw;
      // Mode toleran: baris rusak dilewati agar papan skor tetap jalan.
    }
  }
  if (in.bad()) {
    throw ScoreFileException("Score file read failed.");
  }
  return entries;
}

std::vector<ScoreEntry> FileScoreStore::load() { return readEntries(false); }

std::vector<ScoreEntry> FileScoreStore::loadStrict() { return readEntries(true); }

void FileScoreStore::save(const std::vector<ScoreEntry>& entries) {
  // Tolak entri yang akan merusak format berkas.
  for (const ScoreEntry& entry : entries) {
    if (entry.name.find('|') != std::string::npos || hasLineBreak(entry.name) ||
        hasLineBreak(entry.title)) {
      throw ScoreFileException("Score entry contains forbidden characters.");
    }
  }

  // Tulis ke berkas sementara dulu; berkas asli hanya diganti setelah lengkap.
  const std::filesystem::path target(path_);
  const std::filesystem::path tmp(path_ + ".tmp");
  std::error_code ec;
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
      throw ScoreFileException("Failed to open score file for writing.");
    }
    for (const ScoreEntry& entry : entries) {
      out << entry.score << '|' << entry.name << '|' << entry.title << '\n';
    }
    out.flush();
    if (!out.good()) {
      out.close();
      std::filesystem::remove(tmp, ec);
      throw ScoreFileException("Failed to write score file.");
    }
  }

  // Ganti berkas asli. Jika rename gagal dan target berkas biasa, hapus target
  // lalu coba lagi (jalur cadangan untuk platform yang tak mengganti otomatis).
  // Target yang bukan berkas biasa (mis. direktori) tidak pernah dihapus.
  std::filesystem::rename(tmp, target, ec);
  if (ec) {
    std::error_code kindEc;
    if (std::filesystem::is_regular_file(target, kindEc)) {
      std::error_code removeEc;
      std::filesystem::remove(target, removeEc);
      std::error_code retryEc;
      std::filesystem::rename(tmp, target, retryEc);
      if (retryEc) {
        std::error_code cleanupEc;
        std::filesystem::remove(tmp, cleanupEc);
        throw ScoreFileException("Failed to replace score file: " + retryEc.message());
      }
    } else {
      std::error_code cleanupEc;
      std::filesystem::remove(tmp, cleanupEc);
      throw ScoreFileException("Failed to replace score file: " + ec.message());
    }
  }
}

}  // namespace rogue
