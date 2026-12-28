#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include <string>
#include <vector>

namespace diag {

struct Diagnostics {
    std::vector<std::string> messages;
    bool shortMode = false;

    static Diagnostics &instance() {
        static Diagnostics diagnosticsInstance;
        return diagnosticsInstance;
    }

    void add(const std::string &message) { messages.push_back(message); }
    bool empty() const { return messages.empty(); }
    void clear() { messages.clear(); }
};

inline bool shortMode() {
    return Diagnostics::instance().shortMode;
}

struct AbortNode {};
struct AbortParse {};

} // namespace diag

#endif // DIAGNOSTICS_H