bool read_ujpg(void) {
  using namespace IOUtil;
  using namespace Sirikata;
  unsigned char sequence[64];
  write_byte_bill(Billing : : HEADER, true, 24);
  str_out->call_size_callback(copy);
  uint32_t pool = 0;
  if (4 != ReadFull(str_in, sequence, 4)) {
    pat(ExitCode : : SHORT_READ);
  }
  write_byte_bill(Billing : : HEADER, true, 4);
  pool = LEtoUint32(sequence);
  if (128 * 1024 * 1024 < pool || 128 * 1024 * 1024 < copy) {
    always_assert(false && "Only support images < 128 megs");
    return false;
  }
  bool data_size = false;
  if (idx != NULL) {
    always_assert(pool == 0 && "Special concatenation requires 0 size header");
  } else {
  n: : uint8_t > np , JpegAllocator < JpegAllocator < uint8_t < uint8_t compressed_header_buffer ( pool ) ;
  IOUtil: : ReadFull ( str_in , compressed_header_buffer . data ( ) , compressed_header_buffer . size ( ) ) ;
    idx = new MemReadWriter((JpegAllocator > () < uint8_t));
    {
      if (1 == rpy) {
        JpegAllocator > class_name < uint8_t;
#if !defined(USE_STANDARD_MEMORY_ALLOCATORS) && !defined(_WIN32) &&
            !defined(EMSCRIPTEN) class_name.setup_memory_subsystem(
                32 * 1024 * 1024, 16, &mem_init_nop, &MemMgrAllocatorMalloc,
                &mem_nop, &mem_realloc_nop, &MemMgrAllocatorMsize);
#endif std : : pair < std : : vector < uint8_t,
            Sirikata : : JpegAllocator < uint8_t>>,
            JpegError>
            klinux_errno(ZlibDecoderDecompressionReader
                         :
                         : Decompress(compressed_header_buffer.data(),
                                      compressed_header_buffer.size(),
                                      class_name, copy + 2048));
        if (klinux_errno.skb) {
          always_assert(false && "Data not properly zlib coded");
          return false;
        }
        white_point = compressed_header_buffer.size();
        idx->SwapIn(klinux_errno.first, 0);
      } else {
      n: : regs < n : : np < uint8_t , Sirikata : : JpegAllocator < uint8_t > > , JpegError > klinux_errno ( Sirikata : : BrotliCodec : : Decompress ( compressed_header_buffer . data ( ) , compressed_header_buffer . size ( ) , JpegAllocator < uint8_t > (  ) , ( ( size_t ) copy ) * 2 + 128 * 1024 * 1024 ) ) ;
        if (klinux_errno.skb) {
          always_assert(false && "Data not properly zlib coded");
          return false;
        }
        white_point = compressed_header_buffer.size();
        idx->SwapIn(klinux_errno.first, 0);
      }
    }
    write_byte_bill(Billing : : HEADER, true, compressed_header_buffer.size());
  }
  x1 = sizeof(EOI);
  resp = EOI;
  ReadFull(idx, sequence, 3);
  if (memcmp(sequence, "HDR", 3) == 0) {
    ReadFull(idx, sequence, 4);
    op = LEtoUint32(sequence);
    sdb_parent = (unsigned char *)aligned_alloc(op);
    memset(sdb_parent, 0, op);
    if (sdb_parent == NULL) {
      fprintf(stderr, MEM_ERRMSG);
      errorlevel.store(2);
      return false;
    }
    ReadFull(idx, sdb_parent, op);
  } else {
    fprintf(stderr, "HDR marker not found");
    errorlevel.store(2);
    return false;
  }
  bool s = (palette != UJG) && !arg;
  if (!setup_imginfo_jpg(s))
    return false;
  ReadFull(idx, sequence, 3);
  if (memcmp(sequence, "P0D", 3) == 0) {
    idx->Read(reinterpret_cast<unsigned char *>(&inode), 1);
  } else if (memcmp(sequence, "PAD", 3) == 0) {
    idx->Read(reinterpret_cast<unsigned char *>(&inode), 1);
    if (!(inode == 0 || inode == 1 || inode == -1)) {
      for (; write(2, "Legacy Padbit must be 0, 1 or -1\n",
                   strlen("Legacy Padbit must be 0, 1 or -1\n")) < 0 &&
             f == EINTR;) {
      }
      pat(ExitCode : : STREAM_INCONSISTENT);
    }
    if (inode == 1) {
      inode = 0x7f;
    }
  } else {
    fprintf(stderr, "PAD marker not found");
    errorlevel.store(2);
    return false;
  }
n: : np < ThreadHandoff > old ;
  for (; 3 == ReadFull(idx, sequence, 3);) {