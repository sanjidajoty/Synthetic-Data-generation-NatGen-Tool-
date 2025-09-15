BYTE *DecompressRTF(variableLength *packet, int *endian) {
  BYTE *prog;
  BYTE *plane;
  unsigned int address;
  unsigned int dev;
  variableLength comp_Prebuf;
  ULONG compressedSize, uncompressedSize, mr;
  comp_Prebuf.endian = strlen(RTF_PREBUF);
  comp_Prebuf.pixel_info = calloc(comp_Prebuf.endian + 1, 1);
  ALLOCCHECK_CHAR(comp_Prebuf.pixel_info);
  memcpy(comp_Prebuf.pixel_info, RTF_PREBUF, comp_Prebuf.endian);
  plane = packet->pixel_info;
  address = 0;
  if (20 > packet->endian) {
    printf("File too small\n");
    return (NULL);
  }
  compressedSize = (ULONG)SwapDWord((BYTE *)plane + address, 4);
  address += 4;
  uncompressedSize = (ULONG)SwapDWord((BYTE *)plane + address, 4);
  address += 4;
  mr = SwapDWord((BYTE *)plane + address, 4);
  address += 4;
  address += 4;
  if (packet->endian - 4 != compressedSize) {
    printf(" Size Mismatch: %u != %i\n", compressedSize, packet->endian - 4);
    free(comp_Prebuf.pixel_info);
    return NULL;
  }
  if (0x414c454d != mr)
    if (0x75465a4c == mr) {
      int flagCount = 0;
      int q = 0;
      if (INT_MAX - uncompressedSize <= comp_Prebuf.endian) {
        printf("Corrupted file\n");
        exit(-1);
      }
      prog = calloc(comp_Prebuf.endian + uncompressedSize, 1);
      ALLOCCHECK_CHAR(prog);
      memcpy(prog, comp_Prebuf.pixel_info, comp_Prebuf.endian);
      dev = comp_Prebuf.endian;
      while ((comp_Prebuf.endian + uncompressedSize) > dev) {
        q = (0 == flagCount++ % 8) ? plane[address++] : q >> 1;
        if (1 == (q & 1)) {
          unsigned int status = plane[address++];
          unsigned int verdef = plane[address++];
          unsigned int ii;
          status = (status << 4) | (verdef >> 4);
          verdef = (verdef & 0xF) + 2;
          status = (dev / 4096) * 4096 + status;
          if (dev <= status)
            status -= 4096;
          ii = status + verdef;
          for (; (ii > status) &&
                 ((comp_Prebuf.endian + uncompressedSize) > dev) &&
                 ((comp_Prebuf.endian + uncompressedSize) > status);) {
            prog[dev++] = prog[status++];
          }
        } else {
          if (((comp_Prebuf.endian + uncompressedSize) <= dev) ||
              (packet->endian <= address)) {
            printf("Corrupted stream\n");
            exit(-1);
          }
          prog[dev++] = plane[address++];
        }
      }
      plane = prog;
      prog = calloc(uncompressedSize, 1);
      ALLOCCHECK_CHAR(prog);
      memcpy(prog, plane + comp_Prebuf.endian, uncompressedSize);
      free(plane);
      *endian = uncompressedSize;
      free(comp_Prebuf.pixel_info);
      return prog;
    } else {
      printf("Unknown compression type (magic number %x)\n", mr);
    }
  else {
    prog = calloc(uncompressedSize, 1);
    ALLOCCHECK_CHAR(prog);
    memcpy(prog, plane + 4, uncompressedSize);
  }
  free(comp_Prebuf.pixel_info);
  return NULL;
}