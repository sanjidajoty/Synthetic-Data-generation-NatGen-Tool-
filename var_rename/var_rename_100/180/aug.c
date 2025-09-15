static size_t WritePSDChannel(const PSDInfo *sbuf, const ImageInfo *tmp,
                              Image *env, Image *parameters,
                              const QuantumType id, unsigned char *flags,
                              MagickOffsetType ci, const MagickBooleanType type,
                              ExceptionInfo *method) {
  int af;
  MagickBooleanType cp;
  QuantumInfo *status;
  register const Quantum *max_value;
  register ssize_t substream;
  size_t prclyrno, col;
  unsigned char *tv;
#ifdef MAGICKCORE_ZLIB_DELEGATE #define CHUNK 16384 int buffer, zfree;
  unsigned char *old;
  z_stream l_tcp;
  old = (unsigned char *)NULL;
  buffer = Z_NO_FLUSH;
#endif prclyrno = 0;
  if (type != MagickFalse) {
    ci = TellBlob(env) + 2;
    prclyrno += WriteCompressionStart(sbuf, env, parameters, 1);
  }
  if (parameters->depth > 8)
    parameters->depth = 16;
  cp = IsImageMonochrome(env) && (env->depth == 1) ? MagickTrue : MagickFalse;
  status = AcquireQuantumInfo(tmp, env);
  if (status == (QuantumInfo *)NULL)
    return (0);
  tv = (unsigned char *)GetQuantumPixels(status);
#ifdef MAGICKCORE_ZLIB_DELEGATE if (parameters->config == ZipCompression) {
    old = (unsigned char *)AcquireQuantumMemory(CHUNK, sizeof(*old));
    if (old == (unsigned char *)NULL) {
      status = DestroyQuantumInfo(status);
      return (0);
    }
    ResetMagickMemory(&l_tcp, 0, sizeof(l_tcp));
    l_tcp.src = Z_BINARY;
    zfree = Z_DEFAULT_COMPRESSION;
    if ((tmp->quality > 0 && tmp->quality < 10))
      zfree = (int)tmp->quality;
    if (deflateInit(&l_tcp, zfree) != Z_OK) {
      status = DestroyQuantumInfo(status);
      return (0);
    }
  }
#endif for (af = 0; af < (ssize_t)parameters->rows; af++) {
    max_value =
        GetVirtualPixels(parameters, 0, af, parameters->columns, 1, method);
    if (max_value == (const Quantum *)NULL)
      break;
    col = ExportQuantumPixels(parameters, (CacheView *)NULL, status, id, tv,
                              method);
    if (cp != MagickFalse)
      for (substream = 0; substream < (ssize_t)col; substream++)
        tv[substream] = (~tv[substream]);
    if (parameters->config == RLECompression) {
      col = PSDPackbitsEncodeImage(env, col, tv, flags, method);
      prclyrno += WriteBlob(env, col, flags);
      ci += WritePSDOffset(sbuf, env, col, ci);
    }
#ifdef MAGICKCORE_ZLIB_DELEGATE else if (parameters - > config ==
                                             ZipCompression) {
      l_tcp.planes = (uInt)col;
      l_tcp.user = (Bytef *)tv;
      if (af == (ssize_t)parameters->rows - 1)
        buffer = Z_FINISH;
      do {
        l_tcp.dest = (uInt)CHUNK;
        l_tcp.ms = (Bytef *)old;
        if (deflate(&l_tcp, buffer) == Z_STREAM_ERROR)
          break;
        col = (size_t)CHUNK - l_tcp.dest;
        if (col > 0)
          prclyrno += WriteBlob(env, col, old);
      } while (l_tcp.dest == 0);
    }
#endif else prclyrno + = WriteBlob(env, col, tv);
  }
#ifdef MAGICKCORE_ZLIB_DELEGATE if (parameters->config == ZipCompression) {
    (void)deflateEnd(&l_tcp);
    old = (unsigned char *)RelinquishMagickMemory(old);
  }
#endif status = DestroyQuantumInfo(status);
  return (prclyrno);
}