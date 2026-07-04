#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <chrono>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <ostream>
#include <string>

#include "itch-structs.hpp"
#include "map-file.h"
#include "order-book.hpp"
#include "parser.hpp"

char types[7] = {'A', 'F', 'X', 'D', 'U', 'S', 'N'};

int main(int argc, char *argv[]) {
  if (argc < 3 || argc > 4) {
    std::cerr << argv[0]
              << " <path-to-input-bin> <base-price> [path-to-output-csv]\n";
    return 1;
  }

  uint32_t basePrice = std::stoul(argv[2]);
  std::string path = (argc >= 4) ? argv[3] : "bench-results.csv";

  MappedFile inputBinFile(argv[1]);
  if (!inputBinFile.isOpen()) {
    std::cerr << "Cannot open input ITCH binary. Exiting...\n";
    return 1;
  }

  OrderBook book(basePrice);
  book.logTrades(false);
  BufReader reader(inputBinFile.getFP(), inputBinFile.getFileLen());

  std::ofstream outFile(path);
  if (!outFile.is_open()) {
    std::cerr << "Cannot open " << path << ". Exiting...\n";
    return 2;
  }

  int warmupMsg = 20000, remainingMsg = 0;

  while (reader.cursor < reader.end) {
    auto header = readUDPHdr(reader);
    remainingMsg = header.msgCnt;
    while (remainingMsg && warmupMsg) {
      book.consumeMsg(getMsg(reader));
      remainingMsg--, warmupMsg--;
    }
    if (warmupMsg <= 0) break;
  }

  if (reader.cursor >= reader.end) {
    std::cerr
        << "Not enough messages in input file for benchmarking. (Min: 20K)\n";
    return 3;
  }

  auto timeLog = [&](const ITCHMsg &msg) {
    auto type = types[msg.index()];
    auto start = std::chrono::steady_clock::now();
    book.consumeMsg(msg);
    auto end = std::chrono::steady_clock::now();
    auto duration =
        std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);

    outFile << type << "," << duration.count() << "\n";
  };

  while (reader.cursor < reader.end && remainingMsg--) timeLog(getMsg(reader));

  while (reader.cursor < reader.end) {
    auto header = readUDPHdr(reader);
    while (header.msgCnt--) timeLog(getMsg(reader));
  }
}
