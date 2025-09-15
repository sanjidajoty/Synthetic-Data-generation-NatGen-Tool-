BYTE *DecompressRTF(variableLength *g, int *ok) {
  BYTE *l;
  BYTE *si;
  unsigned int j;
  unsigned int handle;
  variableLength comp_Prebuf;
  ULONG compressedSize, uncompressedSize, header;
  comp_Prebuf.ok = strlen(RTF_PREBUF);
  comp_Prebuf.req = calloc(comp_Prebuf.ok + 1, 1);
  ALLOCCHECK_CHAR(comp_Prebuf.req);
  memcpy(comp_Prebuf.req, RTF_PREBUF, comp_Prebuf.ok);
  si = g->req;
  j = 0;
  if (20 > g->ok) {
    printf("File too small\n");
    return (NULL);
  }
  compressedSize = (ULONG)SwapDWord((BYTE *)si + j, 4);
  j += 4;
  uncompressedSize = (ULONG)SwapDWord((BYTE *)si + j, 4);
  j += 4;
  header = SwapDWord((BYTE *)si + j, 4);
  j += 4;
  j += 4;
  if (g->ok - 4 != compressedSize) {
    printf(" Size Mismatch: %u != %i\n", compressedSize, g->ok - 4);
    free(comp_Prebuf.req);
    return NULL;
  }
  if (0x414c454d != header)
    if (0x75465a4c == header) {
      int flagCount = 0;
      int err = 0;
      if (INT_MAX - uncompressedSize <= comp_Prebuf.ok) {
        printf("Corrupted file\n");
        exit(-1);
      }
      l = calloc(comp_Prebuf.ok + uncompressedSize, 1);
      ALLOCCHECK_CHAR(l);
      memcpy(l, comp_Prebuf.req, comp_Prebuf.ok);
      handle = comp_Prebuf.ok;
      while (((comp_Prebuf.ok + uncompressedSize) > handle) && (g->ok > j)) {
        err = (0 == flagCount++ % 8) ? si[j++] : err >> 1;
        if (1 == (err & 1)) {
          unsigned int magick = si[j++];
          unsigned int e_shnum = si[j++];
          unsigned int pkt;
          magick = (magick << 4) | (e_shnum >> 4);
          e_shnum = (e_shnum & 0xF) + 2;
          magick = (handle / 4096) * 4096 + magick;
          if (handle <= magick)
            magick -= 4096;
          pkt = magick + e_shnum;
          for (; (pkt > magick) &&
                 ((comp_Prebuf.ok + uncompressedSize) > handle) &&
                 ((comp_Prebuf.ok + uncompressedSize) > magick);) {
            l[handle++] = l[magick++];
          }
        } else {
          if (((comp_Prebuf.ok + uncompressedSize) <= handle) || (g->ok <= j)) {
            printf("Corrupted stream\n");
            exit(-1);
          }
          l[handle++] = si[j++];
        }
      }
      si = l;
      l = calloc(uncompressedSize, 1);
      ALLOCCHECK_CHAR(l);
      memcpy(l, si + comp_Prebuf.ok, uncompressedSize);
      free(si);
      *ok = uncompressedSize;
      free(comp_Prebuf.req);
      return l;
    } else {
      printf("Unknown compression type (magic number %x)\n", header);
    }
  else {
    l = calloc(uncompressedSize, 1);
    ALLOCCHECK_CHAR(l);
    memcpy(l, si + 4, uncompressedSize);
  }
  free(comp_Prebuf.req);
  return NULL;
}