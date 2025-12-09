#pragma once
#include <iostream>
#include <string>
#include <functional>
#include <vector>

namespace testh {

struct Case { std::string name; std::function<void()> fn; };
inline std::vector<Case>& registry() { static std::vector<Case> R; return R; }

struct Reg {
    Reg(const std::string& name, std::function<void()> fn) {
        registry().push_back({name, std::move(fn)});
    }
};

#define TEST(name) \
    void name(); \
    static ::testh::Reg reg_##name(#name, name); \
    void name()

#define ASSERT_TRUE(x) do { if(!(x)){ \
    std::cerr << "ASSERT_TRUE failed: " #x " at " << __FILE__ << ":" << __LINE__ << "\n"; \
    std::exit(1);} } while(0)

#define ASSERT_EQ(a,b) do { auto _va=(a), _vb=(b); if(!((_va)==(_vb))){ \
    std::cerr << "ASSERT_EQ failed: " #a " == " #b "  got (" << _va << "," << _vb << ") at " \
              << __FILE__ << ":" << __LINE__ << "\n"; std::exit(1);} } while(0)

inline int run_all() {
    int pass = 0;
    for (auto& c : registry()) {
        c.fn();
        ++pass;
    }
    std::cout << "[OK] " << pass << " tests passed\n";
    return 0;
}

} // namespace testh

int main() { return testh::run_all(); }
