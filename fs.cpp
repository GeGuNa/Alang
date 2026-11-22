#include "fs.h"

#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>

bool fileOpen(FileData& file, const std::string& path, const std::string& mode) {
    file.closeFile();
    file.handle = std::fopen(path.c_str(), mode.c_str());
    file.path = path;
    file.mode = mode;
    file.closed = file.handle == nullptr;
    file.constructed = true;
    return file.handle != nullptr;
}

void fileClose(FileData& file) {
    file.closeFile();
}

std::string fileRead(FileData& file, long long count) {
    if (!file.handle || count <= 0) return "";
    std::string result;
    result.resize(static_cast<std::size_t>(count));
    std::size_t read = std::fread(result.data(), 1, static_cast<std::size_t>(count), file.handle);
    result.resize(read);
    return result;
}

std::string fileReadAll(FileData& file) {
    if (!file.handle) return "";
    std::string result;
    char buffer[8192];
    while (true) {
        std::size_t read = std::fread(buffer, 1, sizeof(buffer), file.handle);
        if (read == 0) break;
        result.append(buffer, read);
    }
    return result;
}

std::string fileReadLine(FileData& file) {
    if (!file.handle) return "";
    std::string result;
    char character;
    while (std::fread(&character, 1, 1, file.handle) == 1) {
        if (character == '\n') break;
        result.push_back(character);
    }
    return result;
}

long long fileWrite(FileData& file, const std::string& data) {
    if (!file.handle || data.empty()) return 0;
    return static_cast<long long>(std::fwrite(data.data(), 1, data.size(), file.handle));
}

bool fileSeek(FileData& file, long long position) {
    if (!file.handle) return false;
    return std::fseek(file.handle, static_cast<long>(position), SEEK_SET) == 0;
}

long long fileTell(FileData& file) {
    if (!file.handle) return -1;
    return static_cast<long long>(std::ftell(file.handle));
}

bool fileEof(FileData& file) {
    return !file.handle || std::feof(file.handle) != 0;
}

void fileFlush(FileData& file) {
    if (file.handle) std::fflush(file.handle);
}

bool fsExists(const std::string& path) {
    struct stat info{};
    return stat(path.c_str(), &info) == 0;
}

bool fsDelete(const std::string& path) {
    return std::remove(path.c_str()) == 0;
}

long long fsSize(const std::string& path) {
    struct stat info{};
    if (stat(path.c_str(), &info) != 0) return -1;
    return static_cast<long long>(info.st_size);
}

std::vector<std::string> fsList(const std::string& path) {
    std::vector<std::string> result;
    DIR* directory = opendir(path.c_str());
    if (!directory) return result;
    while (true) {
        dirent* entry = readdir(directory);
        if (!entry) break;
        std::string name = entry->d_name;
        if (name == "." || name == "..") continue;
        result.push_back(name);
    }
    closedir(directory);
    return result;
}

bool fsMkdir(const std::string& path) {
    return mkdir(path.c_str(), 0755) == 0;
}

bool fsCopy(const std::string& source, const std::string& destination) {
    std::FILE* input = std::fopen(source.c_str(), "rb");
    if (!input) return false;
    std::FILE* output = std::fopen(destination.c_str(), "wb");
    if (!output) {
        std::fclose(input);
        return false;
    }
    char buffer[8192];
    while (true) {
        std::size_t read = std::fread(buffer, 1, sizeof(buffer), input);
        if (read > 0) std::fwrite(buffer, 1, read, output);
        if (read < sizeof(buffer)) break;
    }
    bool ok = std::ferror(input) == 0 && std::ferror(output) == 0;
    std::fclose(input);
    std::fclose(output);
    return ok;
}

bool fsRename(const std::string& source, const std::string& destination) {
    return std::rename(source.c_str(), destination.c_str()) == 0;
}
