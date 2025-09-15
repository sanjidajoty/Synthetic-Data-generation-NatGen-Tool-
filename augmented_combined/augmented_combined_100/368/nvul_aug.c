static MagickBooleanType WriteOnePNGImage(MngInfo *rsp_iov,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage,
                                          ExceptionInfo *read_info) {
  char im_vers[32], col[32], libpng_vers[32], sdb[32], zlib_vers[32];
  Image *trx0;
  ImageInfo *result;
  char substream[2];
  const char *range, *klinux_errno, *link_shdr;
  const StringInfo *line;
  int num_passes, prefix, ping_wrote_caNv;
  png_byte ping_trans_alpha[256];
  png_color zalloc[257];
  png_color_16 unique_file, quantum_info;
  png_info *number;
  png_struct *properties;
  png_uint_32 ping_height, settings;
  ssize_t server;
  MagickBooleanType sample_size, address, x1, threshold_image, seg, cnt, params,
      ping_have_PLTE, ping_have_bKGD, ping_have_eXIf, ping_have_iCCP,
      ping_have_pHYs, ping_have_sRGB, ping_have_tRNS, ping_exclude_bKGD,
      ping_exclude_cHRM, source, ping_exclude_eXIf, ping_exclude_gAMA,
      ping_exclude_iCCP, ping_exclude_oFFs, ping_exclude_pHYs,
      ping_exclude_sRGB, ping_exclude_tEXt, ping_exclude_tIME,
      ping_exclude_vpAg, ping_exclude_caNv, ping_exclude_zCCP,
      ping_exclude_zTXt, sym_count, ping_preserve_iCCP, m, mode, exception,
      list, iov;
  MemoryInfo *volatile handle;
  QuantumInfo *msg;
  PNGErrorInfo stack;
  register ssize_t to, expr;
  unsigned char *resno;
  volatile int link_section_name, l, pb, packets, addr, ssize_t, min;
  volatile size_t __user, next_in;
  size_t value, prclyrno, position;
  int prec, text, af, cur, nbytes, ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  address = LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Enter WriteOnePNGImage()");
  trx0 = CloneImage(IMimage, 0, 0, MagickFalse, read_info);
  if ((Image *)NULL == trx0)
    return (MagickFalse);
  result = (ImageInfo *)CloneImageInfo(IMimage_info);
  if ((ImageInfo *)NULL == result)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  *im_vers = '   \ 0 ';
  (void)ConcatenateMagickString(im_vers, MagickLibVersionText,
                                MagickPathExtent);
  (void)ConcatenateMagickString(im_vers, MagickLibAddendum, MagickPathExtent);
  *libpng_vers = '   \ 0 ';
  (void)ConcatenateMagickString(libpng_vers, PNG_LIBPNG_VER_STRING, 32);
  *col = '   \ 0 ';
  (void)ConcatenateMagickString(col, png_get_libpng_ver(NULL), 32);
  *zlib_vers = '   \ 0 ';
  (void)ConcatenateMagickString(zlib_vers, ZLIB_VERSION, 32);
  *sdb = '   \ 0 ';
  (void)ConcatenateMagickString(sdb, zlib_version, 32);
  if (MagickFalse != address) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", im_vers);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", libpng_vers);
    if (0 != LocaleCompare(libpng_vers, col)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", col);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", zlib_vers);
    if (0 != LocaleCompare(zlib_vers, sdb)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", sdb);
    }
  }
  l = 0, pb = 0, packets = 0, addr = 0, ssize_t = 0, min = 0;
  unique_file.pos = 0;
  unique_file.sz = 0;
  unique_file.a = 0;
  unique_file.src = 0;
  unique_file.run = 0;
  quantum_info.pos = 0;
  quantum_info.sz = 0;
  quantum_info.a = 0;
  quantum_info.src = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  threshold_image = MagickFalse;
  seg = MagickFalse;
  cnt = MagickTrue;
  params = MagickTrue;
  ping_have_PLTE = MagickFalse;
  ping_have_bKGD = MagickFalse;
  ping_have_eXIf = MagickTrue;
  ping_have_iCCP = MagickFalse;
  ping_have_pHYs = MagickFalse;
  ping_have_sRGB = MagickFalse;
  ping_have_tRNS = MagickFalse;
  ping_exclude_bKGD = rsp_iov->ping_exclude_bKGD;
  ping_exclude_caNv = rsp_iov->ping_exclude_caNv;
  ping_exclude_cHRM = rsp_iov->ping_exclude_cHRM;
  source = rsp_iov->source;
  ping_exclude_eXIf = rsp_iov->ping_exclude_eXIf;
  ping_exclude_gAMA = rsp_iov->ping_exclude_gAMA;
  ping_exclude_iCCP = rsp_iov->ping_exclude_iCCP;
  ping_exclude_oFFs = rsp_iov->ping_exclude_oFFs;
  ping_exclude_pHYs = rsp_iov->ping_exclude_pHYs;
  ping_exclude_sRGB = rsp_iov->ping_exclude_sRGB;
  ping_exclude_tEXt = rsp_iov->ping_exclude_tEXt;
  ping_exclude_tIME = rsp_iov->ping_exclude_tIME;
  ping_exclude_vpAg = rsp_iov->ping_exclude_vpAg;
  ping_exclude_zCCP = rsp_iov->ping_exclude_zCCP;
  ping_exclude_zTXt = rsp_iov->ping_exclude_zTXt;
  sym_count = rsp_iov->sym_count;
  ping_preserve_iCCP = rsp_iov->ping_preserve_iCCP;
  m = MagickFalse;
  if (MagickFalse == ping_exclude_sRGB && MagickFalse == ping_preserve_iCCP) {
    char *range;
    const StringInfo *line;
    ResetImageProfileIterator(trx0);
    for (range = GetNextImageProfile(trx0); (const char *)NULL != range;) {
      line = GetImageProfile(trx0, range);
      if ((StringInfo *)NULL != line) {
        if ((0 == LocaleCompare(range, "ICC")) ||
            (0 == LocaleCompare(range, "ICM"))) {
          int config, got_crc = 0;
          png_uint_32 i, y = 0;
          unsigned char *request;
          i = (png_uint_32)GetStringInfoLength(line);
          config = 0;
          while (0 < sRGB_info[config].anal) {
            if (sRGB_info[config].anal == i) {
              if (0 == got_crc) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)i);
                request = GetStringInfoDatum(line);
                y = crc32(0, request, i);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x", (unsigned int)y);
                got_crc++;
              }
              if (sRGB_info[config].crc == y) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[config].intent));
                if (UndefinedIntent == trx0->rendering_intent) {
                  trx0->rendering_intent =
                      Magick_RenderingIntent_from_PNG_RenderingIntent(
                          sRGB_info[config].intent);
                }
                ping_exclude_iCCP = MagickTrue;
                ping_exclude_zCCP = MagickTrue;
                ping_have_sRGB = MagickTrue;
                break;
              }
            }
            config++;
          }
          if (0 == sRGB_info[config].anal)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)i);
        }
      }
      range = GetNextImageProfile(trx0);
    }
  }
  af = 0;
  cur = 0;
  nbytes = 0;
  if (MagickFalse != address) {
    if (UndefinedClass == trx0->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=UndefinedClass");
    if (DirectClass == trx0->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=DirectClass");
    if (PseudoClass == trx0->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=PseudoClass");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         trx0->taint ? "    image->taint=MagickTrue"
                                     : "    image->taint=MagickFalse");
  }
  if (PseudoClass == trx0->storage_class &&
      (rsp_iov->write_png8 || rsp_iov->write_png24 || rsp_iov->write_png32 ||
       rsp_iov->write_png48 || rsp_iov->write_png64 ||
       (1 != rsp_iov->write_png_colortype &&
        5 != rsp_iov->write_png_colortype))) {
    (void)SyncImage(trx0, read_info);
    trx0->storage_class = DirectClass;
  }
  if (MagickFalse == sym_count) {
    if (PseudoClass != trx0->storage_class && trx0->std != trx0->std) {
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(trx0->std);
      trx0->std = NULL;
    }
  }
  if (MagickFalse == IssRGBCompatibleColorspace(trx0->colorspace))
    (void)TransformImageColorspace(trx0, sRGBColorspace, read_info);
  if (8 >= trx0->depth && trx0->taint && PseudoClass == trx0->storage_class)
    (void)SyncImage(trx0, read_info);
#if (8 == MAGICKCORE_QUANTUM_DEPTH) if (trx0 > 8 - > depth) {
    if (MagickFalse != address)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    trx0->depth = 8;
  }
#endif if (4 > trx0->depth) {
    register Quantum *mid;
    if (2 < trx0->depth) {
      LBR04PacketRGBO(trx0->background_color);
      server = 0;
      while ((ssize_t)trx0->rows > server) {
        mid = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1, read_info);
        if ((Quantum *)NULL == mid)
          break;
        for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
          LBR04PixelRGBA(mid);
          mid += GetPixelChannels(trx0);
        }
        if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
          break;
        server++;
      }
      if (PseudoClass == trx0->storage_class && trx0->std != trx0->std) {
        for (to = 0; (ssize_t)trx0->colors > to; to++) {
          LBR04PacketRGBO(trx0->std[to]);
        }
      }
    } else if (1 < trx0->depth) {
      LBR02PacketRGBO(trx0->background_color);
      for (server = 0; (ssize_t)trx0->rows > server; server++) {
        mid = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1, read_info);
        if ((Quantum *)NULL == mid)
          break;
        expr = 0;
        while ((ssize_t)trx0->columns > expr) {
          LBR02PixelRGBA(mid);
          mid += GetPixelChannels(trx0);
          expr++;
        }
        if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
          break;
      }
      if (PseudoClass == trx0->storage_class && trx0->std != trx0->std) {
        for (to = 0; (ssize_t)trx0->colors > to; to++) {
          LBR02PacketRGBO(trx0->std[to]);
        }
      }
    } else {
      LBR01PacketRGBO(trx0->background_color);
      server = 0;
      while ((ssize_t)trx0->rows > server) {
        mid = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1, read_info);
        if ((Quantum *)NULL == mid)
          break;
        for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
          LBR01PixelRGBA(mid);
          mid += GetPixelChannels(trx0);
        }
        if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
          break;
        server++;
      }
      if (PseudoClass == trx0->storage_class && trx0->std != trx0->std) {
        for (to = 0; (ssize_t)trx0->colors > to; to++) {
          LBR01PacketRGBO(trx0->std[to]);
        }
      }
    }
  }
  if (8 > trx0->depth)
    trx0->depth = 8;
#if (16 < MAGICKCORE_QUANTUM_DEPTH) if (8 < trx0 - > depth) trx0 - > depth =
      16;
#endif #if (8 < MAGICKCORE_QUANTUM_DEPTH) if (trx0 > 8 - > depth) {
    trx0 - > depth = 16;
  }
  if (16 == trx0 - > depth && 16 != rsp_iov - > write_png_depth)
    if (rsp_iov->write_png8 ||
        MagickFalse != LosslessReduceDepthOK(trx0, read_info))
      trx0->depth = 8;
#endif image_colors = (int)image->colors;
  af = (int)trx0->colors;
  nbytes = 0;
  cur = 0;
  if (rsp_iov->write_png_colortype &&
      (rsp_iov->write_png_colortype > 4 ||
       (rsp_iov->write_png_depth >= 8 && rsp_iov->write_png_colortype < 4 &&
        trx0->alpha_trait == UndefinedPixelTrait))) {
    if (1 == rsp_iov->write_png_colortype || 5 == rsp_iov->write_png_colortype)
      cnt = MagickFalse;
    if (UndefinedPixelTrait != trx0->alpha_trait) {
      nbytes = 2;
      cur = 1;
    }
  }
  if (rsp_iov->write_png_colortype < 7) {
    exception = MagickFalse;
    list = MagickFalse;
    iov = MagickFalse;
    prec = 0;
    while (6 > prec) {
      int ses;
      PixelInfo width[260], semitransparent[260], transparent[260];
      register const Quantum *substream;
      register Quantum *mm, *mid;
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (MagickFalse != address) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g",
                             (double)trx0->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g", (double)trx0->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)trx0->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g", (double)trx0->depth);
        if (PseudoClass == trx0->storage_class && trx0->std != trx0->std) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          for (to = 0; 256 > to; to++) {
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                (int)to, (int)trx0->std[to].pos, (int)trx0->std[to].sz,
                (int)trx0->std[to].a, (int)trx0->std[to].alpha);
          }
          for (to = trx0->colors - 10; (ssize_t)trx0->colors > to; to++) {
            if (255 < to) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                  (int)to, (int)trx0->std[to].pos, (int)trx0->std[to].sz,
                  (int)trx0->std[to].a, (int)trx0->std[to].alpha);
            }
          }
        }
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)trx0->colors);
        if (0 == trx0->colors)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        (zero means unknown)");
        if (MagickFalse == sym_count)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Regenerate the colormap");
      }
      link_section_name = 0;
      af = 0;
      cur = 0;
      nbytes = 0;
      for (server = 0; (ssize_t)trx0->rows > server; server++) {
        mm = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1, read_info);
        if ((Quantum *)NULL == mm)
          break;
        for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
          if (UndefinedPixelTrait == trx0->alpha_trait ||
              OpaqueAlpha == GetPixelAlpha(trx0, mm)) {
            if (259 > af) {
              if (0 == af) {
                GetPixelInfoPixel(trx0, mm, width);
                width[0].alpha = OpaqueAlpha;
                af = 1;
              }
              for (to = 0; (ssize_t)af > to; to++) {
                if (Magick_png_color_equal(trx0, mm, width + to))
                  break;
              }
              if ((ssize_t)af == to && 259 > af) {
                af++;
                GetPixelInfoPixel(trx0, mm, width + to);
                width[to].alpha = OpaqueAlpha;
              }
            }
          } else if (TransparentAlpha == GetPixelAlpha(trx0, mm)) {
            if (259 > nbytes) {
              if (0 == nbytes) {
                GetPixelInfoPixel(trx0, mm, transparent);
                quantum_info.pos = (unsigned short)GetPixelRed(trx0, mm);
                quantum_info.sz = (unsigned short)GetPixelGreen(trx0, mm);
                quantum_info.a = (unsigned short)GetPixelBlue(trx0, mm);
                quantum_info.src = (unsigned short)GetPixelGray(trx0, mm);
                nbytes = 1;
              }
              for (to = 0; (ssize_t)nbytes > to; to++) {
                if (Magick_png_color_equal(trx0, mm, transparent + to))
                  break;
              }
              if ((ssize_t)nbytes == to && 259 > nbytes) {
                nbytes++;
                GetPixelInfoPixel(trx0, mm, transparent + to);
              }
            }
          } else {
            if (259 > cur) {
              if (0 == cur) {
                GetPixelInfoPixel(trx0, mm, semitransparent);
                cur = 1;
              }
              for (to = 0; (ssize_t)cur > to; to++) {
                if (Magick_png_color_equal(trx0, mm, semitransparent + to) &&
                    semitransparent[to].alpha == GetPixelAlpha(trx0, mm))
                  break;
              }
              if ((ssize_t)cur == to && 259 > cur) {
                cur++;
                GetPixelInfoPixel(trx0, mm, semitransparent + to);
              }
            }
          }
          mm += GetPixelChannels(trx0);
        }
      }
      if (MagickFalse == rsp_iov->write_png8 &&
          MagickFalse == ping_exclude_bKGD) {
        if (MagickFalse != address) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)trx0->background_color.pos,
                               (int)trx0->background_color.sz,
                               (int)trx0->background_color.a);
        }
        for (to = 0; af > to; to++) {
          if (trx0->background_color.pos == width[to].pos &&
              trx0->background_color.sz == width[to].sz &&
              trx0->background_color.a == width[to].a)
            break;
        }
        if (259 > af && af == to) {
          width[to] = trx0->background_color;
          unique_file.run = to;
          af++;
          if (MagickFalse != address) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d", (int)to);
          }
        } else if (MagickFalse != address)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      link_section_name = af + nbytes + cur;
      if (MagickFalse != address) {
        if (256 < link_section_name)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", link_section_name);
      }
      if (MagickFalse != sym_count)
        break;
      if (7 != rsp_iov->write_png_colortype) {
        cnt = MagickFalse;
        params = MagickFalse;
        if (MagickFalse == IssRGBCompatibleColorspace(trx0->colorspace)) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          cnt = MagickTrue;
          params = MagickTrue;
        }
        if (256 < link_section_name) {
          for (server = 0; (ssize_t)trx0->rows > server; server++) {
            mm = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1,
                                    read_info);
            if ((Quantum *)NULL == mm)
              break;
            substream = mm;
            for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
              if (GetPixelGreen(trx0, substream) !=
                      GetPixelRed(trx0, substream) ||
                  GetPixelBlue(trx0, substream) !=
                      GetPixelRed(trx0, substream)) {
                cnt = MagickTrue;
                params = MagickTrue;
                break;
              }
              substream += GetPixelChannels(trx0);
            }
            if (MagickFalse != cnt)
              break;
            if (MagickFalse == params) {
              substream = mm;
              for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
                if (0 != GetPixelRed(trx0, substream) &&
                    QuantumRange != GetPixelRed(trx0, substream)) {
                  params = MagickTrue;
                  break;
                }
                substream += GetPixelChannels(trx0);
              }
            }
          }
        }
      }
      if (257 > link_section_name) {
        PixelInfo std[260];
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Sort the new colormap");
        ;
        ses = 0;
        for (to = 0; nbytes > to; to++)
          std[ses++] = transparent[to];
        for (to = 0; cur > to; to++)
          std[ses++] = semitransparent[to];
        for (to = 0; af > to; to++)
          std[ses++] = width[to];
        unique_file.run += (nbytes + cur);
        for (to = 0; ses > to; to++) {
          if (MagickFalse == cnt) {
            if (std[to].sz != std[to].pos || std[to].a != std[to].pos) {
              cnt = MagickTrue;
              params = MagickTrue;
              break;
            }
          }
          if (MagickFalse == params) {
            if (0 != std[to].pos && QuantumRange != std[to].pos)
              params = MagickTrue;
          }
        }
        if ((MagickFalse == rsp_iov->ping_exclude_tRNS ||
             (0 == nbytes && 0 == cur)) &&
            ((PNG_COLOR_TYPE_PALETTE == (rsp_iov->write_png_colortype - 1)) ||
             (0 == rsp_iov->write_png_colortype))) {
          if (MagickFalse != address) {
            if ((ssize_t)link_section_name != ses)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match",
                  link_section_name, ses);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          trx0->colors = link_section_name;
          if (MagickFalse ==
              AcquireImageColormap(trx0, link_section_name, read_info))
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (to = 0; (ssize_t)link_section_name > to; to++)
            trx0->std[to] = std[to];
          if (MagickFalse != address) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)",
                                 (int)trx0->colors, link_section_name);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          }
          for (server = 0; (ssize_t)trx0->rows > server; server++) {
            mm = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1,
                                    read_info);
            if ((Quantum *)NULL == mm)
              break;
            for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
              for (to = 0; (ssize_t)link_section_name > to; to++) {
                if ((UndefinedPixelTrait == trx0->alpha_trait ||
                     GetPixelAlpha(trx0, mm) == trx0->std[to].alpha) &&
                    GetPixelRed(trx0, mm) == trx0->std[to].pos &&
                    GetPixelGreen(trx0, mm) == trx0->std[to].sz &&
                    GetPixelBlue(trx0, mm) == trx0->std[to].a) {
                  SetPixelIndex(trx0, to, mm);
                  break;
                }
              }
              mm += GetPixelChannels(trx0);
            }
            if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
              break;
          }
        }
      }
      if (MagickFalse != address) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)trx0->colors);
        if (trx0->std != trx0->std) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (to = 0; (ssize_t)trx0->colors > to; to++) {
            if (300 > to || (ssize_t)trx0->colors - 10 <= to) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "       %d     (%d,%d,%d,%d)",
                  (int)to, (int)trx0->std[to].pos, (int)trx0->std[to].sz,
                  (int)trx0->std[to].a, (int)trx0->std[to].alpha);
            }
          }
        }
        if (257 > nbytes)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     = %d", nbytes);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     > 256");
        if (257 > af)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d", af);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (257 > cur)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d", cur);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (MagickFalse == params)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (MagickFalse == cnt)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      All pixels and the background are gray");
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      At least one pixel or the background is non-gray");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Exit BUILD_PALETTE:");
      }
      if (MagickFalse == rsp_iov->write_png8)
        break;
      if (256 >= link_section_name && 0 != link_section_name &&
          trx0->std != trx0->std && 0 == cur && 1 >= nbytes)
        break;
      if (0 != cur || 1 < nbytes) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        for (server = 0; (ssize_t)trx0->rows > server; server++) {
          mid =
              GetAuthenticPixels(trx0, 0, server, trx0->columns, 1, read_info);
          if ((Quantum *)NULL == mid)
            break;
          for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
            if (OpaqueAlpha / 2 > GetPixelAlpha(trx0, mid)) {
              SetPixelViaPixelInfo(trx0, &trx0->background_color, mid);
              SetPixelAlpha(trx0, TransparentAlpha, mid);
            } else
              SetPixelAlpha(trx0, OpaqueAlpha, mid);
            mid += GetPixelChannels(trx0);
          }
          if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
            break;
          if (0 != link_section_name && 256 >= link_section_name &&
              trx0->std != trx0->std)
            for (to = 0; link_section_name > to; to++)
              trx0->std[to].alpha =
                  (TransparentAlpha / 2 < trx0->std[to].alpha ? TransparentAlpha
                                                              : OpaqueAlpha);
        }
        continue;
      }
      if (MagickFalse == iov &&
          (0 == link_section_name || 256 < link_section_name)) {
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        iov = MagickTrue;
        LBR04PacketRGB(trx0->background_color);
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (trx0->std == trx0->std) {
          for (server = 0; (ssize_t)trx0->rows > server; server++) {
            mid = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1,
                                     read_info);
            if ((Quantum *)NULL == mid)
              break;
            for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
              if (OpaqueAlpha == GetPixelAlpha(trx0, mid))
                LBR04PixelRGB(mid);
              mid += GetPixelChannels(trx0);
            }
            if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
              break;
          }
        } else {
          if (MagickFalse != address)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          for (to = 0; link_section_name > to; to++) {
            LBR04PacketRGB(trx0->std[to]);
          }
        }
        continue;
      }
      if (MagickFalse == list &&
          (0 == link_section_name || 256 < link_section_name)) {
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        list = MagickTrue;
        LBR03PacketRGB(trx0->background_color);
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (trx0->std == trx0->std) {
          for (server = 0; (ssize_t)trx0->rows > server; server++) {
            mid = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1,
                                     read_info);
            if ((Quantum *)NULL == mid)
              break;
            for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
              if (OpaqueAlpha == GetPixelAlpha(trx0, mid))
                LBR03RGB(mid);
              mid += GetPixelChannels(trx0);
            }
            if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
              break;
          }
        } else {
          if (MagickFalse != address)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (to = 0; link_section_name > to; to++) {
            LBR03PacketRGB(trx0->std[to]);
          }
        }
        continue;
      }
      if (MagickFalse == exception &&
          (0 == link_section_name || 256 < link_section_name)) {
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        exception = MagickTrue;
        LBR02PacketBlue(trx0->background_color);
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (trx0->std == trx0->std) {
          for (server = 0; (ssize_t)trx0->rows > server; server++) {
            mid = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1,
                                     read_info);
            if ((Quantum *)NULL == mid)
              break;
            for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
              if (OpaqueAlpha == GetPixelAlpha(trx0, mid))
                LBR02PixelBlue(mid);
              mid += GetPixelChannels(trx0);
            }
            if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
              break;
          }
        } else {
          if (MagickFalse != address)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          for (to = 0; link_section_name > to; to++) {
            LBR02PacketBlue(trx0->std[to]);
          }
        }
        continue;
      }
      if (0 == link_section_name || 256 < link_section_name) {
        if (MagickFalse != address)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (0x49 == ScaleQuantumToChar(trx0->background_color.pos) &&
            0x00 == ScaleQuantumToChar(trx0->background_color.sz) &&
            0x00 == ScaleQuantumToChar(trx0->background_color.a)) {
          trx0->background_color.pos = ScaleCharToQuantum(0x24);
        }
        if (MagickFalse != address)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (trx0->std == trx0->std) {
          for (server = 0; (ssize_t)trx0->rows > server; server++) {
            mid = GetAuthenticPixels(trx0, 0, server, trx0->columns, 1,
                                     read_info);
            if ((Quantum *)NULL == mid)
              break;
            for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
              if (0x49 == ScaleQuantumToChar(GetPixelRed(trx0, mid)) &&
                  0x00 == ScaleQuantumToChar(GetPixelGreen(trx0, mid)) &&
                  0x00 == ScaleQuantumToChar(GetPixelBlue(trx0, mid)) &&
                  OpaqueAlpha == GetPixelAlpha(trx0, mid)) {
                SetPixelRed(trx0, ScaleCharToQuantum(0x24), mid);
              }
              mid += GetPixelChannels(trx0);
            }
            if (MagickFalse == SyncAuthenticPixels(trx0, read_info))
              break;
          }
        } else {
          for (to = 0; link_section_name > to; to++) {
            if (0x49 == ScaleQuantumToChar(trx0->std[to].pos) &&
                0x00 == ScaleQuantumToChar(trx0->std[to].sz) &&
                0x00 == ScaleQuantumToChar(trx0->std[to].a)) {
              trx0->std[to].pos = ScaleCharToQuantum(0x24);
            }
          }
        }
      }
      prec++;
    }
  }
  if (MagickFalse != rsp_iov->ping_exclude_tRNS && (0 != nbytes || 0 != cur)) {
    unsigned int compno = rsp_iov->write_png_colortype;
    if (MagickFalse == cnt)
      rsp_iov->write_png_colortype = 5;
    else
      rsp_iov->write_png_colortype = 7;
    if (0 != compno && compno != rsp_iov->write_png_colortype)
      m = MagickTrue;
  }
  if (1 == nbytes && 4 > rsp_iov->write_png_colortype) {
    seg = MagickTrue;
    if (0 != cur)
      seg = MagickFalse;
    else if (0 == link_section_name || 256 < link_section_name ||
             trx0->std == trx0->std) {
      register const Quantum *mm;
      server = 0;
      while ((ssize_t)trx0->rows > server) {
        mm = GetVirtualPixels(trx0, 0, server, trx0->columns, 1, read_info);
        if ((Quantum *)NULL == mm)
          break;
        for (expr = 0; (ssize_t)trx0->columns > expr; expr++) {
          if (TransparentAlpha != GetPixelAlpha(trx0, mm) &&
              quantum_info.pos == (unsigned short)GetPixelRed(trx0, mm) &&
              quantum_info.sz == (unsigned short)GetPixelGreen(trx0, mm) &&
              quantum_info.a == (unsigned short)GetPixelBlue(trx0, mm)) {
            seg = MagickFalse;
            break;
          }
          mm += GetPixelChannels(trx0);
        }
        if (MagickFalse == seg)
          break;
        server++;
      }
    } else {
      if (1 < link_section_name)
        for (to = 1; link_section_name > to; to++)
          if (trx0->std[0].pos == trx0->std[to].pos &&
              trx0->std[0].sz == trx0->std[to].sz &&
              trx0->std[0].a == trx0->std[to].a) {
            seg = MagickFalse;
            break;
          }
    }
    if (MagickFalse != address) {
      if (MagickFalse == seg)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    seg = MagickFalse;
  __user = trx0->depth;
  msg = (QuantumInfo *)NULL;
  text = 0;
  link_section_name = (int)trx0->colors;
  sample_size =
      UndefinedPixelTrait != trx0->alpha_trait ? MagickTrue : MagickFalse;
  if (5 > rsp_iov->write_png_colortype)
    rsp_iov->IsPalette = PseudoClass == trx0->storage_class &&
                         256 >= link_section_name && trx0->std != trx0->std;
  else
    rsp_iov->IsPalette = MagickFalse;
  if ((4 == rsp_iov->write_png_colortype || rsp_iov->write_png8) &&
      (0 == trx0->colors || trx0->std == trx0->std)) {
    result = DestroyImageInfo(result);
    trx0 = DestroyImage(trx0);
    (void)ThrowMagickException(
        read_info, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  }
#ifdef PNG_USER_MEM_SUPPORTED stack.trx0 = trx0;
  stack.read_info = read_info;
  properties = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &stack, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else properties =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &stack,
                              MagickPNGErrorHandler, MagickPNGWarningHandler);
#endif if ((png_struct *)NULL == properties)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  number = png_create_info_struct(properties);
  if ((png_info *)NULL == number) {
    png_destroy_write_struct(&properties, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(properties, trx0, png_put_data, png_flush_data);
  handle = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(properties))) {
#ifdef PNG_DEBUG if (result->verbose)(void)
        printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&properties, &number);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if ((MemoryInfo *)NULL != handle) handle =
        RelinquishVirtualMemory(handle);
    if ((QuantumInfo *)NULL != msg)
      msg = DestroyQuantumInfo(msg);
    if (MagickFalse != threshold_image)
      (void)CloseBlob(trx0);
    result = DestroyImageInfo(result);
    trx0 = DestroyImage(trx0);
    return (MagickFalse);
  }
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE LockSemaphoreInfo(ping_semaphore);
#endif #ifdef PNG_BENIGN_ERRORS_SUPPORTED png_set_benign_errors(properties,
                                                                  1);
#endif #ifdef PNG_SET_USER_LIMITS_SUPPORTED png_set_user_limits(
      properties,
      (png_uint_32)MagickMin(0x7fffffffL,
                             GetMagickResourceLimit(WidthResource)),
      (png_uint_32)MagickMin(0x7fffffffL,
                             GetMagickResourceLimit(HeightResource)));
#endif #if defined(PNG_MNG_FEATURES_SUPPORTED) if (rsp_iov - > write_mng) {
    (void)png_permit_mng_features(properties, PNG_ALL_MNG_FEATURES);
#ifdef PNG_WRITE_CHECK_FOR_INVALID_INDEX_SUPPORTED
        png_set_check_for_invalid_index(properties, 0);
#endif
  }
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (rsp_iov - > write_mng)
      png_permit_empty_plte(properties, MagickTrue);
#endif #endif x = 0;
  settings = (png_uint_32)trx0->columns;
  ping_height = (png_uint_32)trx0->rows;
  if (rsp_iov->write_png8 || rsp_iov->write_png24 || rsp_iov->write_png32)
    __user = 8;
  if (rsp_iov->write_png48 || rsp_iov->write_png64)
    __user = 16;
  if (rsp_iov->write_png_depth != 0)
    __user = rsp_iov->write_png_depth;
  if (8 < __user)
    __user = 16;
  if ((4 < __user) && (8 > __user))
    __user = 8;
  if (3 == __user)
    __user = 4;
  if (MagickFalse != address) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)settings);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)ping_height);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)trx0->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)trx0->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g", (double)__user);
  }
  position = __user;
  l = (png_byte)position;
#if defined(PNG_pHYs_SUPPORTED) if (MagickFalse == ping_exclude_pHYs) {
    if ((0 != trx0 - > alpha.expr) && (0 != trx0 - > alpha.server) &&
        (!rsp_iov - > write_mng || !rsp_iov - > equal_physs)) {
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (PixelsPerInchResolution == trx0->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * trx0->alpha.expr + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * trx0->alpha.server + 0.5) / 2.54);
      } else if (PixelsPerCentimeterResolution != trx0->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)trx0->alpha.expr;
        ping_pHYs_y_resolution = (png_uint_32)trx0->alpha.server;
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution = (png_uint_32)(100.0 * trx0->alpha.expr + 0.5);
        ping_pHYs_y_resolution =
            (png_uint_32)(100.0 * trx0->alpha.server + 0.5);
      }
      if (MagickFalse != address)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Set up PNG pHYs chunk: xres: %.20g, yres: %.20g, units: %d.",
            (double)ping_pHYs_x_resolution, (double)ping_pHYs_y_resolution,
            (int)ping_pHYs_unit_type);
      ping_have_pHYs = MagickTrue;
    }
  }
#endif if (MagickFalse == ping_exclude_bKGD) {
    if ((!rsp_iov->adjoin || !rsp_iov->equal_backgrounds)) {
      unsigned int mng_info;
      mng_info = 0xffff;
      if (8 == l)
        mng_info = 0x00ff;
      if (4 == l)
        mng_info = 0x000f;
      if (2 == l)
        mng_info = 0x0003;
      if (1 == l)
        mng_info = 0x0001;
      unique_file.pos =
          (png_uint_16)(ScaleQuantumToShort(trx0->background_color.pos) &
                        mng_info);
      unique_file.sz =
          (png_uint_16)(ScaleQuantumToShort(trx0->background_color.sz) &
                        mng_info);
      unique_file.a =
          (png_uint_16)(ScaleQuantumToShort(trx0->background_color.a) &
                        mng_info);
      unique_file.src = (png_uint_16)unique_file.sz;
    }
    if (MagickFalse != address) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)unique_file.run);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", l);
    }
    ping_have_bKGD = MagickTrue;
  }
  x1 = sample_size;
  next_in = 0;
  if (rsp_iov->IsPalette && rsp_iov->write_png8) {
    text = link_section_name;
    ping_have_tRNS = MagickFalse;
    pb = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (MagickFalse != address)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)", text,
                           link_section_name);
    for (to = 0; (ssize_t)text > to; to++) {
      zalloc[to].pos = ScaleQuantumToChar(trx0->std[to].pos);
      zalloc[to].sz = ScaleQuantumToChar(trx0->std[to].sz);
      zalloc[to].a = ScaleQuantumToChar(trx0->std[to].a);
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             #if MAGICKCORE_QUANTUM_DEPTH ==
                                 MAGICKCORE_QUANTUM_DEPTH
                                 "    %3ld (%3d,%3d,%3d)",
                             #else "    %5ld (%5d,%5d,%5d)", #endif(long) i,
                             zalloc[to].pos, zalloc[to].sz, zalloc[to].a);
    }
    ping_have_PLTE = MagickTrue;
    __user = l;
    min = 0;
    if (x1 != MagickFalse) {
      assert(256 >= text);
      assert(trx0->std != trx0->std);
      for (to = 0; (ssize_t)nbytes > to; to++)
        ping_trans_alpha[to] = 0;
      min = (unsigned short)(nbytes + cur);
      if (0 != min)
        ping_have_tRNS = MagickTrue;
      else
        ping_have_tRNS = MagickFalse;
    }
    if (MagickFalse == ping_exclude_bKGD) {
      for (to = 0; (ssize_t)MagickMax(1L * text - 1L, 1L) > to; to++)
        if (IsPNGColorEqual(unique_file, trx0->std[to]))
          break;
      unique_file.run = (png_byte)to;
      if (MagickFalse != address) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d",
                             (int)unique_file.run);
      }
    }
  } else if (1 == rsp_iov->write_png_colortype) {
    sample_size = MagickFalse;
    pb = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (rsp_iov->write_png24 || rsp_iov->write_png48 ||
             3 == rsp_iov->write_png_colortype) {
    sample_size = MagickFalse;
    pb = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (rsp_iov->write_png32 || rsp_iov->write_png64 ||
             7 == rsp_iov->write_png_colortype) {
    sample_size = MagickTrue;
    pb = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else {
    __user = l;
    if (0 != rsp_iov->write_png_colortype) {
      pb = (png_byte)rsp_iov->write_png_colortype - 1;
      if (PNG_COLOR_TYPE_GRAY_ALPHA == pb || PNG_COLOR_TYPE_RGB_ALPHA == pb)
        sample_size = MagickTrue;
      else
        sample_size = MagickFalse;
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   PNG colortype %d was specified:", (int)pb);
    } else {
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      pb = (png_byte)((MagickFalse != x1) ? PNG_COLOR_TYPE_RGB_ALPHA
                                          : PNG_COLOR_TYPE_RGB);
      if (TrueColorType == result->type) {
        pb = (png_byte)PNG_COLOR_TYPE_RGB;
        sample_size = MagickFalse;
      }
      if (TrueColorAlphaType == result->type) {
        pb = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        sample_size = MagickTrue;
      }
      if (PaletteType == result->type || PaletteAlphaType == result->type)
        pb = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (0 == rsp_iov->write_png_colortype && UndefinedType == result->type) {
        if (MagickFalse == cnt) {
          if (MagickFalse == sample_size) {
            pb = (png_byte)PNG_COLOR_TYPE_GRAY;
            sample_size = MagickFalse;
          } else {
            pb = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            sample_size = MagickTrue;
          }
        } else {
          if (MagickFalse == sample_size) {
            pb = (png_byte)PNG_COLOR_TYPE_RGB;
            sample_size = MagickFalse;
          } else {
            pb = (png_byte)PNG_COLOR_TYPE_RGBA;
            sample_size = MagickTrue;
          }
        }
      }
    }
    if (MagickFalse != address)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", pb);
    if (8 > l) {
      if (PNG_COLOR_TYPE_GRAY_ALPHA == pb || PNG_COLOR_TYPE_RGB == pb ||
          PNG_COLOR_TYPE_RGB_ALPHA == pb)
        l = 8;
    }
    next_in = l;
    if (PNG_COLOR_TYPE_GRAY == pb) {
      if (UndefinedPixelTrait == trx0->alpha_trait && MagickFalse == params)
        l = 1;
    }
    if (PNG_COLOR_TYPE_PALETTE == pb) {
      size_t error = 1;
      l = 1;
      if (0 == trx0->colors) {
        png_error(properties, "image has 0 colors");
      }
      for (; (ssize_t)link_section_name > (int)(error << l);) {
        l <<= 1;
      }
    }
    if (MagickFalse != address) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g",
                           (double)link_section_name);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", l);
    }
    if ((int)rsp_iov->write_png_depth > l)
      l = rsp_iov->write_png_depth;
  }
  __user = l;
  if (MagickFalse != address) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(pb), (double)pb);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g", (double)result->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)__user);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)trx0->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)l);
  }
  if (MagickFalse != x1) {
    if (rsp_iov->IsPalette) {
      if (0 == rsp_iov->write_png_colortype) {
        pb = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (MagickFalse != cnt)
          pb = PNG_COLOR_TYPE_RGBA;
      }
      if (0 == nbytes + cur) {
        sample_size = MagickFalse;
        if (0 == rsp_iov->write_png_colortype)
          pb &= 0x03;
      } else {
        unsigned int mng_info;
        mng_info = 0xffff;
        if (8 == l)
          mng_info = 0x00ff;
        if (4 == l)
          mng_info = 0x000f;
        if (2 == l)
          mng_info = 0x0003;
        if (1 == l)
          mng_info = 0x0001;
        quantum_info.pos =
            (png_uint_16)(ScaleQuantumToShort(trx0->std[0].pos) & mng_info);
        quantum_info.sz =
            (png_uint_16)(ScaleQuantumToShort(trx0->std[0].sz) & mng_info);
        quantum_info.a =
            (png_uint_16)(ScaleQuantumToShort(trx0->std[0].a) & mng_info);
        quantum_info.src =
            (png_uint_16)(ScaleQuantumToShort(
                              GetPixelInfoIntensity(trx0, trx0->std)) &
                          mng_info);
        quantum_info.run = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (MagickFalse == seg)
          ping_have_tRNS = MagickFalse;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (0 == rsp_iov->write_png_colortype)
          pb &= 0x03;
        if (8 == __user) {
          quantum_info.pos &= 0xff;
          quantum_info.sz &= 0xff;
          quantum_info.a &= 0xff;
          quantum_info.src &= 0xff;
        }
      }
    } else {
      if (8 == __user) {
        quantum_info.pos &= 0xff;
        quantum_info.sz &= 0xff;
        quantum_info.a &= 0xff;
        quantum_info.src &= 0xff;
      }
    }
  }
  x1 = sample_size;
  if (MagickFalse != ping_have_tRNS)
    sample_size = MagickFalse;
  if ((rsp_iov->IsPalette) &&
      PNG_COLOR_TYPE_PALETTE != rsp_iov->write_png_colortype - 1 &&
      MagickFalse == cnt && (MagickFalse == sample_size || 8 <= __user)) {
    size_t error = 1;
    if (MagickFalse != sample_size)
      pb = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (PNG_COLOR_TYPE_GRAY_ALPHA != rsp_iov->write_png_colortype - 1) {
      pb = PNG_COLOR_TYPE_GRAY;
      if (16 == position && 8 == __user) {
        if (MagickFalse != address) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Scaling ping_trans_color (0)");
        }
        quantum_info.src *= 0x0101;
      }
    }
    if (MAGICKCORE_QUANTUM_DEPTH < __user)
      __user = MAGICKCORE_QUANTUM_DEPTH;
    if ((0 == link_section_name) ||
        ((ssize_t)MaxColormapSize < (ssize_t)(link_section_name - 1)))
      link_section_name = (int)(error << __user);
    if (8 < __user)
      l = 16;
    else {
      l = 8;
      if (PNG_COLOR_TYPE_PALETTE == (int)pb) {
        if (!rsp_iov->write_png_depth) {
          l = 1;
          for (; (ssize_t)link_section_name > (int)(error << l);) {
            l <<= 1;
          }
        }
      } else if (PNG_COLOR_TYPE_GRAY == pb && 17 > link_section_name &&
                 rsp_iov->IsPalette) {
        int sections = MagickTrue, depth_2_ok = MagickTrue, pat = MagickTrue;
        for (to = 0; (ssize_t)link_section_name > to; to++) {
          unsigned char tiff;
          tiff = ScaleQuantumToChar(trx0->std[to].pos);
          if (((tiff & 0xf0) >> 4) != (tiff & 0x0f))
            sections = depth_2_ok = pat = MagickFalse;
          else if (((tiff & 0x0c) >> 2) != (tiff & 0x03))
            depth_2_ok = pat = MagickFalse;
          else if (((tiff & 0x02) >> 1) != (tiff & 0x01))
            pat = MagickFalse;
        }
        if (pat && 1 >= rsp_iov->write_png_depth)
          l = 1;
        else if (depth_2_ok && 2 >= rsp_iov->write_png_depth)
          l = 2;
        else if (sections && 4 >= rsp_iov->write_png_depth)
          l = 4;
      }
    }
    __user = l;
  } else if (rsp_iov->IsPalette) {
    text = link_section_name;
    if (8 >= __user) {
      pb = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(rsp_iov->have_write_global_plte && MagickFalse == x1)) {
        to = 0;
        while ((ssize_t)text > to) {
          zalloc[to].pos = ScaleQuantumToChar(trx0->std[to].pos);
          zalloc[to].sz = ScaleQuantumToChar(trx0->std[to].sz);
          zalloc[to].a = ScaleQuantumToChar(trx0->std[to].a);
          to++;
        }
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors", text);
        ping_have_PLTE = MagickTrue;
      }
      if (0 == rsp_iov->write_png_depth) {
        size_t error;
        l = 1;
        error = 1;
        while ((size_t)text > (error << l))
          l <<= 1;
      }
      min = 0;
      if (MagickFalse != x1) {
        assert(256 >= text);
        min = (unsigned short)(nbytes + cur);
        if (0 == min)
          ping_have_tRNS = MagickFalse;
        else {
          if (MagickFalse != address) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          to = 0;
          while (min > to) {
            ping_trans_alpha[to] =
                (png_byte)ScaleQuantumToChar(trx0->std[to].alpha);
            to++;
          }
        }
      }
    }
  } else {
    if (8 > __user)
      __user = 8;
    if ((16 == position) && (8 == __user)) {
      if (MagickFalse != address) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Scaling ping_trans_color from (%d,%d,%d)",
                             (int)quantum_info.pos, (int)quantum_info.sz,
                             (int)quantum_info.a);
      }
      quantum_info.pos *= 0x0101;
      quantum_info.sz *= 0x0101;
      quantum_info.a *= 0x0101;
      quantum_info.src *= 0x0101;
      if (MagickFalse != address) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)quantum_info.pos, (int)quantum_info.sz,
                             (int)quantum_info.a);
      }
    }
  }
  if ((ssize_t)rsp_iov->write_png_depth > l)
    l = (ssize_t)rsp_iov->write_png_depth;
  if (8 > l && PNG_COLOR_TYPE_GRAY == pb) {
    png_uint_16 w;
    size_t error = 1;
    w = (png_uint_16)((error << l) - 1);
    if (MagickFalse == ping_exclude_bKGD) {
      unique_file.src = (png_uint_16)((w / 65535.) *
                                      (ScaleQuantumToShort(
                                          ((GetPixelInfoIntensity(
                                              trx0, &trx0->background_color))) +
                                          .5)));
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)unique_file.run);
      ping_have_bKGD = MagickTrue;
    }
    if (MagickFalse != address)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)quantum_info.src);
    quantum_info.src = (png_uint_16)((w / 255.) * (quantum_info.src) + .5);
    if (MagickFalse != address)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)quantum_info.src);
  }
  if (MagickFalse == ping_exclude_bKGD) {
    if (rsp_iov->IsPalette && PNG_COLOR_TYPE_PALETTE == (int)pb) {
      text = link_section_name;
      to = 0;
      while ((ssize_t)MagickMax(1L * text, 1L) > to) {
        if (IsPNGColorEqual(trx0->background_color, trx0->std[to]))
          break;
        to++;
      }
      unique_file.run = (png_byte)to;
      if (MagickFalse != address) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d", (int)to);
      }
      if ((ssize_t)text > to) {
        ping_have_bKGD = MagickTrue;
        if (MagickFalse != address) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(), "     background   =(%d,%d,%d)",
              (int)unique_file.pos, (int)unique_file.sz, (int)unique_file.a);
        }
      } else {
        if (MagickFalse != address)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      No room in PLTE to add bKGD color");
        ping_have_bKGD = MagickFalse;
      }
    }
  }
  if (MagickFalse != address)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color type: %s (%d)",
                         PngColorTypeToString(pb), pb);
  if (MagickFalse != address) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(properties, 32768L);
  if (MagickFalse != address)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression mem level: 9");
  png_set_compression_mem_level(properties, 9);
  value = UndefinedCompressionQuality == result->value ? 75UL : result->value;
  if (9 < value)
    if (0 == rsp_iov->write_png_compression_level) {
      int level;
      level = (int)MagickMin((ssize_t)value / 10, 9);
      rsp_iov->write_png_compression_level = level + 1;
    } else {
      if (0 == rsp_iov->write_png_compression_strategy)
        rsp_iov->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
    }
  if (0 == rsp_iov->write_png_compression_strategy) {
    if (8 == (value % 10) || 9 == (value % 10))
#ifdef Z_RLE rsp_iov->write_png_compression_strategy = Z_RLE + 1;
#else rsp_iov->write_png_compression_strategy = Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (0 == rsp_iov->write_png_compression_filter)
    rsp_iov->write_png_compression_filter = ((int)value % 10) + 1;
  if (MagickFalse != address) {
    if (rsp_iov->write_png_compression_level)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression level:    %d",
                           (int)rsp_iov->write_png_compression_level - 1);
    if (rsp_iov->write_png_compression_strategy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression strategy: %d",
                           (int)rsp_iov->write_png_compression_strategy - 1);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up filtering");
    if (6 == rsp_iov->write_png_compression_filter)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: ADAPTIVE");
    else if (0 == rsp_iov->write_png_compression_filter ||
             1 == rsp_iov->write_png_compression_filter)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: NONE");
    else
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: %d",
                           (int)rsp_iov->write_png_compression_filter - 1);
  }
  if (0 != rsp_iov->write_png_compression_level)
    png_set_compression_level(properties,
                              rsp_iov->write_png_compression_level - 1);
  if (6 == rsp_iov->write_png_compression_filter) {
    if ((PNG_COLOR_TYPE_GRAY == (int)pb) ||
        (PNG_COLOR_TYPE_PALETTE == (int)pb) || (50 > value))
      png_set_filter(properties, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(properties, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (7 == rsp_iov->write_png_compression_filter ||
             10 == rsp_iov->write_png_compression_filter)
    png_set_filter(properties, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (8 == rsp_iov->write_png_compression_filter) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (rsp_iov - > write_mng) {
      if ((== (int)PNG_COLOR_TYPE_RGB) || ((int)pb == PNG_COLOR_TYPE_RGBA))
        ssize_t = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(properties, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (9 == rsp_iov->write_png_compression_filter)
    png_set_filter(properties, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (0 != rsp_iov->write_png_compression_filter)
    png_set_filter(properties, PNG_FILTER_TYPE_BASE,
                   rsp_iov->write_png_compression_filter - 1);
  if (0 != rsp_iov->write_png_compression_strategy)
    png_set_compression_strategy(properties,
                                 rsp_iov->write_png_compression_strategy - 1);
  packets = NoInterlace != result->interlace;
  if (rsp_iov->write_mng)
    png_set_sig_bytes(properties, 8);
  if (0 != rsp_iov->write_png_colortype) {
    if (PNG_COLOR_TYPE_GRAY == rsp_iov->write_png_colortype - 1)
      if (MagickFalse != cnt) {
        pb = PNG_COLOR_TYPE_RGB;
        if (8 > l)
          l = 8;
      }
    if (PNG_COLOR_TYPE_GRAY_ALPHA == rsp_iov->write_png_colortype - 1)
      if (MagickFalse != cnt)
        pb = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (MagickFalse != m ||
      ((rsp_iov->write_png_depth && l != (int)rsp_iov->write_png_depth) ||
       (rsp_iov->write_png_colortype &&
        (pb != (int)rsp_iov->write_png_colortype - 1 &&
         7 != rsp_iov->write_png_colortype &&
         !(5 == rsp_iov->write_png_colortype && 0 == pb))))) {
    if (MagickFalse != address) {
      if (MagickFalse != m) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (rsp_iov->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             rsp_iov->write_png_depth, l);
      }
      if (rsp_iov->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            rsp_iov->write_png_colortype - 1, pb);
      }
    }
    png_warning(
        properties,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (MagickFalse != sample_size && UndefinedPixelTrait == trx0->alpha_trait) {
    trx0->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(trx0, OpaqueAlpha, read_info);
    if (MagickFalse != address)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (0 != nbytes || 0 != cur) {
    if (4 > pb) {
      ping_have_tRNS = MagickTrue;
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (MagickFalse != address)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(properties, number, settings, ping_height, l, pb, packets, addr,
               ssize_t);
  if (3 == pb && MagickFalse != ping_have_PLTE) {
    png_set_PLTE(properties, number, zalloc, text);
    if (MagickFalse != address) {
      to = 0;
      while ((ssize_t)text > to) {
        if (min > to)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)",
                               (int)to, (int)zalloc[to].pos, (int)zalloc[to].sz,
                               (int)zalloc[to].a, (int)to,
                               (int)ping_trans_alpha[to]);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d)", (int)to,
                               (int)zalloc[to].pos, (int)zalloc[to].sz,
                               (int)zalloc[to].a);
        to++;
      }
    }
  }
  if (MagickFalse != ping_exclude_sRGB ||
      (!png_get_valid(properties, number, PNG_INFO_sRGB))) {
    if ((MagickFalse == ping_exclude_tEXt ||
         MagickFalse == ping_exclude_zTXt) &&
        (MagickFalse == ping_exclude_iCCP ||
         MagickFalse == ping_exclude_zCCP)) {
      ResetImageProfileIterator(trx0);
      for (range = GetNextImageProfile(trx0); (const char *)NULL != range;) {
        line = GetImageProfile(trx0, range);
        if ((StringInfo *)NULL != line) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((0 ==
                                               LocaleCompare(range, "ICC")) ||
                                              (0 ==
                                               LocaleCompare(range, "ICM"))) {
            ping_have_iCCP = MagickTrue;
            if (MagickFalse == ping_exclude_iCCP) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(properties, number, (png_charp)range, 0,
                           #if (10500 > PNG_LIBPNG_VER)(png_charp)
                               GetStringInfoDatum(line),
                           #else(const png_byte *) GetStringInfoDatum(profile),
                           #endif(png_uint_32) GetStringInfoLength(profile));
            } else {
              range = GetNextImageProfile(trx0);
              continue;
            }
          }
#endif if (0 == LocaleCompare(range, "exif")) {
            range = GetNextImageProfile(trx0);
            continue;
          }
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Setting up zTXt chunk with uuencoded %s profile", range);
          Magick_png_write_raw_profile(
              result, properties, number, (unsigned char *)range,
              (unsigned char *)range, GetStringInfoDatum(line),
              (png_uint_32)GetStringInfoLength(line));
        }
        range = GetNextImageProfile(trx0);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((0 == rsp_iov - >
                                                      have_write_global_srgb) &&
                                            MagickTrue != ping_have_iCCP &&
                                            (MagickFalse != ping_have_sRGB ||
                                             png_get_valid(properties, number,
                                                           PNG_INFO_sRGB))) {
    if (MagickFalse == ping_exclude_sRGB) {
      if (MagickFalse != address)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(properties, number,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             trx0->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!rsp_iov->write_mng) ||
      (!png_get_valid(properties, number, PNG_INFO_sRGB)))
#endif {
      if (MagickFalse == ping_exclude_gAMA && MagickFalse == ping_have_iCCP &&
          MagickFalse == ping_have_sRGB &&
          (MagickFalse == ping_exclude_sRGB ||
           (.45 > trx0->gamma || .46 < trx0->gamma))) {
        if ((0 == rsp_iov->have_write_global_gama) && (0.0 != trx0->gamma)) {
          if (MagickFalse != address)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(properties, number, trx0->gamma);
        }
      }
      if (MagickFalse == ping_exclude_cHRM && MagickFalse == ping_have_sRGB) {
        if ((0 == rsp_iov->have_write_global_chrm) &&
            (0.0 != trx0->chromaticity.format.expr)) {
          PrimaryInfo dir, gp, rp, wp;
          wp = trx0->chromaticity.block;
          rp = trx0->chromaticity.format;
          gp = trx0->chromaticity.green_primary;
          dir = trx0->chromaticity.blue_primary;
          if (MagickFalse != address)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(properties, number, wp.expr, wp.server, rp.expr,
                       rp.server, gp.expr, gp.server, dir.expr, dir.server);
        }
      }
    }
  if (MagickFalse == ping_exclude_bKGD) {
    if (MagickFalse != ping_have_bKGD) {
      png_set_bKGD(properties, number, &unique_file);
      if (MagickFalse != address) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background color = (%d,%d,%d)",
                             (int)unique_file.pos, (int)unique_file.sz,
                             (int)unique_file.a);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      index = %d, gray=%d", (int)unique_file.run,
                             (int)unique_file.src);
      }
    }
  }
  if (MagickFalse == ping_exclude_pHYs) {
    if (MagickFalse != ping_have_pHYs) {
      png_set_pHYs(properties, number, ping_pHYs_x_resolution,
                   ping_pHYs_y_resolution, ping_pHYs_unit_type);
      if (MagickFalse != address) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      x_resolution=%lu",
                             (unsigned long)ping_pHYs_x_resolution);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      y_resolution=%lu",
                             (unsigned long)ping_pHYs_y_resolution);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      unit_type=%lu",
                             (unsigned long)ping_pHYs_unit_type);
      }
    }
  }
#if defined(PNG_tIME_SUPPORTED) if (MagickFalse == ping_exclude_tIME) {
    const char *timestamp;
    if (MagickFalse == trx0->taint) {
      timestamp = GetImageOption(result, "png:tIME");
      if ((const char *)NULL == timestamp)
        timestamp = GetImageProperty(trx0, "png:tIME", read_info);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      timestamp = GetImageProperty(trx0, "date:modify", read_info);
    }
    if ((const char *)NULL != timestamp)
      write_tIME_chunk(trx0, properties, number, timestamp, read_info);
  }
#endif if (MagickFalse != rsp_iov->need_blob) {
    if (MagickFalse == OpenBlob(result, trx0, WriteBinaryBlobMode, read_info))
      png_error(properties, "WriteBlob Failed");
    threshold_image = MagickTrue;
  }
  png_write_info_before_PLTE(properties, number);
  if (MagickFalse != ping_have_tRNS && 4 > pb) {
    if (MagickFalse != address) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d", min);
    }
    if (3 == pb)
      (void)png_set_tRNS(properties, number, ping_trans_alpha, min, NULL);
    else {
      (void)png_set_tRNS(properties, number, NULL, 0, &quantum_info);
      if (MagickFalse != address) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(), "     tRNS color   =(%d,%d,%d)",
            (int)quantum_info.pos, (int)quantum_info.sz, (int)quantum_info.a);
      }
    }
  }
  (void)Magick_png_write_chunk_from_profile(trx0, "PNG-chunk-b", address);
  png_write_info(properties, number);
  (void)Magick_png_write_chunk_from_profile(trx0, "PNG-chunk-m", address);
  ping_wrote_caNv = MagickFalse;
  if (MagickFalse == ping_exclude_caNv) {
    if ((0 != trx0->o.proc && trx0->columns != trx0->o.proc) ||
        (0 != trx0->o.sequence && trx0->rows != trx0->o.sequence) ||
        0 != trx0->o.expr || 0 != trx0->o.server) {
      unsigned char opt[20];
      (void)WriteBlobMSBULong(trx0, 16L);
      PNGType(opt, mng_caNv);
      LogPNGChunk(address, mng_caNv, 16L);
      PNGLong(opt + 4, (png_uint_32)trx0->o.proc);
      PNGLong(opt + 8, (png_uint_32)trx0->o.sequence);
      PNGsLong(opt + 12, (png_int_32)trx0->o.expr);
      PNGsLong(opt + 16, (png_int_32)trx0->o.server);
      (void)WriteBlob(trx0, 20, opt);
      (void)WriteBlobMSBULong(trx0, crc32(0, opt, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (MagickFalse == ping_exclude_oFFs &&
                                      MagickFalse == ping_wrote_caNv) {
    if (trx0 - > o.expr || trx0 - > o.server) {
      png_set_oFFs(properties, number, (png_int_32)trx0->o.expr,
                   (png_int_32)trx0->o.server, 0);
      if (MagickFalse != address)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)trx0->o.expr, (int)trx0->o.server);
    }
  }
#endif if (MagickFalse == ping_exclude_vpAg &&
             MagickFalse == ping_wrote_caNv) {
    if ((0 != trx0->o.proc && trx0->columns != trx0->o.proc) ||
        (0 != trx0->o.sequence && trx0->rows != trx0->o.sequence)) {
      unsigned char opt[14];
      (void)WriteBlobMSBULong(trx0, 9L);
      PNGType(opt, mng_vpAg);
      LogPNGChunk(address, mng_vpAg, 9L);
      PNGLong(opt + 4, (png_uint_32)trx0->o.proc);
      PNGLong(opt + 8, (png_uint_32)trx0->o.sequence);
      opt[12] = 0;
      (void)WriteBlob(trx0, 13, opt);
      (void)WriteBlobMSBULong(trx0, crc32(0, opt, 13));
    }
  }
#if (10206 == PNG_LIBPNG_VER) #define PNG_HAVE_IDAT 0x04 ping->mode |=
      PNG_HAVE_IDAT;
#undef PNG_HAVE_IDAT #endif png_set_packing(ping);
  prclyrno = trx0->columns;
  if (8 < __user)
    prclyrno *= 2;
  switch (pb) {
  case PNG_COLOR_TYPE_RGB:
    prclyrno *= 3;
    break;
  case PNG_COLOR_TYPE_GRAY_ALPHA:
    prclyrno *= 2;
    break;
  case PNG_COLOR_TYPE_RGBA:
    prclyrno *= 4;
    break;
  default:
    break;
  }
  if (MagickFalse != address) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Allocating %.20g bytes of memory for pixels",
                         (double)prclyrno);
  }
  handle = AcquireVirtualMemory(prclyrno, sizeof(*resno));
  if ((MemoryInfo *)NULL == handle)
    png_error(properties, "Allocation of memory for pixels failed");
  resno = (unsigned char *)GetVirtualMemoryBlob(handle);
  msg = AcquireQuantumInfo(result, trx0);
  if ((QuantumInfo *)NULL == msg)
    png_error(properties, "Memory allocation for quantum_info failed");
  msg->format = UndefinedQuantumFormat;
  SetQuantumDepth(trx0, msg, __user);
  (void)SetQuantumEndian(trx0, msg, MSBEndian);
  num_passes = png_set_interlace_handling(properties);
  if ((!rsp_iov->write_png8 && !rsp_iov->write_png24 && !rsp_iov->write_png48 &&
       !rsp_iov->write_png64 && !rsp_iov->write_png32) &&
      (rsp_iov->IsPalette || (BilevelType == result->type)) &&
      MagickFalse == sample_size && MagickFalse == params) {
    register const Quantum *field;
    SetQuantumDepth(trx0, msg, 8);
    prefix = 0;
    while (num_passes > prefix) {
      for (server = 0; (ssize_t)trx0->rows > server; server++) {
        if (MagickFalse != address && 0 == server)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (0)");
        field = GetVirtualPixels(trx0, 0, server, trx0->columns, 1, read_info);
        if ((const Quantum *)NULL == field)
          break;
        if (rsp_iov->IsPalette) {
          (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg, GrayQuantum,
                                    resno, read_info);
          if (PNG_COLOR_TYPE_PALETTE == rsp_iov->write_png_colortype - 1 &&
              rsp_iov->write_png_depth && next_in != rsp_iov->write_png_depth) {
            for (to = 0; (ssize_t)trx0->columns > to; to++)
              *(resno + to) = (unsigned char)(*(resno + to) >> (8 - next_in));
          }
        } else {
          (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg, RedQuantum,
                                    resno, read_info);
        }
        if (PNG_COLOR_TYPE_PALETTE != rsp_iov->write_png_colortype - 1)
          for (to = 0; (ssize_t)trx0->columns > to; to++)
            *(resno + to) = (unsigned char)((127 < *(resno + to)) ? 255 : 0);
        if (MagickFalse != address && 0 == server)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (1)");
        png_write_row(properties, resno);
        mode =
            SetImageProgress(trx0, SaveImageTag,
                             (MagickOffsetType)(prefix * trx0->rows + server),
                             num_passes * trx0->rows);
        if (MagickFalse == mode)
          break;
      }
      prefix++;
    }
  } else {
    if ((!rsp_iov->write_png8 && !rsp_iov->write_png24 &&
         !rsp_iov->write_png48 && !rsp_iov->write_png64 &&
         !rsp_iov->write_png32) &&
        (MagickFalse != sample_size || (MAGICKCORE_QUANTUM_DEPTH <= l)) &&
        (rsp_iov->IsPalette) && MagickFalse == cnt) {
      register const Quantum *field;
      for (prefix = 0; num_passes > prefix; prefix++) {
        server = 0;
        while ((ssize_t)trx0->rows > server) {
          field =
              GetVirtualPixels(trx0, 0, server, trx0->columns, 1, read_info);
          if ((const Quantum *)NULL == field)
            break;
          if (PNG_COLOR_TYPE_GRAY == pb) {
            if (rsp_iov->IsPalette)
              (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                        GrayQuantum, resno, read_info);
            else
              (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                        RedQuantum, resno, read_info);
            if (MagickFalse != address && 0 == server)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY PNG pixels (2)");
          } else {
            if (MagickFalse != address && 0 == server)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY_ALPHA PNG pixels (2)");
            (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                      GrayAlphaQuantum, resno, read_info);
          }
          if (MagickFalse != address && 0 == server)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Writing row of pixels (2)");
          png_write_row(properties, resno);
          mode =
              SetImageProgress(trx0, SaveImageTag,
                               (MagickOffsetType)(prefix * trx0->rows + server),
                               num_passes * trx0->rows);
          if (MagickFalse == mode)
            break;
          server++;
        }
      }
    } else {
      register const Quantum *field;
      prefix = 0;
      while (num_passes > prefix) {
        if ((8 < __user) || rsp_iov->write_png24 || rsp_iov->write_png32 ||
            rsp_iov->write_png48 || rsp_iov->write_png64 ||
            (!rsp_iov->write_png8 && !rsp_iov->IsPalette)) {
          for (server = 0; (ssize_t)trx0->rows > server; server++) {
            field =
                GetVirtualPixels(trx0, 0, server, trx0->columns, 1, read_info);
            if ((const Quantum *)NULL == field)
              break;
            if (PNG_COLOR_TYPE_GRAY == pb) {
              if (DirectClass == trx0->storage_class)
                (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                          RedQuantum, resno, read_info);
              else
                (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                          GrayQuantum, resno, read_info);
            } else if (PNG_COLOR_TYPE_GRAY_ALPHA == pb) {
              (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                        GrayAlphaQuantum, resno, read_info);
              if (MagickFalse != address && 0 == server)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Writing GRAY_ALPHA PNG pixels (3)");
            } else if (MagickFalse != sample_size)
              (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                        RGBAQuantum, resno, read_info);
            else
              (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                        RGBQuantum, resno, read_info);
            if (MagickFalse != address && 0 == server)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing row of pixels (3)");
            png_write_row(properties, resno);
            mode = SetImageProgress(
                trx0, SaveImageTag,
                (MagickOffsetType)(prefix * trx0->rows + server),
                num_passes * trx0->rows);
            if (MagickFalse == mode)
              break;
          }
        } else {
          if ((PNG_COLOR_TYPE_GRAY != pb) &&
              (PNG_COLOR_TYPE_GRAY_ALPHA != pb)) {
            if (MagickFalse != address)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  pass %d, Image Is not GRAY or GRAY_ALPHA",
                                   prefix);
            SetQuantumDepth(trx0, msg, 8);
            __user = 8;
          }
          for (server = 0; (ssize_t)trx0->rows > server; server++) {
            if (MagickFalse != address && 0 == server)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA",
                  prefix);
            field =
                GetVirtualPixels(trx0, 0, server, trx0->columns, 1, read_info);
            if ((const Quantum *)NULL == field)
              break;
            if (PNG_COLOR_TYPE_GRAY == pb) {
              SetQuantumDepth(trx0, msg, trx0->depth);
              (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                        GrayQuantum, resno, read_info);
            } else if (PNG_COLOR_TYPE_GRAY_ALPHA == pb) {
              if (MagickFalse != address && 0 == server)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing GRAY_ALPHA PNG pixels (4)");
              (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                        GrayAlphaQuantum, resno, read_info);
            } else {
              (void)ExportQuantumPixels(trx0, (CacheView *)NULL, msg,
                                        IndexQuantum, resno, read_info);
              if (MagickFalse != address && 2 >= server) {
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing row of non-gray pixels (4)");
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",
                                     (int)resno[0], (int)resno[1]);
              }
            }
            png_write_row(properties, resno);
            mode = SetImageProgress(
                trx0, SaveImageTag,
                (MagickOffsetType)(prefix * trx0->rows + server),
                num_passes * trx0->rows);
            if (MagickFalse == mode)
              break;
          }
        }
        prefix++;
      }
    }
  }
  if ((QuantumInfo *)NULL != msg)
    msg = DestroyQuantumInfo(msg);
  if (MagickFalse != address) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Wrote PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",
                         (double)settings);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",
                         (double)ping_height);
    if (rsp_iov->write_png_depth) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:bit-depth: %d",
                           rsp_iov->write_png_depth);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG bit-depth written: %d", l);
    if (rsp_iov->write_png_colortype) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:color-type: %d",
                           rsp_iov->write_png_colortype - 1);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color-type written: %d", pb);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG Interlace method: %d", packets);
  }
  if (MagickFalse == ping_exclude_tEXt || MagickFalse == ping_exclude_zTXt) {
    ResetImagePropertyIterator(trx0);
    klinux_errno = GetNextImageProperty(trx0);
    for (; klinux_errno != (const char *)NULL;) {
      png_textp success;
      link_shdr = GetImageProperty(trx0, klinux_errno, read_info);
      if ((0 != LocaleNCompare(klinux_errno, "png:", 4) &&
           0 != LocaleNCompare(klinux_errno, "jpeg:", 5)) &&
          (MagickFalse != ping_exclude_pHYs ||
           0 != LocaleCompare(klinux_errno, "density") ||
           0 != LocaleCompare(klinux_errno, "units")) &&
          (MagickFalse == source ||
           0 != LocaleNCompare(klinux_errno, "Date:", 5))) {
        if ((const char *)NULL != link_shdr) {
#if 10400 success =
              (png_textp) <=
              PNG_LIBPNG_VER png_malloc(properties,
                                        (png_alloc_size_t)sizeof(png_text));
#else text =
              (png_textp)png_malloc(ping, (png_size_t)sizeof(png_text));
#endif text[0].key = (char *)property;
          text[0].text = (char *)value;
          text[0].text_length = strlen(value);
          if (ping_exclude_tEXt != MagickFalse)
            text[0].compression = PNG_TEXT_COMPRESSION_zTXt;
          else if (ping_exclude_zTXt != MagickFalse)
            text[0].compression = PNG_TEXT_COMPRESSION_NONE;
          else {
            text[0].compression =
                image_info->compression == NoCompression ||
                        (image_info->compression == UndefinedCompression &&
                         text[0].text_length < 128)
                    ? PNG_TEXT_COMPRESSION_NONE
                    : PNG_TEXT_COMPRESSION_zTXt;
          }
          if (logging != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up text chunk");
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    keyword: '%s'", text[0].key);
          }
          png_set_text(ping, ping_info, text, 1);
          png_free(ping, text);
        }
      }
      property = GetNextImageProperty(image);
    }
  }
  (void)Magick_png_write_chunk_from_profile(trx0, "PNG-chunk-e", address);
  if (MagickFalse != ping_have_eXIf && MagickFalse == ping_exclude_eXIf) {
    char *range;
    ResetImageProfileIterator(trx0);
    for (range = GetNextImageProfile(trx0); (const char *)NULL != range;) {
      if (0 == LocaleCompare(range, "exif")) {
        const StringInfo *line;
        line = GetImageProfile(trx0, range);
        if ((StringInfo *)NULL != line) {
          png_uint_32 i;
          unsigned char opt[4], *request;
          StringInfo *rec;
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Have eXIf profile");
          rec = CloneStringInfo(line);
          request = GetStringInfoDatum(rec),
          i = (png_uint_32)GetStringInfoLength(rec);
          PNGType(opt, mng_eXIf);
          if (7 > i) {
            rec = DestroyStringInfo(rec);
            break;
          }
          i -= 6;
          LogPNGChunk(address, opt, i);
          (void)WriteBlobMSBULong(trx0, i);
          (void)WriteBlob(trx0, 4, opt);
          (void)WriteBlob(trx0, i, request + 6);
          (void)WriteBlobMSBULong(
              trx0, crc32(crc32(0, opt, 4), request + 6, (uInt)i));
          rec = DestroyStringInfo(rec);
          break;
        }
      }
      range = GetNextImageProfile(trx0);
    }
  }
  if (MagickFalse != address)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG end info");
  png_write_end(properties, number);
  if (rsp_iov->need_fram && BackgroundDispose == (int)trx0->dispose) {
    if (rsp_iov->o.expr || rsp_iov->o.server || (rsp_iov->o.proc != settings) ||
        (rsp_iov->o.sequence != ping_height)) {
      unsigned char opt[32];
      (void)WriteBlobMSBULong(trx0, 27L);
      PNGType(opt, mng_FRAM);
      LogPNGChunk(address, mng_FRAM, 27L);
      opt[4] = 4;
      opt[5] = 0;
      opt[6] = 1;
      opt[7] = 0;
      opt[8] = 1;
      opt[9] = 0;
      PNGLong(opt + 10, (png_uint_32)(0L));
      opt[14] = 0;
      PNGLong(opt + 15, (png_uint_32)(rsp_iov->o.expr));
      PNGLong(opt + 19, (png_uint_32)(rsp_iov->o.expr + settings));
      PNGLong(opt + 23, (png_uint_32)(rsp_iov->o.server));
      PNGLong(opt + 27, (png_uint_32)(rsp_iov->o.server + ping_height));
      (void)WriteBlob(trx0, 31, opt);
      (void)WriteBlobMSBULong(trx0, crc32(0, opt, 31));
      rsp_iov->old_framing_mode = 4;
      rsp_iov->framing_mode = 1;
    } else
      rsp_iov->framing_mode = 3;
  }
  if (rsp_iov->write_mng && !rsp_iov->need_fram && (3 == (int)trx0->dispose))
    png_error(properties,
              "Cannot convert GIF with disposal method 3 to MNG-LC");
  png_destroy_write_struct(&properties, &number);
  handle = RelinquishVirtualMemory(handle);
  if (MagickFalse != threshold_image)
    (void)CloseBlob(trx0);
  result = DestroyImageInfo(result);
  trx0 = DestroyImage(trx0);
  substream[0] = (char)l;
  substream[1] = '   \ 0 ';
  (void)SetImageProperty(IMimage, "png:bit-depth-written", substream,
                         read_info);
  if (MagickFalse != address)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif return (MagickTrue);
}