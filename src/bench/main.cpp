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
#include "order-book.hpp"
#include "parser.hpp"

char types[7] = {'A', 'F', 'X', 'D', 'U', 'S', 'N'};

int main(int argc, char *argv[]) {
  if (argc < 3 || argc > 4) {
    std::cerr << argv[0]
              << " <path-to-input-bin> <base-price> [path-to-output-csv]\n";
    return 1;
  }

  auto fd = open(argv[1], O_RDONLY);
  if (fd < 0) {
    std::cerr << "ERROR: Could not open input data file: " << argv[1] << "\n";
    return 2;
  }

  struct stat buf;
  fstat(fd, &buf);

  auto data = static_cast<const uint8_t *>(
      mmap(nullptr, buf.st_size, PROT_READ, MAP_PRIVATE, fd, 0));
  close(fd);

  if (data == MAP_FAILED) {
    std::cerr << "Failed to map input file\n";
    return 3;
  }

  uint32_t basePrice = std::stoul(argv[2]);
  OrderBook book(basePrice);
  book.logTrades(false);
  BufReader reader(data, buf.st_size);

  std::string path = (argc >= 4) ? argv[3] : "bench-results.csv";

  std::ofstream outFile(path);
  if (!outFile.is_open()) {
    std::cerr << "Could not open output csv. Exiting...\n";
    return 4;
  }

  int tradeFile = open("trade.log", O_CREAT | O_RDWR | O_TRUNC, 0644);
  if (tradeFile < 0) std::cerr << "Couldnt log trades in trade.log file\n";
  int errorFile = open("error.log", O_CREAT | O_RDWR | O_TRUNC, 0644);
  if (errorFile < 0) std::cerr << "Couldnt log errors in error.log file\n";

  if (tradeFile >= 0) dup2(tradeFile, STDOUT_FILENO);
  if (errorFile >= 0) dup2(errorFile, STDERR_FILENO);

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
    return 5;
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

  if (tradeFile >= 0) close(tradeFile);
  if (errorFile >= 0) close(errorFile);

  munmap((void *)data, buf.st_size);
}
