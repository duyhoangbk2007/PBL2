#include "FileIO.h"
#include <fstream>
#include <filesystem>
using namespace std;


bool FileIO::readLines(const string& path, vector<string>& lines) {
    ifstream file(path);

    if (!file.is_open())
        return false;

    vector<string> temp;
    string line;

    while (getline(file, line)) {
        temp.push_back(line);
    }
    if (file.bad())
        return false;
    lines.swap(temp);
    return true;
}

bool FileIO::writeLines(const string& path, const vector<string>& lines)
{
    string tempPath = path + ".tmp";
    ofstream file(tempPath);
    if (!file.is_open())
    {
        return false;
    }
    for (const string& line : lines)
    {
        file << line << '\n';
    }
    file.close();
    error_code ec;
    if (file.fail())
    {
        filesystem::remove(tempPath, ec);
        return false;
    }
    filesystem::rename(tempPath, path, ec);
    if (ec)
    {
        filesystem::remove(tempPath, ec);
        return false;
    }
    return true;
}
    
