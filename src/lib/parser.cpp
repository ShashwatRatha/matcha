#include "parser.hpp"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdint>
#include <cstring>
#include <iostream>
#include <optional>
#include "errors.hpp"
#include "itch-structs.hpp"

BufReader::BufReader(const uint8_t *data, uint32_t len)
    : cursor(data), end(data + len) {}

template <typename T>
ITCHMsg BufReader::readStruct(uint16_t& msgLen) {
  if (msgLen != sizeof(T)) {
    emitError("Stated message length does not agree with its type.");
    return ITCHStructs::NullTp();
  }

  T msg{};
  std::memcpy(&msg, cursor, msgLen);
  return msg;
}

ITCHMsg getMsg(BufReader &buf) {
  if (buf.cursor >= buf.end - 2) {
    emitError("Malformed packet.");
    buf.cursor = buf.end;
    return ITCHStructs::NullTp();
  }

  uint16_t msgLen{};
  std::memcpy(&msgLen, buf.cursor, 2);
  msgLen = bs16(msgLen);
  buf.cursor += 2;

  if (msgLen == 0 || buf.cursor >= buf.end - msgLen) {
    emitError("Malformed Packet.");
    buf.cursor = buf.end;
    return ITCHStructs::NullTp();
  }

  ITCHMsg msg = ITCHStructs::NullTp();
  switch (*(buf.cursor)) {
    case 'A':
      msg = buf.readStruct<ITCHStructs::AddOrder>(msgLen);
      break;
    case 'F':
      msg = buf.readStruct<ITCHStructs::AddOrderMPID>(msgLen);
      break;
    case 'D':
      msg = buf.readStruct<ITCHStructs::OrderDltMsg>(msgLen);
      break;
    case 'X':
      msg = buf.readStruct<ITCHStructs::OrderCancelMsg>(msgLen);
      break;
    case 'U':
      msg = buf.readStruct<ITCHStructs::OrderReplaceMsg>(msgLen);
      break;
    case 'S':
      msg = buf.readStruct<ITCHStructs::SystemMsg>(msgLen);
      break;
    default:
      break;
  }

  buf.cursor += msgLen;

  return msg;
}

std::optional<UDPHdr> readUDPHdr(BufReader &buf) {
  if (buf.cursor + 20 >= buf.end) {
    emitError("Malformed header.");
    buf.cursor = buf.end;
    return std::nullopt;
  }

  UDPHdr hdr;
  std::memcpy(&hdr, buf.cursor, 20);
  hdr.sessCnt = bs64(hdr.sessCnt);
  hdr.msgCnt = bs16(hdr.msgCnt);
  buf.cursor += 20;
  return hdr;
}

void handleMsgs(const char *path, OrderBook &book) {
  auto fd = open(path, O_RDONLY);
  if (fd < 0) {
    std::cerr << "ERROR: Could not open input data file: " << path << "\n";
    return;
  }

  struct stat st;
  fstat(fd, &st);

  auto data = static_cast<const uint8_t *>(
      mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0));
  close(fd);

  if (data == MAP_FAILED) {
    std::cerr << "Failed to map input file\n";
    return;
  }

  BufReader reader(data, st.st_size);
  while (reader.cursor < reader.end) {
    auto header = readUDPHdr(reader);
    if (header.has_value()) {
      while (header->msgCnt--) {
        book.consumeMsg(getMsg(reader));
      }
    }
  }

  munmap((void *)data, st.st_size);
}
