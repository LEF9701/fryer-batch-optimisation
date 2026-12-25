#include "fryer.hpp"
#include <iostream>
#include <iomanip>
#include <numeric>
#include <string>

using namespace fryer;
void report(const std::vector<Ticket>& tickets, Config c, double close, int rate,
            int run, Policy policy, const char* label, int wait) {
    auto r = simulate(tickets, policy, wait, close, c);
    std::vector<double> times;
    int late = 0;
    for (size_t i = 0; i < tickets.size(); ++i) {
        double t = r.finished[i] - tickets[i].at;
        times.push_back(t);
        late += t > c.deadline;
    }
    std::sort(times.begin(), times.end());
    auto q = [&](double p) { return times.at(size_t(std::ceil(p*times.size()))-1); };
    const double n = times.size();
    const auto cycles = r.loads.size();
    const int portions = std::accumulate(r.loads.begin(), r.loads.end(), 0);
    std::cout << rate << ',' << run << ',' << label << ',' << wait << ',' << n
              << ',' << portions << ',' << std::accumulate(times.begin(), times.end(), 0.0)/n
              << ',' << q(.95) << ',' << q(.99) << ',' << times.back()
              << ',' << late << ',' << 100*late/n << ',' << cycles
              << ',' << 100.0*portions/(cycles*c.capacity) << ',' << 2*cycles
              << ',' << r.forced_flush << '\n';
}
int main(int argc, char** argv) {
    int runs = 100;
    try {
        if (argc == 2) runs = std::stoi(argv[1]);
        if (argc > 2 || runs < 1 || runs > 100000) throw std::invalid_argument("runs");
    } catch (const std::exception&) {
        std::cerr << "Usage: fryer [replications 1..100000]\n";
        return 1;
    }
    Config c;
    constexpr double close = 4*3600;
    std::cout << std::setprecision(10)
              << "tickets_h,run,policy,wait_s,tickets,portions,mean_s,p95_s,p99_s,max_s,late,late_pct,cycles,fill_pct,operations,forced_flush\n";
    for (int rate : {12,36,56,72}) {
        for (int i = 0; i < runs; ++i) {
            auto tickets = generate(rate, close, rate*1000000u + i);
            if (tickets.empty()) continue;
            auto emit = [&](Policy p, const char* name, int w) {
                report(tickets,c,close,rate,i,p,name,w);
            };
            emit(Policy::immediate,"immediate",0);
            emit(Policy::full,"full",0);
            emit(Policy::fixed,"fixed",15);
            emit(Policy::adaptive,"adaptive",15);
            for (int w = 0; w <= 60; w += 5) emit(Policy::reset,"reset",w);
        }
    }
}
