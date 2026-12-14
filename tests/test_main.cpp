#include "TestFramework.hpp"

#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    const std::string filter = argc > 1 ? std::string(argv[1]) : std::string{};
    const auto& cases = phonebook::tests::registry();

    int totalRun = 0;
    int totalPassed = 0;
    int totalFailed = 0;

    for (const auto& testCase : cases) {
        if (!filter.empty() && testCase.name.find(filter) == std::string::npos) {
            continue;
        }
        ++totalRun;
        const int beforeFailures = phonebook::tests::TestContext::current().failures;
        try {
            testCase.fn();
        } catch (const phonebook::tests::AssertionFailure&) {
        } catch (const std::exception& ex) {
            phonebook::tests::reportFailure(__FILE__, __LINE__,
                                            std::string("Unhandled std::exception: ") + ex.what(),
                                            false);
        } catch (...) {
            phonebook::tests::reportFailure(__FILE__, __LINE__, "Unhandled unknown exception", false);
        }

        if (phonebook::tests::TestContext::current().failures == beforeFailures) {
            ++totalPassed;
            std::cout << "[PASS] " << testCase.name << "\n";
        } else {
            ++totalFailed;
            std::cout << "[FAIL] " << testCase.name << "\n";
        }
    }

    std::cout << "\nSummary: " << totalPassed << " passed, " << totalFailed << " failed ("
              << totalRun << " run).\n";
    return totalFailed == 0 ? 0 : 1;
}
