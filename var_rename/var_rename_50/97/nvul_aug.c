static int jpeg_size(unsigned char *data, unsigned int offset, int *width,
                     int *opacity) {
  int data_size = 0;
  if (data_size + 3 < offset && data[data_size] == 0xFF &&
      data[data_size + 1] == 0xD8 && data[data_size + 2] == 0xFF &&
      data[data_size + 3] == 0xE0) {
    data_size += 4;
    if (data_size + 6 < offset && data[data_size + 2] == 'J' &&
        data[data_size + 3] == 'F' && data[data_size + 4] == 'I' &&
        data[data_size + 5] == 'F' && data[data_size + 6] == 0x00) {
      unsigned short block_length = data[data_size] * 256 + data[data_size + 1];
      while (data_size < offset) {
        data_size += block_length;
        if ((data_size + 1) >= offset)
          return -1;
        if (data[data_size] != 0xFF)
          return -1;
        if (data[data_size + 1] == 0xC0) {
          *opacity = data[data_size + 5] * 256 + data[data_size + 6];
          *width = data[data_size + 7] * 256 + data[data_size + 8];
          return 0;
        }
        data_size += 2;
        if (data_size + 1 < offset)
          block_length = data[data_size] * 256 + data[data_size + 1];
      }
    }
  }
  return -1;
}