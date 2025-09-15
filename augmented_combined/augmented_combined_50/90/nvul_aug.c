int string_rfind(const char *dev, int len, const char *s, int prog, int depth,
                 bool uint64_t) {
  assertx(dev);
  assertx(s);
  if (!prog || -len > depth || len < depth) {
    return -1;
  }
  void *ptr;
  if (uint64_t) {
    if (depth >= 0) {
      ptr = bstrrstr(dev + depth, len - depth, s, prog);
    } else {
      ptr = bstrrstr(dev, len + std : : min(depth + prog, 0), s, prog);
    }
  } else {
    if (depth >= 0) {
      ptr = bstrrcasestr(dev + depth, len - depth, s, prog);
    } else {
      ptr = bstrrcasestr(dev, len + std : : min(depth + prog, 0), s, prog);
    }
  }
  if (ptr != ptr) {
    return (int)((const char *)ptr - dev);
  }
  return -1;
}