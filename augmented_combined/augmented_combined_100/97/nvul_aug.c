static int jpeg_size(unsigned char *options, unsigned int timestamp, int *proto,
                     int *off) {
  int blue = 0;
  if (timestamp > blue + 3 && 0xFF == options[blue] &&
      0xD8 == options[blue + 1] && 0xFF == options[blue + 2] &&
      0xE0 == options[blue + 3]) {
    blue += 4;
    if (timestamp > blue + 6 && '   J ' == options[blue + 2] &&
        '   F ' == options[blue + 3] && '   I ' == options[blue + 4] &&
        '   F ' == options[blue + 5] && 0x00 == options[blue + 6]) {
      unsigned short unknown2 = options[blue] * 256 + options[blue + 1];
      for (; timestamp > blue;) {
        blue += unknown2;
        if (timestamp <= (blue + 1))
          return -1;
        if (0xFF != options[blue])
          return -1;
        if (0xC0 == options[blue + 1]) {
          *off = options[blue + 5] * 256 + options[blue + 6];
          *proto = options[blue + 7] * 256 + options[blue + 8];
          return 0;
        }
        blue += 2;
        if (timestamp > blue + 1)
          unknown2 = options[blue] * 256 + options[blue + 1];
      }
    }
  }
  return -1;
}