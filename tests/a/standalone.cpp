// A 模块的独立测试入口。团队测试可直接在 test_main.cpp 中调用 testA::run()。
#include "../test_a.hpp"
#ifdef CHESS_TEST_RULES
#include "../test_a_integration.hpp"
#endif

int main() {
    testA::run();
#ifdef CHESS_TEST_RULES
    testA::runIntegration();
#endif
}
