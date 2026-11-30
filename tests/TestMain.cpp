#include "TestSupport.hpp"

namespace overloaded::tests {

std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

int failureCount = 0;

}  // namespace overloaded::tests

int main() {
    using namespace overloaded::tests;
    for (const TestCase& test : registry()) {
        const int before = failureCount;
        test.function();
        std::cout << (failureCount == before ? "[ ok ] " : "[FAIL] ") << test.name << "\n";
    }
    std::cout << registry().size() << " tests, " << failureCount << " failed checks\n";
    return failureCount == 0 ? 0 : 1;
}
