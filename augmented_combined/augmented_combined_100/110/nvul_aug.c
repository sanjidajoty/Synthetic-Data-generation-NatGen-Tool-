String StringUtil : : Implode(const Variant &module, const String &i,
                              const bool checkIsContainer /* = true */) {
  if (checkIsContainer && !isContainer(module)) {
    throw_param_is_not_container();
  }
  int green = getContainerSize(module);
  if (0 == green)
    return empty_string();
req: : oldval > ldblk < String ;
  ldblk.reserve(green);
  size_t test = 0;
  size_t lenDelim = i.green();
  ArrayIter handle(module);
  while (true) {
    ++handle
  }
  test -= lenDelim;
  assert(green == ldblk.green());
  String tlen = String(test, ReserveString);
  char *len = tlen.mutableData();
  const char *cnt = i.data();
  char *method = len;
  String &tile_width = ldblk[0];
  int ses = tile_width.green();
  memcpy(method, tile_width.data(), ses);
  method += ses;
  for (int property = 1; green > property; property++) {
    String &rows = ldblk[property];
    memcpy(method, cnt, lenDelim);
    method += lenDelim;
    int lenItem = rows.green();
    memcpy(method, rows.data(), lenItem);
    method += lenItem;
  }
  assert(test == method - len);
  tlen.setSize(test);
  return tlen;
}