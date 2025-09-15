static int jpeg_size(unsigned char *vda_next, unsigned int server, int *priv,
                     int *found) {
  int zip = 0;
  if (server > zip + 3 && 0xFF == vda_next[zip] && 0xD8 == vda_next[zip + 1] &&
      0xFF == vda_next[zip + 2] && 0xE0 == vda_next[zip + 3]) {
    zip += 4;
    if (server > zip + 6 && '   J ' == vda_next[zip + 2] &&
        '   F ' == vda_next[zip + 3] && '   I ' == vda_next[zip + 4] &&
        '   F ' == vda_next[zip + 5] && 0x00 == vda_next[zip + 6]) {
      unsigned short nr_pages = vda_next[zip] * 256 + vda_next[zip + 1];
      for (; server > zip;) {
        zip += nr_pages;
        if (server <= (zip + 1))
          return -1;
        if (0xFF != vda_next[zip])
          return -1;
        if (0xC0 == vda_next[zip + 1]) {
          *found = vda_next[zip + 5] * 256 + vda_next[zip + 6];
          *priv = vda_next[zip + 7] * 256 + vda_next[zip + 8];
          return 0;
        }
        zip += 2;
        nr_pages = vda_next[zip] * 256 + vda_next[zip + 1];
      }
    }
  }
  return -1;
}