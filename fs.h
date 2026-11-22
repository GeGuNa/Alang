#pragma once

#include <cstdio>
#include <memory>
#include <string>
#include <vector>

struct FileData {
    std::FILE* handle = nullptr;
    std::string path;
    std::string mode;
    bool constructed = false;
    bool closed = true;

    ~FileData() {
        closeFile();
    }

    void closeFile() {
        if (handle) {
            std::fclose(handle);
            handle = nullptr;
        }
        closed = true;
    }
};

bool fileOpen(FileData& file, const std::string& path, const std::string& mode);
void fileClose(FileData& file);
std::string fileRead(FileData& file, long long count);
std::string fileReadAll(FileData& file);
std::string fileReadLine(FileData& file);
long long fileWrite(FileData& file, const std::string& data);
bool fileSeek(FileData& file, long long position);
long long fileTell(FileData& file);
bool fileEof(FileData& file);
void fileFlush(FileData& file);

bool fsExists(const std::string& path);
bool fsDelete(const std::string& path);
long long fsSize(const std::string& path);
std::vector<std::string> fsList(const std::string& path);
bool fsMkdir(const std::string& path);
bool fsCopy(const std::string& source, const std::string& destination);
bool fsRename(const std::string& source, const std::string& destination);
