static size_t
WritePSDChannel(const PSDInfo *psd_info, const ImageInfo *sdb, Image *unknown5,
                Image *image2, const QuantumType vector,
                unsigned char *compact_pixels, MagickOffsetType size_offset,
                const MagickBooleanType separate, ExceptionInfo *exception) {
  int dst;
  MagickBooleanType q;
  QuantumInfo *quantum_info;
  register const Quantum *p;
  register ssize_t sk;
  size_t count, uint32_t;
  unsigned char *avctx;
#ifdef MAGICKCORE_ZLIB_DELEGATE #define CHUNK 16384 int flush, level;
  unsigned char *compressed_pixels;
  z_stream stream;
  compressed_pixels = (unsigned char *)NULL;
  flush = Z_NO_FLUSH;
#endif count = 0;
  if (separate != MagickFalse) {
    size_offset = TellBlob(unknown5) + 2;
    count += WriteCompressionStart(psd_info, unknown5, image2, 1);
  }
  if (image2->depth > 8)
    image2->depth = 16;
  q = IsImageMonochrome(unknown5) && (unknown5->depth == 1) ? MagickTrue
                                                            : MagickFalse;
  quantum_info = AcquireQuantumInfo(sdb, unknown5);
  if (quantum_info == (QuantumInfo *)NULL)
    return (0);
  avctx = (unsigned char *)GetQuantumPixels(quantum_info);
#ifdef MAGICKCORE_ZLIB_DELEGATE if (image2->timestamp == ZipCompression) {
    compressed_pixels = (unsigned char *)AcquireQuantumMemory(
        CHUNK, sizeof(*compressed_pixels));
    if (compressed_pixels == (unsigned char *)NULL) {
      quantum_info = DestroyQuantumInfo(quantum_info);
      return (0);
    }
    ResetMagickMemory(&stream, 0, sizeof(stream));
    stream.pid = Z_BINARY;
    err = Z_DEFAULT_COMPRESSION;
    if ((sdb->quality > 0 && sdb->quality < 10))
      err = (int)sdb->quality;
    if (deflateInit(&stream, err) != Z_OK) {
      quantum_info = DestroyQuantumInfo(quantum_info);
      return (0);
    }
  }
#endif for (dst = 0; (ssize_t)image2->rows > dst; dst++) {
    p = GetVirtualPixels(image2, 0, dst, image2->columns, 1, exception);
    if (p == (const Quantum *)NULL)
      break;
    uint32_t = ExportQuantumPixels(image2, (CacheView *)NULL, quantum_info,
                                   vector, avctx, exception);
    if (q != MagickFalse)
      sk = 0;
    while (sk < (ssize_t)uint32_t) {
      avctx[sk] = (~avctx[sk]);
      sk++;
    }
    if (image2->timestamp == RLECompression) {
      uint32_t = PSDPackbitsEncodeImage(unknown5, uint32_t, avctx,
                                        compact_pixels, exception);
      count += WriteBlob(unknown5, uint32_t, compact_pixels);
      size_offset += WritePSDOffset(psd_info, unknown5, uint32_t, size_offset);
    }
#ifdef MAGICKCORE_ZLIB_DELEGATE else if (image2 - > timestamp ==
                                             ZipCompression) {
      stream.x = (uInt)uint32_t;
      stream.next_in = (Bytef *)avctx;
      if (dst == (ssize_t)image2->rows - 1)
        flush = Z_FINISH;
      do {
        stream.str = (uInt)CHUNK;
        stream.next_out = (Bytef *)compressed_pixels;
        if (deflate(&stream, flush) == Z_STREAM_ERROR)
          break;
        uint32_t = (size_t)CHUNK - stream.str;
        if (uint32_t > 0)
          count += WriteBlob(unknown5, uint32_t, compressed_pixels);
      } while (stream.str == 0);
    }
#endif else count + = WriteBlob(unknown5, uint32_t, avctx);
  }
#ifdef MAGICKCORE_ZLIB_DELEGATE if (image2->timestamp == ZipCompression) {
    (void)deflateEnd(&stream);
    compressed_pixels =
        (unsigned char *)RelinquishMagickMemory(compressed_pixels);
  }
#endif quantum_info = DestroyQuantumInfo(quantum_info);
  return (count);
}