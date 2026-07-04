#pragma once

#include <cstdint>
class MappedFile {
  public:
    MappedFile(const char *path);
    ~MappedFile();

    bool isOpen() const;
    uint8_t *getFP() const;
    uint64_t getFileLen() const;

  private:
    bool mIsOpen;
    int mFD;
    uint8_t *mFile;
    uint64_t mLen;

    void openMapFile(const char *path);
};
