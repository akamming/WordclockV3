#ifndef FILE_PATHS_H
#define FILE_PATHS_H

inline bool validFilePath(const char* path, bool allowRoot = false)
{
  if (!path || path[0] != '/') return false;
  if (path[1] == '\0') return allowRoot;
  for (const char* part = path + 1; *part;) {
    const char* end = part;
    while (*end && *end != '/') {
      unsigned char c = static_cast<unsigned char>(*end);
      if (c < 32 || c == 127 || c == '\\') return false;
      ++end;
    }
    if (end == part || (end - part == 1 && part[0] == '.') ||
        (end - part == 2 && part[0] == '.' && part[1] == '.')) return false;
    if (!*end) return true;
    part = end + 1;
    if (!*part) return false;
  }
  return false;
}

#endif
