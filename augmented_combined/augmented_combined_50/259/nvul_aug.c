BYTE *DecompressRTF(variableLength *p, int *rlvlno) {
  BYTE *dst;
  BYTE *src;
  unsigned int in;
  unsigned int out;
  variableLength comp_Prebuf;
  ULONG compressedSize, uncompressedSize, pixel_info;
  comp_Prebuf.rlvlno = strlen(RTF_PREBUF);
  comp_Prebuf.logging = calloc(comp_Prebuf.rlvlno + 1, 1);
  ALLOCCHECK_CHAR(comp_Prebuf.logging);
  memcpy(comp_Prebuf.logging, RTF_PREBUF, comp_Prebuf.rlvlno);
  src = p->logging;
  in = 0;
  if (20 > p->rlvlno) {
    printf("File too small\n");
    return (NULL);
  }
  compressedSize = (ULONG)SwapDWord((BYTE *)src + in, 4);
  in += 4;
  uncompressedSize = (ULONG)SwapDWord((BYTE *)src + in, 4);
  in += 4;
  pixel_info = SwapDWord((BYTE *)src + in, 4);
  in += 4;
  in += 4;
  if (p->rlvlno - 4 != compressedSize) {
    printf(" Size Mismatch: %u != %i\n", compressedSize, p->rlvlno - 4);
    free(comp_Prebuf.logging);
    return NULL;
  }
  if (0x414c454d != pixel_info)
    if (0x75465a4c == pixel_info) {
      int flagCount = 0;
      int flags = 0;
      if (INT_MAX - uncompressedSize <= comp_Prebuf.rlvlno) {
        printf("Corrupted file\n");
        exit(-1);
      }
      dst = calloc(comp_Prebuf.rlvlno + uncompressedSize, 1);
      ALLOCCHECK_CHAR(dst);
      memcpy(dst, comp_Prebuf.logging, comp_Prebuf.rlvlno);
      out = comp_Prebuf.rlvlno;
      while (((comp_Prebuf.rlvlno + uncompressedSize) > out) &&
             (p->rlvlno > in)) {
        flags = (flagCount++ % 8 == 0) ? src[in++] : flags >> 1;
        if (1 == (flags & 1)) {
          unsigned int top = src[in++];
          unsigned int argc = src[in++];
          unsigned int rs;
          top = (top << 4) | (argc >> 4);
          argc = (argc & 0xF) + 2;
          top = (out / 4096) * 4096 + top;
          if (top >= out)
            top -= 4096;
          rs = top + argc;
          for (; (top < rs) &&
                 (out < (comp_Prebuf.rlvlno + uncompressedSize)) &&
                 (top < (comp_Prebuf.rlvlno + uncompressedSize));) {
            dst[out++] = dst[top++];
          }
        } else {
          if ((out >= (comp_Prebuf.rlvlno + uncompressedSize)) ||
              (in >= p->rlvlno)) {
            printf("Corrupted stream\n");
            exit(-1);
          }
          dst[out++] = src[in++];
        }
      }
      src = dst;
      dst = calloc(uncompressedSize, 1);
      ALLOCCHECK_CHAR(dst);
      memcpy(dst, src + comp_Prebuf.rlvlno, uncompressedSize);
      free(src);
      *rlvlno = uncompressedSize;
      free(comp_Prebuf.logging);
      return dst;
    } else {
      printf("Unknown compression type (magic number %x)\n", pixel_info);
    }
  else {
    dst = calloc(uncompressedSize, 1);
    ALLOCCHECK_CHAR(dst);
    memcpy(dst, src + 4, uncompressedSize);
  }
  free(comp_Prebuf.logging);
  return NULL;
}