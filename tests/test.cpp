#include "fryer.hpp"
#include <iostream>
using namespace fryer;
#define CHECK(x) do { if (!(x)) { std::cerr << "Failed: " #x "\n"; return 1; } } while(false)
int main() {
    using enum Policy;
    CHECK(simulate({}, reset,15,300).starts.empty());
    std::vector<Ticket> stream{{0,1},{14,1},{28,1}};
    CHECK(simulate(stream,reset,15,300).finished[0] == 223);
    CHECK(simulate(stream,fixed,15,300).finished[0] == 195);
    CHECK(simulate({{0,1},{15,1}},reset,15,300).starts[0] == 30);
    CHECK(simulate({{0,8},{1,1},{175,1}},reset,15,300).starts[1] == 190);
    CHECK(simulate({{0,8},{1,1}},reset,15,300).starts[1] == 180);
    CHECK(simulate({{0,8},{1,20},{1,1}},reset,15,300,{4}).finished[2] == 1440);
    CHECK(simulate({{0,4},{1,20},{1,1}},reset,15,300,{4}).finished[2] == 1260);
    CHECK(simulate({{0,7},{2,2}},reset,15,300).finished[1] == 362);
    CHECK(simulate({{0,1}},full,15,300).finished[0] == 480);
    CHECK(simulate({{0,1}},adaptive,15,300,{8,180,185}).starts[0] == 5);
    for (unsigned i=0; i<100; ++i) {
        auto t = generate(56,14400,i);
        auto a = simulate(t,immediate,0,14400);
        CHECK(a.finished == simulate(t,reset,0,14400).finished);
        for (auto p : {immediate,fixed,reset,full,adaptive}) {
            auto r = simulate(t,p,15,14400);
            int balance = 0;
            for (size_t j=0; j<t.size(); ++j) {
                balance += t[j].portions;
                CHECK(r.finished[j] >= t[j].at + 180);
                CHECK(!j || r.finished[j] >= r.finished[j-1]);
            }
            for (size_t j=0; j<r.loads.size(); ++j) {
                balance -= r.loads[j];
                CHECK(r.loads[j] > 0 && r.loads[j] <= 8);
                CHECK(!j || r.starts[j] >= r.starts[j-1]+180);
            }
            CHECK(balance == 0);
        }
    }
    std::cout << "All checks passed\n";
}
