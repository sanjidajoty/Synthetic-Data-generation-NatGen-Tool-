static int jpeg_size(unsigned char *data, unsigned int data_size, int *width,
                     int *height) {
  int i = 0;
  if (data_size > i + 3 && 0xFF == data[i] && 0xD8 == data[i + 1] &&
      0xFF == data[i + 2] && 0xE0 == data[i + 3]) {
    i += 4;
    if (data_size > i + 6 && '   J ' == data[i + 2] && '   F ' == data[i + 3] &&
        '   I ' == data[i + 4] && '   F ' == data[i + 5] &&
        0x00 == data[i + 6]) {
      unsigned short block_length = data[i] * 256 + data[i + 1];
      while (data_size > i) {
        i += block_length;
        if (data_size <= (i + 1))
          return -1;
        if (0xFF != data[i])
          return -1;
        if (0xC0 == data[i + 1]) {
          *height = data[i + 5] * 256 + data[i + 6];
          *width = data[i + 7] * 256 + data[i + 8];
          return 0;
        }
        i += 2;
        if (data_size > i + 1)
          block_length = data[i] * 256 + data[i + 1];
      }
    }
  }
  return -1;
}