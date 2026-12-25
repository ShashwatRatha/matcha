#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <chrono>
#include <cstdint>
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

  MappedFile inputBinFile(argv[1]);
  if (!inputBinFile.isOpen()) {
    std::cerr << "Cannot open input ITCH binary. Exiting...\n";
    return 2;
  }

  BufReader reader(inputBinFile.getFP(), inputBinFile.getFileLen());

  uint32_t basePrice = std::stoul(argv[2]);
  OrderBook book(basePrice); book.printLogs(false);

  int warmupMsg = 20000, remainingMsg = 0;
  while (reader.cursor < reader.end) {
    auto header = readUDPHdr(reader);
    if (header.has_value()) {
      remainingMsg = header->msgCnt;
      while (remainingMsg && warmupMsg) {
        book.consumeMsg(getMsg(reader));
        remainingMsg--, warmupMsg--;
      }
      if (warmupMsg <= 0) break;
    } else {
      return -1;
    }
  }

  if (reader.cursor >= reader.end) {
    std::cerr
      << "Not enough messages in input file for benchmarking. (Min: 20K)\n";
    return 3;
  }

  std::string path = (argc == 4) ? argv[3] : "bench-results.csv";
  std::ofstream outFile(path);
  if (!outFile.is_open()) {
    std::cerr << "Cannot open " << path << ". Exiting...\n";
    return 4;
  }

  auto timeLog = [&book, &outFile](const ITCHMsg &msg) {
    auto start = std::chrono::steady_clock::now();
    book.consumeMsg(msg);
    auto end = std::chrono::steady_clock::now();
    auto duration =
      std::chrono::duration_cast<std::chrono::nanoseconds>(end - start);

    outFile << types[msg.index()] << "," << duration.count() << "\n";
  };

  while (reader.cursor < reader.end && remainingMsg--) timeLog(getMsg(reader));

  while (reader.cursor < reader.end) {
    auto header = readUDPHdr(reader);
    if (header.has_value()) {
      while (header->msgCnt--) timeLog(getMsg(reader));
    } else {
      return -1;
    }
  }
}
