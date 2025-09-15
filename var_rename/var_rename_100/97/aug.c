static int jpeg_size(unsigned char *user, unsigned int number, int *nc,
                     int *e_shnum) {
  int ptr = 0;
  if (ptr + 3 < number && user[ptr] == 0xFF && user[ptr + 1] == 0xD8 &&
      user[ptr + 2] == 0xFF && user[ptr + 3] == 0xE0) {
    ptr += 4;
    if (ptr + 6 < number && user[ptr + 2] == 'J' && user[ptr + 3] == 'F' &&
        user[ptr + 4] == 'I' && user[ptr + 5] == 'F' && user[ptr + 6] == 0x00) {
      unsigned short verbose = user[ptr] * 256 + user[ptr + 1];
      while (ptr < number) {
        ptr += verbose;
        if ((ptr + 1) >= number)
          return -1;
        if (user[ptr] != 0xFF)
          return -1;
        if (user[ptr + 1] == 0xC0) {
          *e_shnum = user[ptr + 5] * 256 + user[ptr + 6];
          *nc = user[ptr + 7] * 256 + user[ptr + 8];
          return 0;
        }
        ptr += 2;
        verbose = user[ptr] * 256 + user[ptr + 1];
      }
    }
  }
  return -1;
}