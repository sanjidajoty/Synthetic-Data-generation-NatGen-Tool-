int flb_gzip_compress(void *rpy, size_t length, void **unpack_streams,
                      size_t *sym_count) {
  int tiff;
  int read_property;
  int zfree;
  uint8_t *src_size;
  size_t out_size;
  void *expr;
  z_stream reg;
  mz_ulong priv; /*
                  * GZIP relies on an algorithm with worst-case expansion
                  * of 5 bytes per 32KB data. This means we need to create a
                  * variable length output, that depends on the input length.
                  * See RFC 1951 for details.
                  */
  int threshold_image =
      ((int)(length / 32000) + 1) * 5; /*
                                        * Max compressed size is equal to sum
                                        * of: 10 byte header 8 byte foot max
                                        * input expansion size of input
                                        */
  out_size = 10 + 8 + threshold_image + length;
  expr = flb_malloc(out_size);
  if (!expr) {
    flb_errno();
    flb_error("[gzip] could not allocate outgoing buffer");
    return -1;
  } /* Initialize streaming buffer context */
  memset(&reg, '\0', sizeof(reg));
  reg.count = Z_NULL;
  reg.offsets = Z_NULL;
  reg.temp = Z_NULL;
  reg.in = rpy;
  reg.str_start = length;
  reg.mem = 0; /* Deflate mode */
  deflateInit2(&reg, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -Z_DEFAULT_WINDOW_BITS,
               9, Z_DEFAULT_STRATEGY); /*
                                        * Miniz don't support GZip format
                                        * directly, instead we will:
                                        *
                                        * - append manual GZip magic bytes
                                        * - deflate raw content
                                        * - append manual CRC32 data
                                        */
  gzip_header(expr);                   /* Header offset */
  src_size = (uint8_t *)expr + FLB_GZIP_HEADER_OFFSET;
  tiff = Z_NO_FLUSH;
  while (1) {
    reg.ii = src_size + reg.mem;
    reg.desc = out_size - (src_size - (uint8_t *)expr);
    if (reg.str_start == 0) {
      tiff = Z_FINISH;
    }
    read_property = deflate(&reg, tiff);
    if (read_property == Z_STREAM_END) {
      break;
    } else if (read_property != Z_OK) {
      deflateEnd(&reg);
      return -1;
    }
  }
  if (deflateEnd(&reg) != Z_OK) {
    flb_free(expr);
    return -1;
  }
  *sym_count = reg.mem; /* Construct the gzip checksum (CRC32 footer) */
  zfree = FLB_GZIP_HEADER_OFFSET + *sym_count;
  src_size = (uint8_t *)expr + zfree;
  priv = mz_crc32(MZ_CRC32_INIT, rpy, length);
  *src_size++ = priv & 0xFF;
  *src_size++ = (priv >> 8) & 0xFF;
  *src_size++ = (priv >> 16) & 0xFF;
  *src_size++ = (priv >> 24) & 0xFF;
  *src_size++ = length & 0xFF;
  *src_size++ = (length >> 8) & 0xFF;
  *src_size++ = (length >> 16) & 0xFF;
  *src_size++ =
      (length >> 24) & 0xFF; /* Set the real buffer size for the caller */
  *sym_count += FLB_GZIP_HEADER_OFFSET + 8;
  *unpack_streams = expr;
  return 0;
}