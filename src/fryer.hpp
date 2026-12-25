#pragma once
#include <algorithm>
#include <cmath>
#include <deque>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>

namespace fryer {
struct Ticket { double at; int portions; };
struct Config {
    int capacity = 8;
    double cycle = 180, deadline = 420;
};
enum class Policy { immediate, fixed, reset, full, adaptive };
struct Result {
    std::vector<double> finished, starts;
    std::vector<int> loads;
    bool forced_flush = false;
};

inline std::vector<Ticket> generate(double per_hour, double close, unsigned seed) {
    if (!(per_hour > 0 && close > 0)) throw std::invalid_argument("Invalid demand");
    std::mt19937 rng(seed);
    std::exponential_distribution<double> gap(per_hour / 3600);
    std::uniform_int_distribution<int> size(1,4);
    std::vector<Ticket> tickets;
    for (double t = gap(rng); t < close; t += gap(rng))
        tickets.push_back({t, size(rng)});
    return tickets;
}

// A queue entry is a portion's ticket index. Its final write gives ticket completion.
inline Result simulate(const std::vector<Ticket>& tickets, Policy policy,
                       double wait, double close, Config c = {}) {
    if (c.capacity < 1 || !(c.cycle > 0 && wait >= 0 && close >= 0 && c.deadline > 0))
        throw std::invalid_argument("Invalid fryer settings");
    double previous = 0;
    for (auto ticket : tickets) {
        if (!(ticket.at >= previous && ticket.at <= close && ticket.portions > 0))
            throw std::invalid_argument("Invalid or unsorted ticket");
        previous = ticket.at;
    }
    Result out;
    out.finished.resize(tickets.size());
    std::deque<size_t> pending;
    size_t next = 0;
    double now = 0;
    while (next < tickets.size() || !pending.empty()) {
        if (pending.empty()) now = std::max(now, tickets[next].at);
        // Include arrivals during frying and arrivals exactly at a timeout.
        while (next < tickets.size() && tickets[next].at <= now) {
            pending.insert(pending.end(), tickets[next].portions, next);
            ++next;
        }
        const int count = std::min<int>(c.capacity, pending.size());
        if (count < c.capacity) {
            const double first = tickets[pending.front()].at;
            const double last = tickets[pending.back()].at;
            double due = now;
            switch (policy) {
            case Policy::immediate: break;
            case Policy::fixed: due = first + wait; break;
            case Policy::reset: due = last + wait; break;
            case Policy::full: due = close; out.forced_flush = now >= close; break;
            case Policy::adaptive:
                // Shorten the reset interval as the basket fills.
                due = std::min(last + wait * (c.capacity-count) / c.capacity,
                               first + c.deadline - c.cycle);
                break;
            }
            if (now < due) {
                now = next < tickets.size() ? std::min(due, tickets[next].at) : due;
                continue;
            }
        }
        out.starts.push_back(now);
        out.loads.push_back(count);
        now += c.cycle;
        for (int i = 0; i < count; ++i) {
            out.finished[pending.front()] = now;
            pending.pop_front();
        }
    }
    return out;
}
}
