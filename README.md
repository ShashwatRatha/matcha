# matcha

A single-instrument limit order book and price-time priority matching engine in C++17.

matcha takes order messages in NASDAQ ITCH 5.0 layouts, framed in MoldUDP64 packets, matches them and logs the trades.

**What this is not:** an ITCH feed handler. A real ITCH feed is the output of an exchange's matching engine, and a consumer rebuilds the book from it. Here the ITCH layouts serve as a synthetic order-entry protocol, so execution messages (`E`, `C`) are not supported.

## Supported messages

| Type | Meaning |
|------|---------|
| `A` | Add order |
| `F` | Add order with attribution (MPID) |
| `X` | Partial cancel |
| `D` | Delete |
| `U` | Replace |
| `S` | System event |

Other types are skipped using the message length prefix. A known type with the wrong length is rejected. A truncated message ends parsing of the input.

## Design

**Order arena.** Orders live in a preallocated array of 2^20 slots. Freed slots go on an index stack and are reused. Each `Order` is 32 bytes.

**Price ladder.** Each side is a flat array covering 10,000 ticks either side of a base price:

    slot = (price - base_price) / tick_size + 10000

The base is rounded down to a tick boundary. A tick is 100 price units ($0.01 in ITCH's four-decimal prices). Finding a level is O(1). When the best level empties, the next one is found by a linear scan.

**Queues.** Each price level holds a doubly linked FIFO list threaded through the arena by index, so appending and unlinking are O(1).

**Order ID map.** A fixed-capacity open-addressing table maps order reference numbers to arena indices. It uses Robin Hood probing, backward-shift deletion and Fibonacci hashing, with 2^21 slots and a load factor of at most 0.5.

**Matching.** An incoming order trades against the opposite side at the resting order's price. Any remainder rests on the book.

**Replace** is a delete followed by an add. The order loses its time priority and may trade immediately. If the new order is rejected, the old one stays deleted.

**Allocation.** The arena, ladders and map are allocated at startup. A test that overrides `operator new` counts zero allocations inside `consumeMsg` on all four benchmark workloads, which consist of add, cancel, delete and replace messages.

## Build and run

Needs Linux, a C++17 compiler (GCC or Clang) and CMake 3.15 or later. Run everything from the repository root.

```bash
scripts/build                         # Release by default
bin/bin/matcha <input.itch>
```

The program asks for a base price. Choose one near the middle of your data's price range. It writes `trade.log` and `error.log` to the current directory.

## Try it

`itch-gen` converts CSV to the binary format:

```bash
cmake -S tools/itch-gen -B build-gen && cmake --build build-gen
bin/tools/itch-gen < examples/test.csv > test.itch
bin/bin/matcha test.itch              # base price: 1000000
cat trade.log
```

The CSV has 11 fields per line, with unused fields left empty:

```
msgType,stockLocate,trackNum,timestamp,orderRefNum,newOrderRefNum,side/eventCode,shares,price,stock,attr
```

Each packet starts with a line giving its number of messages.

- `examples/input.csv`: orders that rest without trading.
- `examples/test.csv`: orders that cross and trade.

## Allocation test

```bash
scripts/build
g++ -std=c++17 -O3 -Iinclude/lib -Ibench/include \
    tests/test-new-alloc.cpp bench/src/map-file.cpp \
    bin/lib/liblibmatcha.a -o test-alloc
./test-alloc <input.itch>
```

## Benchmarks

Median time inside `consumeMsg` was 31-33 ns on three cancel-heavy workloads and 102 ns on a workload with a much larger book. Timer overhead is included and parsing is not. Method, full tables and caveats are in [BENCHMARKS.md](BENCHMARKS.md).

## Limitations

- One instrument per process. The stock and stock locate fields are ignored.
- The price band is fixed. An order remainder priced outside it is dropped.
- MoldUDP64 session and sequence numbers are not checked.
- System event messages are printed even when logging is turned off.

## License

See [LICENSE](LICENSE).
