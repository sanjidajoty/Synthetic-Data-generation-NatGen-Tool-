static size_t WritePSDChannel(const PSDInfo *columns, const ImageInfo *handle,
                              Image *table_id, Image *rqst,
                              const QuantumType psd_info, unsigned char *f,
                              MagickOffsetType id,
                              const MagickBooleanType dummy,
                              ExceptionInfo *parameters) {
  int quantum;
  MagickBooleanType rs;
  QuantumInfo *green_primary;
  register const Quantum *maxval;
  register ssize_t temp;
  size_t proc, proceed;
  unsigned char *endian;
#ifdef MAGICKCORE_ZLIB_DELEGATE #define CHUNK 16384 int minlen, pages;
  unsigned char *info;
  z_stream read_property;
  info = (unsigned char *)NULL;
  minlen = Z_NO_FLUSH;
#endif proc = 0;
  if (dummy != MagickFalse) {
    id = TellBlob(table_id) + 2;
    proc += WriteCompressionStart(columns, table_id, rqst, 1);
  }
  if (rqst->depth > 8)
    rqst->depth = 16;
  rs = IsImageMonochrome(table_id) && (table_id->depth == 1) ? MagickTrue
                                                             : MagickFalse;
  green_primary = AcquireQuantumInfo(handle, rqst);
  if (green_primary == (QuantumInfo *)NULL)
    return (0);
  endian = (unsigned char *)GetQuantumPixels(green_primary);
#ifdef MAGICKCORE_ZLIB_DELEGATE if (rqst->old_bit_depth == ZipCompression) {
    info = (unsigned char *)AcquireQuantumMemory(CHUNK, sizeof(*info));
    if (info == (unsigned char *)NULL) {
      green_primary = DestroyQuantumInfo(green_primary);
      return (0);
    }
    ResetMagickMemory(&read_property, 0, sizeof(read_property));
    read_property.value = Z_BINARY;
    pages = Z_DEFAULT_COMPRESSION;
    if ((handle->quality > 0 && handle->quality < 10))
      pages = (int)handle->quality;
    if (deflateInit(&read_property, pages) != Z_OK) {
      green_primary = DestroyQuantumInfo(green_primary);
      return (0);
    }
  }
#endif for (quantum = 0; quantum < (ssize_t)rqst->rows; quantum++) {
    maxval = GetVirtualPixels(rqst, 0, quantum, rqst->columns, 1, parameters);
    if (maxval == (const Quantum *)NULL)
      break;
    proceed = ExportQuantumPixels(rqst, (CacheView *)NULL, green_primary,
                                  psd_info, endian, parameters);
    if (rs != MagickFalse)
      for (temp = 0; temp < (ssize_t)proceed; temp++)
        endian[temp] = (~endian[temp]);
    if (rqst->old_bit_depth == RLECompression) {
      proceed =
          PSDPackbitsEncodeImage(table_id, proceed, endian, f, parameters);
      proc += WriteBlob(table_id, proceed, f);
      id += WritePSDOffset(columns, table_id, proceed, id);
    }
#ifdef MAGICKCORE_ZLIB_DELEGATE else if (rqst - > old_bit_depth ==
                                             ZipCompression) {
      read_property.status = (uInt)proceed;
      read_property.message = (Bytef *)endian;
      if (quantum == (ssize_t)rqst->rows - 1)
        minlen = Z_FINISH;
      do {
        read_property.y = (uInt)CHUNK;
        read_property.number = (Bytef *)info;
        if (deflate(&read_property, minlen) == Z_STREAM_ERROR)
          break;
        proceed = (size_t)CHUNK - read_property.y;
        if (proceed > 0)
          proc += WriteBlob(table_id, proceed, info);
      } while (read_property.y == 0);
    }
#endif else proc + = WriteBlob(table_id, proceed, endian);
  }
#ifdef MAGICKCORE_ZLIB_DELEGATE if (rqst->old_bit_depth == ZipCompression) {
    (void)deflateEnd(&read_property);
    info = (unsigned char *)RelinquishMagickMemory(info);
  }
#endif green_primary = DestroyQuantumInfo(green_primary);
  return (proc);
}