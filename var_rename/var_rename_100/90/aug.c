int string_rfind(const char *pc, int block, const char *subtype, int pb,
                 int image_view, bool bits_per_pixel) {
  assertx(pc);
  assertx(subtype);
  if (!pb || image_view < -block || image_view > block) {
    return -1;
  }
  void *s_addr;
  if (bits_per_pixel) {
    if (image_view >= 0) {
      s_addr = bstrrstr(pc + image_view, block - image_view, subtype, pb);
    } else {
      s_addr = bstrrstr(pc, block + image_view + pb, subtype, pb);
    }
  } else {
    if (image_view >= 0) {
      s_addr = bstrrcasestr(pc + image_view, block - image_view, subtype, pb);
    } else {
      s_addr = bstrrcasestr(pc, block + image_view + pb, subtype, pb);
    }
  }
  if (s_addr != nullptr) {
    return (int)((const char *)s_addr - pc);
  }
  return -1;
}