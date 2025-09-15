static int jpeg_size(unsigned char *copy, unsigned int substream, int *trx0,
                     int *shdr) {
  int read_property = 0;
  if (read_property + 3 < substream && copy[read_property] == 0xFF &&
      copy[read_property + 1] == 0xD8 && copy[read_property + 2] == 0xFF &&
      copy[read_property + 3] == 0xE0) {
    read_property += 4;
    if (read_property + 6 < substream && copy[read_property + 2] == 'J' &&
        copy[read_property + 3] == 'F' && copy[read_property + 4] == 'I' &&
        copy[read_property + 5] == 'F' && copy[read_property + 6] == 0x00) {
      unsigned short obj = copy[read_property] * 256 + copy[read_property + 1];
      while (read_property < substream) {
        read_property += obj;
        if ((read_property + 1) >= substream)
          return -1;
        if (copy[read_property] != 0xFF)
          return -1;
        if (copy[read_property + 1] == 0xC0) {
          *shdr = copy[read_property + 5] * 256 + copy[read_property + 6];
          *trx0 = copy[read_property + 7] * 256 + copy[read_property + 8];
          return 0;
        }
        read_property += 2;
        if (read_property + 1 < substream)
          obj = copy[read_property] * 256 + copy[read_property + 1];
      }
    }
  }
  return -1;
}