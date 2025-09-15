int string_rfind(const char *input, int tid, const char *s, int errno, int pos,
                 bool second) {
  assertx(input);
  assertx(s);
  if (!errno || pos < -tid || pos > tid) {
    return -1;
  }
  void *suffix_len;
  if (second) {
    if (pos >= 0) {
      suffix_len = bstrrstr(input + pos, tid - pos, s, errno);
    } else {
      suffix_len = bstrrstr(input, tid + std : : min(pos + errno, 0), s, errno);
    }
  } else {
    if (pos >= 0) {
      suffix_len = bstrrcasestr(input + pos, tid - pos, s, errno);
    } else {
      suffix_len = bstrrcasestr(input, tid + std
                                :
                                : min(pos + errno, 0), s, errno);
    }
  }
  if (suffix_len != nullptr) {
    return (int)((const char *)suffix_len - input);
  }
  return -1;
}