#ifndef TEST_FRAMEWORK_H
#define TEST_FRAMEWORK_H

#include <iostream>
#include <string>
#include <functional>
#include <iomanip>

namespace Color {
    const char *RESET  = "\033[0m";
    const char *GREEN  = "\033[32m";
    const char *RED    = "\033[31m";
    const char *YELLOW = "\033[33m";
    const char *CYAN   = "\033[36m";
}

class TestRunner {
public:
    void printHeader() {
        std::cout << std::string(41, ' ') << "res | exp"
                  << std::string(8, ' ') << "res | exp\n";
    }

    void addResult(bool passed) {
        total_++;
        if (passed) passed_++;
        else failed_++;
    }

    int summary() const {
        std::cout << "\n"
                  << Color::CYAN << "===========================================\n" << Color::RESET
                  << "Total:  " << total_  << "\n"
                  << Color::GREEN << "Passed: " << passed_ << Color::RESET << "\n";
        if (failed_ > 0) {
            std::cout << Color::RED << "Failed: " << failed_ << Color::RESET << "\n";
        }
        std::cout << Color::CYAN << "===========================================\n" << Color::RESET;
        return failed_ == 0 ? 0 : 1;
    }

private:
    int total_  = 0;
    int passed_ = 0;
    int failed_ = 0;
};

#endif // TEST_FRAMEWORK_H