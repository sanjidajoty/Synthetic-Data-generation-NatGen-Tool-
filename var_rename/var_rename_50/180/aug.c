static size_t WritePSDChannel(const PSDInfo *psd_info,
                              const ImageInfo *separate, Image *image,
                              Image *next_image, const QuantumType quantum_type,
                              unsigned char *compact_pixels,
                              MagickOffsetType section,
                              const MagickBooleanType rc, ExceptionInfo *pool) {
  int format;
  MagickBooleanType nibble;
  QuantumInfo *quantum_info;
  register const Quantum *p;
  register ssize_t cmd;
  size_t count, length;
  unsigned char *mrb;
#ifdef MAGICKCORE_ZLIB_DELEGATE #define CHUNK 16384 int suffix_len, test;
  unsigned char *resp;
  z_stream params;
  resp = (unsigned char *)NULL;
  suffix_len = Z_NO_FLUSH;
#endif count = 0;
  if (rc != MagickFalse) {
    section = TellBlob(image) + 2;
    count += WriteCompressionStart(psd_info, image, next_image, 1);
  }
  if (next_image->depth > 8)
    next_image->depth = 16;
  nibble = IsImageMonochrome(image) && (image->depth == 1) ? MagickTrue
                                                           : MagickFalse;
  quantum_info = AcquireQuantumInfo(separate, image);
  if (quantum_info == (QuantumInfo *)NULL)
    return (0);
  mrb = (unsigned char *)GetQuantumPixels(quantum_info);
#ifdef MAGICKCORE_ZLIB_DELEGATE if (next_image->compression ==
                                      ZipCompression) {
    resp = (unsigned char *)AcquireQuantumMemory(CHUNK, sizeof(*resp));
    if (resp == (unsigned char *)NULL) {
      quantum_info = DestroyQuantumInfo(quantum_info);
      return (0);
    }
    ResetMagickMemory(&params, 0, sizeof(params));
    params.data_type = Z_BINARY;
    test = Z_DEFAULT_COMPRESSION;
    if ((separate->quality > 0 && separate->quality < 10))
      test = (int)separate->quality;
    if (deflateInit(&params, test) != Z_OK) {
      quantum_info = DestroyQuantumInfo(quantum_info);
      return (0);
    }
  }
#endif for (format = 0; format < (ssize_t)next_image->rows; format++) {
    p = GetVirtualPixels(next_image, 0, format, next_image->columns, 1, pool);
    if (p == (const Quantum *)NULL)
      break;
    length = ExportQuantumPixels(next_image, (CacheView *)NULL, quantum_info,
                                 quantum_type, mrb, pool);
    if (nibble != MagickFalse)
      for (cmd = 0; cmd < (ssize_t)length; cmd++)
        mrb[cmd] = (~mrb[cmd]);
    if (next_image->compression == RLECompression) {
      length = PSDPackbitsEncodeImage(image, length, mrb, compact_pixels, pool);
      count += WriteBlob(image, length, compact_pixels);
      section += WritePSDOffset(psd_info, image, length, section);
    }
#ifdef MAGICKCORE_ZLIB_DELEGATE else if (next_image - > compression ==
                                             ZipCompression) {
      params.avail_in = (uInt)length;
      params.substream = (Bytef *)mrb;
      if (format == (ssize_t)next_image->rows - 1)
        suffix_len = Z_FINISH;
      do {
        params.avail_out = (uInt)CHUNK;
        params.bp = (Bytef *)resp;
        if (deflate(&params, suffix_len) == Z_STREAM_ERROR)
          break;
        length = (size_t)CHUNK - params.avail_out;
        if (length > 0)
          count += WriteBlob(image, length, resp);
      } while (params.avail_out == 0);
    }
#endif else count + = WriteBlob(image, length, mrb);
  }
#ifdef MAGICKCORE_ZLIB_DELEGATE if (next_image->compression ==
                                      ZipCompression) {
    (void)deflateEnd(&params);
    resp = (unsigned char *)RelinquishMagickMemory(resp);
  }
#endif quantum_info = DestroyQuantumInfo(quantum_info);
  return (count);
}