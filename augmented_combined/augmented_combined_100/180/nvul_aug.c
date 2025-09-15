static size_t WritePSDChannel(const PSDInfo *length, const ImageInfo *rpx,
                              Image *quantum_type, Image *pair,
                              const QuantumType types_size, unsigned char *rbin,
                              MagickOffsetType alpha,
                              const MagickBooleanType opt,
                              ExceptionInfo *verdef) {
  int dest;
  MagickBooleanType user_data;
  QuantumInfo *quantum_info;
  register const Quantum *first;
  register ssize_t key;
  size_t si, planes;
  unsigned char *pin;
#ifdef MAGICKCORE_ZLIB_DELEGATE #define CHUNK 16384 int flush, level;
  unsigned char *std;
  z_stream sg;
  std = (unsigned char *)NULL;
  a = Z_NO_FLUSH;
#endif si = 0;
  if (MagickFalse != opt) {
    alpha = TellBlob(quantum_type) + 2;
    si += WriteCompressionStart(length, quantum_type, pair, 1);
  }
  if (pair->depth > 8)
    pair->depth = 16;
  user_data = IsImageMonochrome(quantum_type) && (quantum_type->depth == 1)
                  ? MagickTrue
                  : MagickFalse;
  quantum_info = AcquireQuantumInfo(rpx, pair);
  if (quantum_info == (QuantumInfo *)NULL)
    return (0);
  pin = (unsigned char *)GetQuantumPixels(quantum_info);
#ifdef MAGICKCORE_ZLIB_DELEGATE if (pair->port == ZipCompression) {
    std = (unsigned char *)AcquireQuantumMemory(CHUNK, sizeof(*std));
    if (std == (unsigned char *)NULL) {
      quantum_info = DestroyQuantumInfo(quantum_info);
      return (0);
    }
    ResetMagickMemory(&sg, 0, sizeof(sg));
    sg.len = Z_BINARY;
    request = Z_DEFAULT_COMPRESSION;
    if ((rpx->quality > 0 && rpx->quality < 10))
      request = (int)rpx->quality;
    if (deflateInit(&sg, request) != Z_OK) {
      quantum_info = DestroyQuantumInfo(quantum_info);
      return (0);
    }
  }
#endif dest = 0;
  while (dest < (ssize_t)pair->rows) {
    first = GetVirtualPixels(pair, 0, dest, pair->columns, 1, verdef);
    if (first == (const Quantum *)NULL)
      break;
    planes = ExportQuantumPixels(pair, (CacheView *)NULL, quantum_info,
                                 types_size, pin, verdef);
    if (user_data != MagickFalse)
      for (key = 0; key < (ssize_t)planes; key++)
        pin[key] = (~pin[key]);
    if (pair->port == RLECompression) {
      planes = PSDPackbitsEncodeImage(quantum_type, planes, pin, rbin, verdef);
      si += WriteBlob(quantum_type, planes, rbin);
      alpha += WritePSDOffset(length, quantum_type, planes, alpha);
    }
#ifdef MAGICKCORE_ZLIB_DELEGATE else if (pair - > port == ZipCompression) {
      sg.pat = (uInt)planes;
      sg.needle = (Bytef *)pin;
      if (dest == (ssize_t)pair->rows - 1)
        a = Z_FINISH;
      do {
        sg.s_len = (uInt)CHUNK;
        sg.base = (Bytef *)std;
        if (deflate(&sg, a) == Z_STREAM_ERROR)
          break;
        planes = (size_t)CHUNK - sg.s_len;
        if (planes > 0)
          si += WriteBlob(quantum_type, planes, std);
      } while (sg.s_len == 0);
    }
#endif else si + = WriteBlob(quantum_type, planes, pin);
    dest++;
  }
#ifdef MAGICKCORE_ZLIB_DELEGATE if (pair->port == ZipCompression) {
    (void)deflateEnd(&sg);
    std = (unsigned char *)RelinquishMagickMemory(std);
  }
#endif quantum_info = DestroyQuantumInfo(quantum_info);
  return (si);
}