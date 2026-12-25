#include <cstdio>
#include <cstdlib>
#include <new>

#include "../bench/include/map-file.h"
#include "../include/lib/order-book.hpp"
#include "../include/lib/parser.hpp"

static bool counting = false;
static long allocations = 0;

void* operator new(std::size_t n) {
  if (counting) ++allocations;
  if (void* p = std::malloc(n ? n : 1)) return p;
  throw std::bad_alloc{};
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, std::size_t) noexcept { std::free(p); }

int main(int argc, char** argv) {
  if (argc != 2) return 2;
  MappedFile file(argv[1]);
  BufReader reader(file.getFP(), file.getFileLen());
  OrderBook book(1000000);
  book.printLogs(false);

  while (reader.cursor < reader.end) {
    auto header = readUDPHdr(reader);
    if (header.has_value()) {
      while (header->msgCnt--) {
        auto msg = getMsg(reader);
        counting = true;   // count only the book's work
        book.consumeMsg(msg);
        counting = false;
      }
    }
  }
  std::printf("allocations: %ld\n", allocations);
  return allocations != 0;
}
