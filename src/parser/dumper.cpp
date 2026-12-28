#include <filesystem>
#include <fstream>

#include "dumper.h"

void saveASTDump(const parser::ModuleNode *module, const std::string title,
                 const std::string prefix) {
    if (!module) return;

    std::filesystem::path directory = prefix.empty()
        ? std::filesystem::path("log")
        : std::filesystem::path(prefix);
    std::filesystem::create_directories(directory);

    std::ofstream file(directory / (title + ".json"));
    if (file.is_open())
        file << module->dump().dump(4);
}