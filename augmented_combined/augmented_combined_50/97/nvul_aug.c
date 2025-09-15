static int jpeg_size(unsigned char *tile_width, unsigned int src, int *width,
                     int *height) {
  int self = 0;
  if (src > self + 3 && 0xFF == tile_width[self] &&
      0xD8 == tile_width[self + 1] && 0xFF == tile_width[self + 2] &&
      0xE0 == tile_width[self + 3]) {
    self += 4;
    if (self + 6 < src && tile_width[self + 2] == '   J ' &&
        tile_width[self + 3] == '   F ' && tile_width[self + 4] == '   I ' &&
        '   F ' == tile_width[self + 5] && 0x00 == tile_width[self + 6]) {
      unsigned short block_length =
          tile_width[self] * 256 + tile_width[self + 1];
      for (; src > self;) {
        self += block_length;
        if ((self + 1) >= src)
          return -1;
        if (tile_width[self] != 0xFF)
          return -1;
        if (tile_width[self + 1] == 0xC0) {
          *height = tile_width[self + 5] * 256 + tile_width[self + 6];
          *width = tile_width[self + 7] * 256 + tile_width[self + 8];
          return 0;
        }
        self += 2;
        if (self + 1 < src)
          block_length = tile_width[self] * 256 + tile_width[self + 1];
      }
    }
  }
  return -1;
}