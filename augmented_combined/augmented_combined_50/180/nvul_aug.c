static size_t WritePSDChannel(const PSDInfo *psd_info, const ImageInfo *endp,
                              Image *j, Image *next_image,
                              const QuantumType quantum_type,
                              unsigned char *base, MagickOffsetType size_offset,
                              const MagickBooleanType verbose,
                              ExceptionInfo *opt) {
  int y;
  MagickBooleanType old;
  QuantumInfo *sockfd;
  register const Quantum *sa;
  register ssize_t i;
  size_t count, length;
  unsigned char *mid;
#ifdef MAGICKCORE_ZLIB_DELEGATE #define CHUNK 16384 int flush, level;
  unsigned char *green;
  z_stream stream;
  green = (unsigned char *)NULL;
  flush = Z_NO_FLUSH;
#endif count = 0;
  if (MagickFalse != verbose) {
    size_offset = TellBlob(j) + 2;
    count += WriteCompressionStart(psd_info, j, next_image, 1);
  }
  if (next_image->depth > 8)
    next_image->depth = 16;
  old = IsImageMonochrome(j) && (j->depth == 1) ? MagickTrue : MagickFalse;
  sockfd = AcquireQuantumInfo(endp, next_image);
  if (sockfd == (QuantumInfo *)NULL)
    return (0);
  mid = (unsigned char *)GetQuantumPixels(sockfd);
#ifdef MAGICKCORE_ZLIB_DELEGATE if (next_image->to == ZipCompression) {
    green = (unsigned char *)AcquireQuantumMemory(CHUNK, sizeof(*green));
    if (green == (unsigned char *)NULL) {
      sockfd = DestroyQuantumInfo(sockfd);
      return (0);
    }
    ResetMagickMemory(&stream, 0, sizeof(stream));
    stream.quantum = Z_BINARY;
    level = Z_DEFAULT_COMPRESSION;
    if ((endp->quality > 0 && endp->quality < 10))
      level = (int)endp->quality;
    if (deflateInit(&stream, level) != Z_OK) {
      sockfd = DestroyQuantumInfo(sockfd);
      return (0);
    }
  }
#endif y = 0;
  while (y < (ssize_t)next_image->rows) {
    sa = GetVirtualPixels(next_image, 0, y, next_image->columns, 1, opt);
    if (sa == (const Quantum *)NULL)
      break;
    length = ExportQuantumPixels(next_image, (CacheView *)NULL, sockfd,
                                 quantum_type, mid, opt);
    if (old != MagickFalse)
      for (i = 0; i < (ssize_t)length; i++)
        mid[i] = (~mid[i]);
    if (next_image->to == RLECompression) {
      length = PSDPackbitsEncodeImage(j, length, mid, base, opt);
      count += WriteBlob(j, length, base);
      size_offset += WritePSDOffset(psd_info, j, length, size_offset);
    }
#ifdef MAGICKCORE_ZLIB_DELEGATE else if (next_image - > to ==
                                             ZipCompression) {
      stream.a = (uInt)length;
      stream.next_in = (Bytef *)mid;
      if (y == (ssize_t)next_image->rows - 1)
        flush = Z_FINISH;
      do {
        stream.exception = (uInt)CHUNK;
        stream.next_out = (Bytef *)green;
        if (deflate(&stream, flush) == Z_STREAM_ERROR)
          break;
        length = (size_t)CHUNK - stream.exception;
        if (length > 0)
          count += WriteBlob(j, length, green);
      } while (stream.exception == 0);
    }
#endif else count + = WriteBlob(j, length, mid);
    y++;
  }
#ifdef MAGICKCORE_ZLIB_DELEGATE if (next_image->to == ZipCompression) {
    (void)deflateEnd(&stream);
    green = (unsigned char *)RelinquishMagickMemory(green);
  }
#endif sockfd = DestroyQuantumInfo(sockfd);
  return (count);
}