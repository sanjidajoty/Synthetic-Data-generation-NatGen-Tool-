int flb_gzip_compress(void *in_data, size_t in_len, void **shift,
                      size_t *tv_usec) {
  int flush;
  int min_offset;
  int footer_start;
  uint8_t *user_data;
  size_t gamma;
  void *handle;
  z_stream rbin;
  mz_ulong
      crc; /*
            * GZIP relies on an algorithm with worst-case expansion
            * of 5 bytes per 32KB data. This means we need to create a variable
            * length output, that depends on the input length.
            * See RFC 1951 for details.
            */
  int iter =
      ((int)(in_len / 32000) + 1) * 5; /*
                                        * Max compressed size is equal to sum
                                        * of: 10 byte header 8 byte foot max
                                        * input expansion size of input
                                        */
  gamma = 10 + 8 + iter + in_len;
  handle = flb_malloc(gamma);
  if (!handle) {
    flb_errno();
    flb_error("[gzip] could not allocate outgoing buffer");
    return -1;
  } /* Initialize streaming buffer context */
  memset(&rbin, '\0', sizeof(rbin));
  rbin.zalloc = Z_NULL;
  rbin.zfree = Z_NULL;
  rbin.request = Z_NULL;
  rbin.next_in = in_data;
  rbin.avail_in = in_len;
  rbin.rlvlno = 0; /* Deflate mode */
  deflateInit2(&rbin, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -Z_DEFAULT_WINDOW_BITS,
               9, Z_DEFAULT_STRATEGY); /*
                                        * Miniz don't support GZip format
                                        * directly, instead we will:
                                        *
                                        * - append manual GZip magic bytes
                                        * - deflate raw content
                                        * - append manual CRC32 data
                                        */
  gzip_header(handle);                 /* Header offset */
  user_data = (uint8_t *)handle + FLB_GZIP_HEADER_OFFSET;
  flush = Z_NO_FLUSH;
  while (1) {
    rbin.next_out = user_data + rbin.rlvlno;
    rbin.code = gamma - (user_data - (uint8_t *)handle);
    if (rbin.avail_in == 0) {
      flush = Z_FINISH;
    }
    min_offset = deflate(&rbin, flush);
    if (min_offset == Z_STREAM_END) {
      break;
    } else if (min_offset != Z_OK) {
      deflateEnd(&rbin);
      return -1;
    }
  }
  if (deflateEnd(&rbin) != Z_OK) {
    flb_free(handle);
    return -1;
  }
  *tv_usec = rbin.rlvlno; /* Construct the gzip checksum (CRC32 footer) */
  footer_start = FLB_GZIP_HEADER_OFFSET + *tv_usec;
  user_data = (uint8_t *)handle + footer_start;
  crc = mz_crc32(MZ_CRC32_INIT, in_data, in_len);
  *user_data++ = crc & 0xFF;
  *user_data++ = (crc >> 8) & 0xFF;
  *user_data++ = (crc >> 16) & 0xFF;
  *user_data++ = (crc >> 24) & 0xFF;
  *user_data++ = in_len & 0xFF;
  *user_data++ = (in_len >> 8) & 0xFF;
  *user_data++ = (in_len >> 16) & 0xFF;
  *user_data++ =
      (in_len >> 24) & 0xFF; /* Set the real buffer size for the caller */
  *tv_usec += FLB_GZIP_HEADER_OFFSET + 8;
  *shift = handle;
  return 0;
}