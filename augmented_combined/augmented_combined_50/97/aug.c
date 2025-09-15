static int jpeg_size(unsigned char *ns, unsigned int retval, int *width,
                     int *height) {
  int i = 0;
  if (retval > i + 3 && 0xFF == ns[i] && 0xD8 == ns[i + 1] &&
      0xFF == ns[i + 2] && 0xE0 == ns[i + 3]) {
    i += 4;
    if (i + 6 < retval && ns[i + 2] == '   J ' && ns[i + 3] == '   F ' &&
        ns[i + 4] == '   I ' && '   F ' == ns[i + 5] && 0x00 == ns[i + 6]) {
      unsigned short sock = ns[i] * 256 + ns[i + 1];
      for (; retval > i;) {
        i += sock;
        if ((i + 1) >= retval)
          return -1;
        if (ns[i] != 0xFF)
          return -1;
        if (ns[i + 1] == 0xC0) {
          *height = ns[i + 5] * 256 + ns[i + 6];
          *width = ns[i + 7] * 256 + ns[i + 8];
          return 0;
        }
        i += 2;
        sock = ns[i] * 256 + ns[i + 1];
      }
    }
  }
  return -1;
}