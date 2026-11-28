#pragma once

// 轻量自研断言框架：header-only，无外部依赖，C++17。
// 用法：
//   CHECK(cond);
//   CHECK_EQ(a, b);
//   CHECK_THROWS(expr, ExceptionType);
//   CDI_TEST(test_name) { ... }   // 注册并定义测试用例
//   main 里调用 cdi_test::runAll() 返回进程退出码。

#include <cstdio>
#include <exception>
#include <sstream>
#include <string>
#include <vector>

namespace cdi_test {

struct TestCase {
    const char* name;
    void (*fn)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> cases;
    return cases;
}

inline int& failureCount() {
    static int count = 0;
    return count;
}

inline std::string& currentTest() {
    static std::string name = "<none>";
    return name;
}

inline void reportFailure(const char* file, int line, const std::string& expr,
                          const std::string& detail) {
    ++failureCount();
    std::fprintf(stderr, "[FAIL] %s:%d [%s] %s", file, line,
                 currentTest().c_str(), expr.c_str());
    if (!detail.empty()) {
        std::fprintf(stderr, " -- %s", detail.c_str());
    }
    std::fprintf(stderr, "\n");
}

struct Registrar {
    Registrar(const char* name, void (*fn)()) {
        registry().push_back(TestCase{name, fn});
    }
};

inline int runAll() {
    std::printf("[UNIT] running %zu test case(s)\n", registry().size());
    const int before = failureCount();
    for (const auto& tc : registry()) {
        currentTest() = tc.name;
        const int caseBefore = failureCount();
        tc.fn();
        if (failureCount() == caseBefore) {
            std::printf("[ OK ] %s\n", tc.name);
        } else {
            std::printf("[FAIL] %s\n", tc.name);
        }
    }
    currentTest() = "<done>";
    const int failed = failureCount() - before;
    std::printf("[UNIT] %d failure(s)\n", failed);
    return failed == 0 ? 0 : 1;
}

} // namespace cdi_test

#define CHECK(expr)                                                            \
    do {                                                                       \
        if (!(expr)) {                                                         \
            ::cdi_test::reportFailure(__FILE__, __LINE__, #expr, "");           \
        }                                                                      \
    } while (false)

#define CHECK_EQ(lhs, rhs)                                                     \
    do {                                                                       \
        const auto& _cdi_lhs = (lhs);                                          \
        const auto& _cdi_rhs = (rhs);                                          \
        if (!(_cdi_lhs == _cdi_rhs)) {                                         \
            std::ostringstream _cdi_os;                                        \
            _cdi_os << #lhs << " = " << _cdi_lhs                               \
                    << ", " << #rhs << " = " << _cdi_rhs;                      \
            ::cdi_test::reportFailure(__FILE__, __LINE__,                      \
                                      #lhs " == " #rhs, _cdi_os.str());        \
        }                                                                      \
    } while (false)

#define CHECK_THROWS(expr, ExceptionType)                                      \
    do {                                                                       \
        bool _cdi_thrown = false;                                              \
        try {                                                                  \
            (void)(expr);                                                      \
        } catch (const ExceptionType&) {                                       \
            _cdi_thrown = true;                                                \
        } catch (...) {                                                        \
        }                                                                      \
        if (!_cdi_thrown) {                                                    \
            ::cdi_test::reportFailure(__FILE__, __LINE__,                      \
                                      #expr " throws " #ExceptionType, "");    \
        }                                                                      \
    } while (false)

// 同时完成「前置声明 + 注册 + 函数体定义」，注册发生在静态初始化期。
#define CDI_TEST(name)                                                         \
    static void name();                                                        \
    static ::cdi_test::Registrar name##_registrar(#name, &name);               \
    static void name()
