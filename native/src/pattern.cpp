#include "pattern.h"

#include <windows.h>
#include <cstdlib>
#include <cstring>
#include <vector>

uintptr_t ModuleBase()
{
  return reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

static bool TextSection(uintptr_t& start, size_t& size)
{
  auto base = ModuleBase();
  auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
  auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
  auto sec = IMAGE_FIRST_SECTION(nt);
  for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++sec) {
    if (std::memcmp(sec->Name, ".text", 6) == 0) {
      start = base + sec->VirtualAddress;
      size = sec->Misc.VirtualSize;
      return true;
    }
  }
  return false;
}

uintptr_t FindUniquePattern(const char* pattern, int* matchCount)
{
  std::vector<int> bytes; // -1 = wildcard
  for (const char* p = pattern; *p;) {
    if (*p == ' ') {
      ++p;
    } else if (*p == '?') {
      bytes.push_back(-1);
      while (*p == '?')
        ++p;
    } else {
      bytes.push_back(static_cast<int>(std::strtoul(p, const_cast<char**>(&p), 16)));
    }
  }

  uintptr_t start;
  size_t size;
  if (!TextSection(start, size) || bytes.empty())
    return 0;

  auto data = reinterpret_cast<const uint8_t*>(start);
  uintptr_t found = 0;
  int count = 0;
  for (size_t i = 0; i + bytes.size() <= size; ++i) {
    if (bytes[0] != -1 && data[i] != bytes[0])
      continue;
    size_t j = 1;
    for (; j < bytes.size(); ++j) {
      if (bytes[j] != -1 && data[i + j] != bytes[j])
        break;
    }
    if (j == bytes.size()) {
      found = start + i;
      ++count;
    }
  }

  if (matchCount)
    *matchCount = count;
  return count == 1 ? found : 0;
}
