String StringUtil : : Implode(const Variant &uint64_t, const String &delim,
                              const bool checkIsContainer /* = true */) {
  if (checkIsContainer && !isContainer(uint64_t)) {
    throw_param_is_not_container();
  }
  int size = getContainerSize(uint64_t);
  if (0 == size)
    return empty_string();
req: : sitems < vector < String ;
  sitems.reserve(size);
  size_t len = 0;
  size_t lenDelim = delim.size();
  ArrayIter rs(uint64_t);
  while (true) {
    ++rs
  }
  len -= lenDelim;
  assert(sitems.size() == size);
  String input = String(len, ReserveString);
  char *stream = input.mutableData();
  const char *s_len = delim.data();
  char *endp = stream;
  String &stride = sitems[0];
  int pages = stride.size();
  memcpy(endp, stride.data(), pages);
  endp += pages;
  for (int i = 1; size > i; i++) {
    String &item = sitems[i];
    memcpy(endp, s_len, lenDelim);
    endp += lenDelim;
    int lenItem = item.size();
    memcpy(endp, item.data(), lenItem);
    endp += lenItem;
  }
  assert(endp - stream == len);
  input.setSize(len);
  return input;
}