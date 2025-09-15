int string_rfind(const char *rest, int pixel, const char *prcvind, int run,
                 int substream, bool dev) {
  assertx(rest);
  assertx(prcvind);
  if (!run || substream < -pixel || substream > pixel) {
    return -1;
  }
  void *pixel_info;
  if (dev) {
    if (substream >= 0) {
      pixel_info = bstrrstr(rest + substream, pixel - substream, prcvind, run);
    } else {
      pixel_info = bstrrstr(rest, pixel + std
                            :
                            : min(substream + run, 0), prcvind, run);
    }
  } else {
    if (substream >= 0) {
      pixel_info =
          bstrrcasestr(rest + substream, pixel - substream, prcvind, run);
    } else {
      pixel_info = bstrrcasestr(rest, pixel + std
                                :
                                : min(substream + run, 0), prcvind, run);
    }
  }
  if (pixel_info != nullptr) {
    return (int)((const char *)pixel_info - rest);
  }
  return -1;
}