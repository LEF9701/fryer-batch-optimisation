# Fryer Queue Optimisation

**When is it worth waiting 15 seconds before starting a three-minute frying cycle?**

While working part-time in a restaurant kitchen, I sometimes waited for another table’s order before loading the fryer. Every new fried-food ticket restarted my 15-second timer. A full basket went straight in. This let me take everything out together without tracking several cooking times at once.

This project tests how that rule affects ticket turnaround, late orders and the number of batches a cook handles. All results below use synthetic orders.

## A shift in miniature

Three single-portion tickets arrive at 0, 14 and 28 seconds. The fryer starts empty and holds eight portions.

![Batch timeline with arrival times and cooking intervals](examples/timeline.svg)

| Policy | Batch starts (s) | Ticket completion times (s) | Mean turnaround |
|---|---|---|---:|
| Immediate | 0, 180 | 180, 360, 360 | 286 s |
| Fixed 15 s | 15, 195 | 195, 195, 375 | 241 s |
| Reset 15 s | 43 | 223, 223, 223 | 209 s |

Resetting the timer costs the first table 43 seconds compared with immediate dispatch. It saves each of the other two tables 137 seconds. A lone ticket would simply lose 15 seconds. How often does each situation occur?

## Run locally

Requires a C++20 compiler and Python 3.8+ with no third-party packages. From the repository root on macOS or Linux:

```sh
c++ -std=c++20 -O2 -Isrc tests/test.cpp -o fryer_tests
./fryer_tests
c++ -std=c++20 -O2 src/main.cpp -o fryer
./fryer 1000 > runs.csv
python3 analysis/compare.py runs.csv > summary.csv
```

For a quick check use 20 replications. For CMake, run `cmake -S . -B build && cmake --build build` followed by `ctest --test-dir build --output-on-failure` with CMake 3.20+. The executable is then `./build/fryer`.

## The 15-second rule

```mermaid
flowchart TD
    A["Fried ticket arrives"] --> B["Append portions to FIFO and record arrival time"]
    B --> C{"Fryer busy?"}
    C -->|Yes| D["Keep orders pending until the batch finishes"]
    D --> E{"Eight or more portions pending?"}
    C -->|No| E
    E -->|No| F{"15 seconds since latest fried ticket?"}
    F -->|No| G["Wait for another fried ticket or timeout"]
    G -->|New ticket| B
    G -->|Timeout| H["Load up to eight portions in FIFO order"]
    E -->|Yes| H
    F -->|Yes| H
    H --> I["Fry together for 180 seconds and unload"]
    I --> J{"Pending portions?"}
    J -->|Yes| E
    J -->|No| K["Idle until next fried ticket"]
```

## Five policies at 36 tickets per hour

<!-- table -->

| Policy | Mean (s) | Mean shift P95 (s) | Late | Cycles/shift | Basket fill |
|---|---:|---:|---:|---:|---:|
| Immediate | 294.47 | 445.24 | 7.68% | 75.13 | 59.83% |
| Fixed 15 s | 294.49 | 444.86 | 7.56% | 74.21 | 60.58% |
| Reset 15 s | 295.25 | 445.08 | 7.60% | 74.02 | 60.73% |
| Adaptive | 294.58 | 445.00 | 7.59% | 74.45 | 60.38% |
| Full basket | 382.94 | 703.36 | 32.22% | 45.43 | 99.02% |

<!-- end table -->

The full-basket policy saves the most cycles but leaves nearly one in three tickets late. The four other policies differ by less than one second in mean turnaround. Basket fill measures the share of slots used per cycle.

## First experiment

Each row compares the resetting rule with immediate dispatch on 1,000 matched four-hour shifts. Negative differences favour resetting. Late rates are percentages of tickets taking **more than 420 seconds**, averaged across shifts.

| Tickets/h | Immediate late | Reset late | Change in mean turnaround, s (95% CI) | Change in cycles/shift |
|---:|---:|---:|---:|---:|
| 12 | 0.29% | 0.28% | +6.96 [6.59, 7.33] | −0.99 |
| 36 | 7.68% | 7.60% | +0.78 [0.32, 1.23] | −1.11 |
| 56 | 44.53% | 44.35% | −0.57 [−1.46, 0.33] | −0.38 |
| 72 | 89.37% | 89.30% | −1.42 [−3.17, 0.34] | −0.13 |

![Paired changes in mean turnaround across four demand levels](examples/turnaround.svg)

At 36 tickets/hour, waiting saved roughly one cycle per shift at a cost of under one second per ticket on average. At 56 and 72 tickets/hour, the intervals include zero. These runs give little evidence that resetting speeds up service under heavy demand.

[Full comparison](examples/summary.csv) includes all policies and the 0–60 second reset sweep in five-second increments.

## Queueing model

One FIFO bulk-service queue feeds a single fryer. Each ticket represents one order's fried items. Ignore non-fried tickets entirely. Arrival times follow a homogeneous Poisson process. Ticket sizes are independent and uniform from one to four portions, so portion arrivals follow a compound Poisson process.

The three-minute cycle and 15-second rule come from kitchen practice. The eight-portion capacity, order distribution, demand levels, four-hour window and seven-minute target are experimental assumptions. Each portion takes one slot. A ticket may span batches and completes when its last portion comes out. Plating and delivery are excluded.

| Dispatch rule | When the fryer is free and the queue is nonempty but below capacity |
|---|---|
| Immediate | Start now. |
| Fixed | Start 15 seconds after the oldest pending ticket arrived. |
| Reset | Start 15 seconds after the latest pending ticket arrived. |
| Full | Wait for capacity. Flush the final partial batch at closing or when the fryer becomes free. |
| Adaptive | With k portions pending, wait up to 15 × (8 − k) / 8 seconds from the latest ticket. Start by the oldest pending ticket’s deadline minus cooking time if possible. |

A full batch always starts as soon as the fryer is free. Timers age during cooking. Arrivals exactly at timeout join the queue before dispatch. After closing, drain the queue under the same rules, including any remaining timer except for the explicit full-policy flush. No portions join an active batch.

At full utilisation the fryer handles 8 × 20 = 160 portions/hour. With 2.5 portions per ticket on average, the theoretical capacity is 64 tickets/hour. The 72-ticket scenario deliberately overloads the fryer. Finite-shift results depend on shift length and an empty starting queue.

## Reproducibility and interpretation

- [Simulation](src/fryer.hpp) jumps between events. [Experiment driver](src/main.cpp) generates each shift once with seed 1,000,000 × hourly rate + run index. C++ random distributions can vary between standard libraries.
- [Tests](tests/test.cpp) check timeout ties, busy-fryer arrivals, split tickets, closing, FIFO, capacity, conservation and the equivalence of zero wait and immediate service.
- Each raw row covers one policy and shift. Turnaround runs from arrival to completion. Percentiles use nearest rank. Fill is portions divided by total available batch slots. Operations count one load and one unload per cycle.
- [Analysis](analysis/compare.py) weights nonempty shifts equally. P95 is the average of shift percentiles. Differences are policy minus immediate. Late-rate differences use percentage points. The approximate 95% interval uses the mean paired shift difference ± 1.96 standard errors. It covers simulation noise for one comparison, excluding model uncertainty and multiple-testing adjustments.

## Next experiment

The original motivation was keeping track of cooking times. Every policy here synchronises a batch, so the model cannot yet measure the benefit of avoiding staggered loads. Add a staggered baseline with independently timed portions and count simultaneous removal deadlines. Compare those counts against observed kitchen workload before drawing conclusions about mistakes.

For a threshold search, minimise mean turnaround subject to an average late rate of at most 1% at each demand level. Report infeasible scenarios and validate any selected threshold on fresh seeds.

Run `python3 analysis/figures.py` from the repository root to regenerate the figures and five-policy table from `examples/summary.csv`. The timeline uses the fixed three-ticket example.
