#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/utils/FileIO.h"

namespace fs = std::filesystem;

struct TestDirectory
{
    fs::path path;

    TestDirectory()
    {
        const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
        path = fs::temp_directory_path() / ("pbl2_fileio_write_" + std::to_string(stamp));
        fs::create_directory(path);
    }

    ~TestDirectory()
    {
        std::error_code error;
        fs::remove_all(path, error);
    }
};

std::string readBytes(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

bool hasLines(const fs::path& path, const std::vector<std::string>& expected)
{
    std::vector<std::string> actual;
    return FileIO::readLines(path.string(), actual) && actual == expected;
}

void writeBytes(const fs::path& path, const std::string& data)
{
    std::ofstream file(path, std::ios::binary);
    file << data;
}

int main()
{
    TestDirectory data;
    int passed = 0;
    int failed = 0;
    const auto check = [&](bool condition, const std::string& name)
    {
        std::cout << (condition ? "[PASS] " : "[FAIL] ") << name << '\n';
        condition ? ++passed : ++failed;
    };

    const fs::path newFile = data.path / "new.txt";
    check(FileIO::writeLines(newFile.string(), {"first", "second"}) &&
          hasLines(newFile, {"first", "second"}) &&
          !fs::exists(newFile.string() + ".tmp"),
          "Ghi file moi, dung noi dung va don temp");

    const fs::path oldFile = data.path / "old.txt";
    writeBytes(oldFile, "old\n");
    const bool overwritten = FileIO::writeLines(oldFile.string(), {"new"});
    check(overwritten && hasLines(oldFile, {"new"}) &&
          !fs::exists(oldFile.string() + ".tmp"),
          "Ghi de file cu thanh cong va don temp");
    if (!overwritten)
    {
        check(readBytes(oldFile) == "old\n" &&
              !fs::exists(oldFile.string() + ".tmp"),
              "Ghi de that bai van giu file cu va don temp");
    }

    const fs::path emptyFile = data.path / "empty.txt";
    check(FileIO::writeLines(emptyFile.string(), {}) &&
          fs::exists(emptyFile) && fs::file_size(emptyFile) == 0 &&
          !fs::exists(emptyFile.string() + ".tmp"),
          "Du lieu rong tao file rong va don temp");

    const fs::path missingParent = data.path / "missing" / "item.txt";
    check(!FileIO::writeLines(missingParent.string(), {"data"}) &&
          !fs::exists(missingParent) &&
          !fs::exists(missingParent.string() + ".tmp"),
          "Duong dan sai khong tao file dich hoac temp");

    const fs::path blocked = data.path / "blocked.txt";
    writeBytes(blocked, "original\n");
    fs::create_directory(blocked.string() + ".tmp");
    check(!FileIO::writeLines(blocked.string(), {"changed"}) &&
          readBytes(blocked) == "original\n" &&
          fs::is_directory(blocked.string() + ".tmp"),
          "Loi mo temp giu nguyen file goc va khong xoa temp cua nguoi khac");

    const fs::path directoryTarget = data.path / "target.txt";
    fs::create_directory(directoryTarget);
    writeBytes(directoryTarget / "sentinel.txt", "original\n");
    check(!FileIO::writeLines(directoryTarget.string(), {"changed"}) &&
          readBytes(directoryTarget / "sentinel.txt") == "original\n" &&
          !fs::exists(directoryTarget.string() + ".tmp"),
          "Loi rename giu nguyen dich va don temp");

    std::cout << "Passed: " << passed << "\nFailed: " << failed
              << "\nTotal: " << passed + failed << '\n';
    return failed == 0 ? 0 : 1;
}
