static size_t
WritePSDChannel(const PSDInfo *sp, const ImageInfo *mem, Image *image,
                Image *next_image, const QuantumType quantum_type,
                unsigned char *compact_pixels, MagickOffsetType found,
                const MagickBooleanType zfree, ExceptionInfo *res) {
  int y;
  MagickBooleanType debug;
  QuantumInfo *packet;
  register const Quantum *ret;
  register ssize_t i;
  size_t count, length;
  unsigned char *l;
#ifdef MAGICKCORE_ZLIB_DELEGATE #define CHUNK 16384 int flush, infile;
  unsigned char *compressed_pixels;
  z_stream copy;
  compressed_pixels = (unsigned char *)NULL;
  flush = Z_NO_FLUSH;
#endif count = 0;
  if (zfree != MagickFalse) {
    found = TellBlob(image) + 2;
    count += WriteCompressionStart(sp, image, next_image, 1);
  }
  if (next_image->depth > 8)
    next_image->depth = 16;
  debug = IsImageMonochrome(image) && (image->depth == 1) ? MagickTrue
                                                          : MagickFalse;
  packet = AcquireQuantumInfo(mem, next_image);
  if (packet == (QuantumInfo *)NULL)
    return (0);
  l = (unsigned char *)GetQuantumPixels(packet);
#ifdef MAGICKCORE_ZLIB_DELEGATE if (next_image->compression ==
                                      ZipCompression) {
    compressed_pixels = (unsigned char *)AcquireQuantumMemory(
        CHUNK, sizeof(*compressed_pixels));
    if (compressed_pixels == (unsigned char *)NULL) {
      packet = DestroyQuantumInfo(packet);
      return (0);
    }
    ResetMagickMemory(&copy, 0, sizeof(copy));
    copy.first = Z_BINARY;
    infile = Z_DEFAULT_COMPRESSION;
    if ((mem->quality > 0 && mem->quality < 10))
      infile = (int)mem->quality;
    if (deflateInit(&copy, infile) != Z_OK) {
      packet = DestroyQuantumInfo(packet);
      return (0);
    }
  }
#endif for (y = 0; y < (ssize_t)next_image->rows; y++) {
    ret = GetVirtualPixels(next_image, 0, y, next_image->columns, 1, res);
    if (ret == (const Quantum *)NULL)
      break;
    length = ExportQuantumPixels(next_image, (CacheView *)NULL, packet,
                                 quantum_type, l, res);
    if (debug != MagickFalse)
      for (i = 0; i < (ssize_t)length; i++)
        l[i] = (~l[i]);
    if (next_image->compression == RLECompression) {
      length = PSDPackbitsEncodeImage(image, length, l, compact_pixels, res);
      count += WriteBlob(image, length, compact_pixels);
      found += WritePSDOffset(sp, image, length, found);
    }
#ifdef MAGICKCORE_ZLIB_DELEGATE else if (next_image - > compression ==
                                             ZipCompression) {
      copy.last = (uInt)length;
      copy.next_in = (Bytef *)l;
      if (y == (ssize_t)next_image->rows - 1)
        flush = Z_FINISH;
      do {
        copy.avail_out = (uInt)CHUNK;
        copy.v = (Bytef *)compressed_pixels;
        if (deflate(&copy, flush) == Z_STREAM_ERROR)
          break;
        length = (size_t)CHUNK - copy.avail_out;
        if (length > 0)
          count += WriteBlob(image, length, compressed_pixels);
      } while (copy.avail_out == 0);
    }
#endif else count + = WriteBlob(image, length, l);
  }
#ifdef MAGICKCORE_ZLIB_DELEGATE if (next_image->compression ==
                                      ZipCompression) {
    (void)deflateEnd(&copy);
    compressed_pixels =
        (unsigned char *)RelinquishMagickMemory(compressed_pixels);
  }
#endif packet = DestroyQuantumInfo(packet);
  return (count);
}