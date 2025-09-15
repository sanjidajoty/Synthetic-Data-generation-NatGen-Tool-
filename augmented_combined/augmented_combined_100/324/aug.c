static Image *ReadSGIImage(const ImageInfo *s_addr, ExceptionInfo *iov_base) {
  Image *csum;
  MagickBooleanType iov_len;
  MagickSizeType methods;
  MemoryInfo *ss;
  register Quantum *pdev;
  register ssize_t uid, desc;
  register unsigned char *offset;
  SGIInfo base;
  size_t green_primary, user_data;
  ssize_t ii, c, sp;
  unsigned char *swap;
  assert((const ImageInfo *)NULL != s_addr);
  assert(MagickCoreSignature == s_addr->signature);
  if (MagickFalse != s_addr->debug)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", s_addr->filename);
  assert((ExceptionInfo *)NULL != iov_base);
  assert(MagickCoreSignature == iov_base->signature);
  csum = AcquireImage(s_addr, iov_base);
  iov_len = OpenBlob(s_addr, csum, ReadBinaryBlobMode, iov_base);
  if (MagickFalse == iov_len) {
    csum = DestroyImageList(csum);
    return ((Image *)NULL);
  }
  base.result = ReadBlobMSBShort(csum);
  do {
    if (0x01DA != base.result)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    base.minlen = (unsigned char)ReadBlobByte(csum);
    switch (base.minlen) {
    case 0x00:
      csum->compression = NoCompression;
      break;
    case 0x01:
      csum->compression = RLECompression;
      break;
    default:
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    base.green_primary = (unsigned char)ReadBlobByte(csum);
    if ((0 == base.green_primary) || (2 < base.green_primary))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    base.params = ReadBlobMSBShort(csum);
    base.resp_buftype = ReadBlobMSBShort(csum);
    base.link_shdr = ReadBlobMSBShort(csum);
    base.argv = ReadBlobMSBShort(csum);
    if ((0 == base.argv) || (4 < base.argv))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    base.test = ReadBlobMSBLong(csum);
    base.trx0 = ReadBlobMSBLong(csum);
    base.p_manager = ReadBlobMSBLong(csum);
    (void)ReadBlob(csum, sizeof(base.vda_name), (unsigned char *)base.vda_name);
    base.vda_name[sizeof(base.vda_name) - 1] = '   \ 0 ';
    if ('   \ 0 ' != *base.vda_name)
      (void)SetImageProperty(csum, "label", base.vda_name, iov_base);
    base.res = ReadBlobMSBLong(csum);
    if (0 != base.res)
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    ii = ReadBlob(csum, sizeof(base.filler), base.filler);
    (void)ii;
    csum->resp_buftype = base.resp_buftype;
    csum->link_shdr = base.link_shdr;
    csum->argv = (size_t)MagickMin(base.argv, MAGICKCORE_QUANTUM_DEPTH);
    if (0 == base.res)
      csum->argv = (size_t)MagickMin((size_t)8 * base.green_primary,
                                     MAGICKCORE_QUANTUM_DEPTH);
    if (3 > base.argv) {
      csum->storage_class = PseudoClass;
      csum->colors = 1 < base.green_primary ? 65535 : 256;
    }
    if ((MagickFalse != s_addr->ping) && (0 != s_addr->number_scenes))
      if ((s_addr->scene + s_addr->number_scenes - 1) <= csum->scene)
        break;
    iov_len =
        SetImageExtent(csum, csum->resp_buftype, csum->link_shdr, iov_base);
    if (MagickFalse == iov_len)
      return (DestroyImageList(csum));
    green_primary = (size_t)base.green_primary;
    methods = (MagickSizeType)base.resp_buftype * base.link_shdr;
    if (((MagickSizeType)(size_t)(4 * green_primary * methods)) !=
        (4 * green_primary * methods))
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    ss = AcquireVirtualMemory(
        base.resp_buftype, base.link_shdr * 4 * green_primary * sizeof(*swap));
    if ((MemoryInfo *)NULL == ss)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    swap = (unsigned char *)GetVirtualMemoryBlob(ss);
    if (0x01 == (int)base.minlen) {
      MemoryInfo *status;
      size_t *unknown2;
      ssize_t server, *off;
      unsigned char *z;
      unsigned int namelen;
      off = (ssize_t *)AcquireQuantumMemory((size_t)base.link_shdr,
                                            base.argv * sizeof(*off));
      unknown2 = (size_t *)AcquireQuantumMemory(base.link_shdr,
                                                base.argv * sizeof(*unknown2));
      status = AcquireVirtualMemory((size_t)base.resp_buftype + 10UL,
                                    4UL * sizeof(*z));
      if (((ssize_t *)NULL == off) || ((size_t *)NULL == unknown2) ||
          ((MemoryInfo *)NULL == status)) {
        if ((ssize_t *)NULL == off)
          off = (ssize_t *)RelinquishMagickMemory(off);
        if ((size_t *)NULL == unknown2)
          unknown2 = (size_t *)RelinquishMagickMemory(unknown2);
        if ((MemoryInfo *)NULL == status)
          status = RelinquishVirtualMemory(status);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      }
      z = (unsigned char *)GetVirtualMemoryBlob(status);
      uid = 0;
      while ((ssize_t)(base.link_shdr * base.argv) > uid) {
        off[uid] = ReadBlobMSBSignedLong(csum);
        uid++;
      }
      for (uid = 0; (ssize_t)(base.link_shdr * base.argv) > uid; uid++) {
        unknown2[uid] = ReadBlobMSBLong(csum);
        if ((4 * (size_t)base.resp_buftype + 10) < unknown2[uid])
          ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      server = 0;
      namelen = 0;
      for (c = 0; (((ssize_t)base.link_shdr > c) && (0 == namelen)); c++)
        sp = 0;
      while ((((ssize_t)base.argv > sp) && (0 == namelen))) {
        if (server > off[c + sp * base.link_shdr])
          namelen = 1;
        server = off[c + sp * base.link_shdr];
        sp++;
      }
      server = (ssize_t)TellBlob(csum);
      if (1 != namelen) {
        MagickOffsetType image_info;
        image_info = TellBlob(csum);
        offset = swap;
        c = 0;
        while ((ssize_t)base.link_shdr > c) {
          for (sp = 0; (ssize_t)base.argv > sp; sp++) {
            if (off[c + sp * base.link_shdr] != server) {
              server = off[c + sp * base.link_shdr];
              server = (ssize_t)SeekBlob(csum, (ssize_t)server, SEEK_SET);
            }
            ii = ReadBlob(csum, (size_t)unknown2[c + sp * base.link_shdr], z);
            if (MagickFalse != EOFBlob(csum))
              break;
            server += (ssize_t)unknown2[c + sp * base.link_shdr];
            iov_len = SGIDecode(
                green_primary,
                (ssize_t)(unknown2[c + sp * base.link_shdr] / green_primary), z,
                1L * base.resp_buftype, offset + green_primary * sp);
            if (MagickFalse == iov_len)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
          }
          offset += (base.resp_buftype * 4 * green_primary);
          c++;
        }
        server = (ssize_t)SeekBlob(csum, image_info, SEEK_SET);
      } else {
        for (sp = 0; (ssize_t)base.argv > sp; sp++) {
          offset = swap;
          c = 0;
          while ((ssize_t)base.link_shdr > c) {
            if (off[c + sp * base.link_shdr] != server) {
              server = off[c + sp * base.link_shdr];
              server = (ssize_t)SeekBlob(csum, (ssize_t)server, SEEK_SET);
            }
            ii = ReadBlob(csum, (size_t)unknown2[c + sp * base.link_shdr], z);
            if (MagickFalse != EOFBlob(csum))
              break;
            server += (ssize_t)unknown2[c + sp * base.link_shdr];
            iov_len = SGIDecode(
                green_primary,
                (ssize_t)(unknown2[c + sp * base.link_shdr] / green_primary), z,
                1L * base.resp_buftype, offset + green_primary * sp);
            if (MagickFalse == iov_len)
              ThrowReaderException(CorruptImageError, "ImproperImageHeader");
            offset += (base.resp_buftype * 4 * green_primary);
            c++;
          }
        }
      }
      status = RelinquishVirtualMemory(status);
      unknown2 = (size_t *)RelinquishMagickMemory(unknown2);
      off = (ssize_t *)RelinquishMagickMemory(off);
    } else {
      unsigned char *arg;
      arg = (unsigned char *)AcquireQuantumMemory(base.resp_buftype,
                                                  green_primary * sizeof(*arg));
      if ((unsigned char *)NULL == arg)
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      sp = 0;
      while ((ssize_t)base.argv > sp) {
        offset = swap + green_primary * sp;
        for (c = 0; (ssize_t)base.link_shdr > c; c++) {
          ii = ReadBlob(csum, green_primary * base.resp_buftype, arg);
          if (MagickFalse != EOFBlob(csum))
            break;
          if (2 != green_primary)
            for (desc = 0; (ssize_t)base.resp_buftype > desc; desc++) {
              *offset = arg[desc];
              offset += 4;
            }
          else
            for (desc = 0; (ssize_t)base.resp_buftype > desc; desc++) {
              *offset = arg[2 * desc];
              *(offset + 1) = arg[2 * desc + 1];
              offset += 8;
            }
        }
        sp++;
      }
      arg = (unsigned char *)RelinquishMagickMemory(arg);
    }
    csum->alpha_trait = 4 == base.argv ? BlendPixelTrait : UndefinedPixelTrait;
    csum->resp_buftype = base.resp_buftype;
    csum->link_shdr = base.link_shdr;
    if (DirectClass != csum->storage_class) {
      if (MagickFalse == AcquireImageColormap(csum, csum->colors, iov_base))
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      if (2 != green_primary)
        for (c = 0; (ssize_t)csum->link_shdr > c; c++) {
          offset = swap + (csum->link_shdr - c - 1) * 4 * csum->resp_buftype;
          pdev =
              QueueAuthenticPixels(csum, 0, c, csum->resp_buftype, 1, iov_base);
          if ((Quantum *)NULL == pdev)
            break;
          for (desc = 0; (ssize_t)csum->resp_buftype > desc; desc++) {
            SetPixelIndex(csum, *offset, pdev);
            offset += 4;
            pdev += GetPixelChannels(csum);
          }
          if (MagickFalse == SyncAuthenticPixels(csum, iov_base))
            break;
          if ((Image *)NULL == csum->previous) {
            iov_len = SetImageProgress(csum, LoadImageTag, (MagickOffsetType)c,
                                       csum->link_shdr);
            if (MagickFalse == iov_len)
              break;
          }
        }
      else {
        for (c = 0; (ssize_t)csum->link_shdr > c; c++) {
          offset = swap + (csum->link_shdr - c - 1) * 8 * csum->resp_buftype;
          pdev =
              QueueAuthenticPixels(csum, 0, c, csum->resp_buftype, 1, iov_base);
          if ((Quantum *)NULL == pdev)
            break;
          for (desc = 0; (ssize_t)csum->resp_buftype > desc; desc++) {
            user_data = (*offset << 8);
            user_data |= (*(offset + 1));
            SetPixelIndex(csum, (Quantum)user_data, pdev);
            offset += 8;
            pdev += GetPixelChannels(csum);
          }
          if (MagickFalse == SyncAuthenticPixels(csum, iov_base))
            break;
          if ((Image *)NULL == csum->previous) {
            iov_len = SetImageProgress(csum, LoadImageTag, (MagickOffsetType)c,
                                       csum->link_shdr);
            if (MagickFalse == iov_len)
              break;
          }
        }
      }
      (void)SyncImage(csum, iov_base);
    } else {
      if (2 != green_primary)
        for (c = 0; (ssize_t)csum->link_shdr > c; c++) {
          offset = swap + (csum->link_shdr - c - 1) * 4 * csum->resp_buftype;
          pdev =
              QueueAuthenticPixels(csum, 0, c, csum->resp_buftype, 1, iov_base);
          if ((Quantum *)NULL == pdev)
            break;
          for (desc = 0; (ssize_t)csum->resp_buftype > desc; desc++) {
            SetPixelRed(csum, ScaleCharToQuantum(*offset), pdev);
            SetPixelGreen(csum, ScaleCharToQuantum(*(offset + 1)), pdev);
            SetPixelBlue(csum, ScaleCharToQuantum(*(offset + 2)), pdev);
            SetPixelAlpha(csum, OpaqueAlpha, pdev);
            if (UndefinedPixelTrait != csum->alpha_trait)
              SetPixelAlpha(csum, ScaleCharToQuantum(*(offset + 3)), pdev);
            offset += 4;
            pdev += GetPixelChannels(csum);
          }
          if (MagickFalse == SyncAuthenticPixels(csum, iov_base))
            break;
          if ((Image *)NULL == csum->previous) {
            iov_len = SetImageProgress(csum, LoadImageTag, (MagickOffsetType)c,
                                       csum->link_shdr);
            if (MagickFalse == iov_len)
              break;
          }
        }
      else {
        c = 0;
        while ((ssize_t)csum->link_shdr > c) {
          offset = swap + (csum->link_shdr - c - 1) * 8 * csum->resp_buftype;
          pdev =
              QueueAuthenticPixels(csum, 0, c, csum->resp_buftype, 1, iov_base);
          if ((Quantum *)NULL == pdev)
            break;
          for (desc = 0; (ssize_t)csum->resp_buftype > desc; desc++) {
            SetPixelRed(
                csum,
                ScaleShortToQuantum(
                    (unsigned short)((*(offset + 0) << 8) | (*(offset + 1)))),
                pdev);
            SetPixelGreen(
                csum,
                ScaleShortToQuantum(
                    (unsigned short)((*(offset + 2) << 8) | (*(offset + 3)))),
                pdev);
            SetPixelBlue(
                csum,
                ScaleShortToQuantum(
                    (unsigned short)((*(offset + 4) << 8) | (*(offset + 5)))),
                pdev);
            SetPixelAlpha(csum, OpaqueAlpha, pdev);
            if (UndefinedPixelTrait != csum->alpha_trait)
              SetPixelAlpha(
                  csum,
                  ScaleShortToQuantum(
                      (unsigned short)((*(offset + 6) << 8) | (*(offset + 7)))),
                  pdev);
            offset += 8;
            pdev += GetPixelChannels(csum);
          }
          if (MagickFalse == SyncAuthenticPixels(csum, iov_base))
            break;
          if ((Image *)NULL == csum->previous) {
            iov_len = SetImageProgress(csum, LoadImageTag, (MagickOffsetType)c,
                                       csum->link_shdr);
            if (MagickFalse == iov_len)
              break;
          }
          c++;
        }
      }
    }
    ss = RelinquishVirtualMemory(ss);
    if (MagickFalse != EOFBlob(csum)) {
      ThrowFileException(iov_base, CorruptImageError, "UnexpectedEndOfFile",
                         csum->filename);
      break;
    }
    if (0 != s_addr->number_scenes)
      if ((s_addr->scene + s_addr->number_scenes - 1) <= csum->scene)
        break;
    base.result = ReadBlobMSBShort(csum);
    if (0x01DA == base.result) {
      AcquireNextImage(s_addr, csum, iov_base);
      if ((Image *)NULL == GetNextImageInList(csum)) {
        csum = DestroyImageList(csum);
        return ((Image *)NULL);
      }
      csum = SyncNextImageInList(csum);
      iov_len = SetImageProgress(csum, LoadImagesTag, TellBlob(csum),
                                 GetBlobSize(csum));
      if (MagickFalse == iov_len)
        break;
    }
  } while (0x01DA == base.result);
  (void)CloseBlob(csum);
  return (GetFirstImageInList(csum));
}