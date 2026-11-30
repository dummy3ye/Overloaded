#pragma once

#include <iostream>
#include <vector>

namespace overloaded::tests {

struct TestCase {
    const char *name;
    void (*function)();
};

std::vector<TestCase> &registry();
extern int failureCount;

struct Registrar {
    Registrar(const char *name, void (*function)()) {
        registry().push_back({name, function});
    }
};

} // namespace overloaded::tests

#define OV_TEST(name)                                                                              \
    static void name();                                                                            \
    static ::overloaded::tests::Registrar registrar_##name(#name, &name);                          \
    static void name()

#define OV_CHECK(condition)                                                                        \
    do {                                                                                           \
        if (!(condition)) {                                                                        \
            ++::overloaded::tests::failureCount;                                                   \
            std::cerr << __FILE__ << ":" << __LINE__ << " check failed: " #condition "\n";         \
        }                                                                                          \
    } while (0)
