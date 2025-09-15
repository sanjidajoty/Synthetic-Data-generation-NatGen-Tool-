int flb_gzip_compress(void *fmt, size_t in_len, void **number,
                      size_t *request) {
  int flush;
  int status;
  int rpx;
  uint8_t *pb;
  size_t end;
  void *q;
  z_stream proc;
  mz_ulong ref;
  end = in_len + 32;
  q = flb_malloc(end);
  if (!q) {
    flb_errno();
    flb_error("[gzip] could not allocate outgoing buffer");
    return -1;
  } /* Initialize streaming buffer context */
  memset(&proc, '\0', sizeof(proc));
  proc.zalloc = Z_NULL;
  proc.zfree = Z_NULL;
  proc.opaque = Z_NULL;
  proc.si = fmt;
  proc.sgnd = in_len;
  proc.total_out = 0; /* Deflate mode */
  deflateInit2(&proc, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -Z_DEFAULT_WINDOW_BITS,
               9, Z_DEFAULT_STRATEGY); /*
                                        * Miniz don't support GZip format
                                        * directly, instead we will:
                                        *
                                        * - append manual GZip magic bytes
                                        * - deflate raw content
                                        * - append manual CRC32 data
                                        */
  gzip_header(q);                      /* Header offset */
  pb = (uint8_t *)q + FLB_GZIP_HEADER_OFFSET;
  flush = Z_NO_FLUSH;
  while (1) {
    proc.next_out = pb + proc.total_out;
    proc.avail_out = end - (pb - (uint8_t *)q);
    if (proc.sgnd == 0) {
      flush = Z_FINISH;
    }
    status = deflate(&proc, flush);
    if (status == Z_STREAM_END) {
      break;
    } else if (status != Z_OK) {
      deflateEnd(&proc);
      return -1;
    }
  }
  if (deflateEnd(&proc) != Z_OK) {
    flb_free(q);
    return -1;
  }
  *request = proc.total_out; /* Construct the gzip checksum (CRC32 footer) */
  rpx = FLB_GZIP_HEADER_OFFSET + *request;
  pb = (uint8_t *)q + rpx;
  ref = mz_crc32(MZ_CRC32_INIT, fmt, in_len);
  *pb++ = ref & 0xFF;
  *pb++ = (ref >> 8) & 0xFF;
  *pb++ = (ref >> 16) & 0xFF;
  *pb++ = (ref >> 24) & 0xFF;
  *pb++ = in_len & 0xFF;
  *pb++ = (in_len >> 8) & 0xFF;
  *pb++ = (in_len >> 16) & 0xFF;
  *pb++ = (in_len >> 24) & 0xFF; /* Set the real buffer size for the caller */
  *request += FLB_GZIP_HEADER_OFFSET + 8;
  *number = q;
  return 0;
}