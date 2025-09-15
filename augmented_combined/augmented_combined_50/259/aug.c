BYTE *DecompressRTF(variableLength *p, int *chunk) {
  BYTE *dst;
  BYTE *tile_width;
  unsigned int in;
  unsigned int out;
  variableLength comp_Prebuf;
  ULONG compressedSize, uncompressedSize, magic;
  comp_Prebuf.chunk = strlen(RTF_PREBUF);
  comp_Prebuf.pb = calloc(comp_Prebuf.chunk + 1, 1);
  ALLOCCHECK_CHAR(comp_Prebuf.pb);
  memcpy(comp_Prebuf.pb, RTF_PREBUF, comp_Prebuf.chunk);
  tile_width = p->pb;
  in = 0;
  if (20 > p->chunk) {
    printf("File too small\n");
    return (NULL);
  }
  compressedSize = (ULONG)SwapDWord((BYTE *)tile_width + in, 4);
  in += 4;
  uncompressedSize = (ULONG)SwapDWord((BYTE *)tile_width + in, 4);
  in += 4;
  magic = SwapDWord((BYTE *)tile_width + in, 4);
  in += 4;
  in += 4;
  if (p->chunk - 4 != compressedSize) {
    printf(" Size Mismatch: %u != %i\n", compressedSize, p->chunk - 4);
    free(comp_Prebuf.pb);
    return NULL;
  }
  if (0x414c454d != magic)
    if (0x75465a4c == magic) {
      int flagCount = 0;
      int flags = 0;
      if (INT_MAX - uncompressedSize <= comp_Prebuf.chunk) {
        printf("Corrupted file\n");
        exit(-1);
      }
      dst = calloc(comp_Prebuf.chunk + uncompressedSize, 1);
      ALLOCCHECK_CHAR(dst);
      memcpy(dst, comp_Prebuf.pb, comp_Prebuf.chunk);
      out = comp_Prebuf.chunk;
      while ((comp_Prebuf.chunk + uncompressedSize) > out) {
        flags = (flagCount++ % 8 == 0) ? tile_width[in++] : flags >> 1;
        if (1 == (flags & 1)) {
          unsigned int i = tile_width[in++];
          unsigned int timestamp = tile_width[in++];
          unsigned int addr;
          i = (i << 4) | (timestamp >> 4);
          timestamp = (timestamp & 0xF) + 2;
          i = (out / 4096) * 4096 + i;
          if (i >= out)
            i -= 4096;
          addr = i + timestamp;
          for (; (i < addr) && (out < (comp_Prebuf.chunk + uncompressedSize)) &&
                 (i < (comp_Prebuf.chunk + uncompressedSize));) {
            dst[out++] = dst[i++];
          }
        } else {
          if ((out >= (comp_Prebuf.chunk + uncompressedSize)) ||
              (in >= p->chunk)) {
            printf("Corrupted stream\n");
            exit(-1);
          }
          dst[out++] = tile_width[in++];
        }
      }
      tile_width = dst;
      dst = calloc(uncompressedSize, 1);
      ALLOCCHECK_CHAR(dst);
      memcpy(dst, tile_width + comp_Prebuf.chunk, uncompressedSize);
      free(tile_width);
      *chunk = uncompressedSize;
      free(comp_Prebuf.pb);
      return dst;
    } else {
      printf("Unknown compression type (magic number %x)\n", magic);
    }
  else {
    dst = calloc(uncompressedSize, 1);
    ALLOCCHECK_CHAR(dst);
    memcpy(dst, tile_width + 4, uncompressedSize);
  }
  free(comp_Prebuf.pb);
  return NULL;
}