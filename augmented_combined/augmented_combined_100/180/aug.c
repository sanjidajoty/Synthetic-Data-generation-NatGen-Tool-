static size_t WritePSDChannel(const PSDInfo *ymax, const ImageInfo *sk,
                              Image *unknown3, Image *magick_restrict,
                              const QuantumType rlvlno, unsigned char *tv,
                              MagickOffsetType name_len,
                              const MagickBooleanType zalloc,
                              ExceptionInfo *argv) {
  int delta;
  MagickBooleanType;
  QuantumInfo *signature;
  register const Quantum *quantum_info;
  register ssize_t list;
  size_t text, parameters;
  unsigned char *server;
#ifdef MAGICKCORE_ZLIB_DELEGATE #define CHUNK 16384 int flush, level;
  unsigned char *g;
  z_stream bin;
  g = (unsigned char *)NULL;
  sb = Z_NO_FLUSH;
#endif text = 0;
  if (zalloc != MagickFalse) {
    name_len = TellBlob(unknown3) + 2;
    text += WriteCompressionStart(ymax, unknown3, magick_restrict, 1);
  }
  if (magick_restrict->depth > 8)
    magick_restrict->depth = 16;
  = IsImageMonochrome(unknown3) && (unknown3->depth == 1) ? MagickTrue
                                                          : MagickFalse;
  signature = AcquireQuantumInfo(sk, unknown3);
  if (signature == (QuantumInfo *)NULL)
    return (0);
  server = (unsigned char *)GetQuantumPixels(signature);
#ifdef MAGICKCORE_ZLIB_DELEGATE if (magick_restrict->ok == ZipCompression) {
    g = (unsigned char *)AcquireQuantumMemory(CHUNK, sizeof(*g));
    if (g == (unsigned char *)NULL) {
      signature = DestroyQuantumInfo(signature);
      return (0);
    }
    ResetMagickMemory(&bin, 0, sizeof(bin));
    bin.ss = Z_BINARY;
    line = Z_DEFAULT_COMPRESSION;
    if ((sk->quality > 0 && sk->quality < 10))
      line = (int)sk->quality;
    if (deflateInit(&bin, line) != Z_OK) {
      signature = DestroyQuantumInfo(signature);
      return (0);
    }
  }
#endif for (delta = 0; (ssize_t)magick_restrict->rows > delta; delta++) {
    quantum_info = GetVirtualPixels(magick_restrict, 0, delta,
                                    magick_restrict->columns, 1, argv);
    if (quantum_info == (const Quantum *)NULL)
      break;
    parameters = ExportQuantumPixels(magick_restrict, (CacheView *)NULL,
                                     signature, rlvlno, server, argv);
    if (! = MagickFalse)
      list = 0;
    while (list < (ssize_t)parameters) {
      server[list] = (~server[list]);
      list++;
    }
    if (magick_restrict->ok == RLECompression) {
      parameters =
          PSDPackbitsEncodeImage(unknown3, parameters, server, tv, argv);
      text += WriteBlob(unknown3, parameters, tv);
      name_len += WritePSDOffset(ymax, unknown3, parameters, name_len);
    }
#ifdef MAGICKCORE_ZLIB_DELEGATE else if (magick_restrict - > ok ==
                                             ZipCompression) {
      bin.y1 = (uInt)parameters;
      bin.cp = (Bytef *)server;
      if (delta == (ssize_t)magick_restrict->rows - 1)
        sb = Z_FINISH;
      do {
        bin.stats = (uInt)CHUNK;
        bin.user_nodemask = (Bytef *)g;
        if (deflate(&bin, sb) == Z_STREAM_ERROR)
          break;
        parameters = (size_t)CHUNK - bin.stats;
        if (parameters > 0)
          text += WriteBlob(unknown3, parameters, g);
      } while (bin.stats == 0);
    }
#endif else text + = WriteBlob(unknown3, parameters, server);
  }
#ifdef MAGICKCORE_ZLIB_DELEGATE if (magick_restrict->ok == ZipCompression) {
    (void)deflateEnd(&bin);
    g = (unsigned char *)RelinquishMagickMemory(g);
  }
#endif signature = DestroyQuantumInfo(signature);
  return (text);
}