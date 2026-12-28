#ifndef DUMPER_H
#define DUMPER_H

#include <string>

#include "TopLevelNodes.h"

void saveASTDump(const parser::ModuleNode *module, const std::string title,
                 const std::string prefix = "gen/");

#endif // DUMPER_H