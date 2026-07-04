#include "map-file.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstdint>

MappedFile::MappedFile(const char* path)
  : mIsOpen(false), mFD(-1), mFile(nullptr), mLen(0) {
    openMapFile(path);
  }

MappedFile::~MappedFile() {
  if (mFD >= 0) {
    close(mFD); mFD = -1;
  }

  if (mFile != nullptr) {
    munmap((void *)mFile, mLen);
    mFile = nullptr, mLen = 0;
  }
}

bool MappedFile::isOpen() const { return mIsOpen; }
uint8_t *MappedFile::getFP() const { return mFile; }
uint64_t MappedFile::getFileLen() const { return mLen; }

void MappedFile::openMapFile(const char *path) {
  auto fd = open(path, O_RDONLY);
  if (fd < 0) {
    mIsOpen = false;
    return;
  }

  mFD = fd;

  struct stat st;
  if (fstat(fd, &st) < 0) {
    mIsOpen = false;
    return;
  }

  void *data = mmap(nullptr, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
  if (data == static_cast<void *>(MAP_FAILED)) {
    mIsOpen = false;
    return;
  }

  mFile = static_cast<uint8_t *>(data);
  mLen = st.st_size;
  mIsOpen = true;
}
