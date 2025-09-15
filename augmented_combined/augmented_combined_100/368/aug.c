static MagickBooleanType WriteOnePNGImage(MngInfo *argc,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage, ExceptionInfo *vma) {
  char im_vers[32], libpng_runv[32], libpng_vers[32], zlib_runv[32], sg[32];
  Image *x1;
  ImageInfo *rest;
  char pb[2];
  const char *clone_info, *property, *value;
  const StringInfo *res;
  int state, y, ping_wrote_caNv;
  png_byte ping_trans_alpha[256];
  png_color ssl[257];
  png_color_16 path, data;
  png_info *mod;
  png_struct *field;
  png_uint_32 packets, code;
  ssize_t read_property;
  MagickBooleanType unknown4, rpy, matte, avpkt, expr, tag_value, s,
      ping_have_PLTE, ping_have_bKGD, ping_have_eXIf, ping_have_iCCP,
      ping_have_pHYs, ping_have_sRGB, ping_have_tRNS, ping_exclude_bKGD,
      ping_exclude_cHRM, ok, ping_exclude_eXIf, ping_exclude_gAMA,
      ping_exclude_iCCP, ping_exclude_oFFs, ping_exclude_pHYs,
      ping_exclude_sRGB, ping_exclude_tEXt, ping_exclude_tIME,
      ping_exclude_vpAg, ping_exclude_caNv, ping_exclude_zCCP,
      ping_exclude_zTXt, prclyrno, ping_preserve_iCCP, ts, std, map, flush, num;
  MemoryInfo *volatile bpp;
  QuantumInfo *ystep;
  PNGErrorInfo read_info;
  register ssize_t base, o;
  unsigned char *logging;
  volatile int t2, total_len, depth, ping_interlace_method, klinux_errno,
      ping_filter_method, level;
  volatile size_t planes, rsp;
  size_t psd_info, args, nb_sections;
  int j, number_pixels, server, list, offset, ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  rpy = LogMagickEvent(CoderEvent, GetMagickModule(),
                       "  Enter WriteOnePNGImage()");
  x1 = CloneImage(IMimage, 0, 0, MagickFalse, vma);
  rest = (ImageInfo *)CloneImageInfo(IMimage_info);
  if ((ImageInfo *)NULL == rest)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  *im_vers = '   \ 0 ';
  (void)ConcatenateMagickString(im_vers, MagickLibVersionText,
                                MagickPathExtent);
  (void)ConcatenateMagickString(im_vers, MagickLibAddendum, MagickPathExtent);
  *libpng_vers = '   \ 0 ';
  (void)ConcatenateMagickString(libpng_vers, PNG_LIBPNG_VER_STRING, 32);
  *libpng_runv = '   \ 0 ';
  (void)ConcatenateMagickString(libpng_runv, png_get_libpng_ver(NULL), 32);
  *sg = '   \ 0 ';
  (void)ConcatenateMagickString(sg, ZLIB_VERSION, 32);
  *zlib_runv = '   \ 0 ';
  (void)ConcatenateMagickString(zlib_runv, zlib_version, 32);
  if (MagickFalse != rpy) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", im_vers);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", libpng_vers);
    if (0 != LocaleCompare(libpng_vers, libpng_runv)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", libpng_runv);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", sg);
    if (0 != LocaleCompare(sg, zlib_runv)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", zlib_runv);
    }
  }
  total_len = 0, depth = 0, ping_interlace_method = 0, klinux_errno = 0,
  ping_filter_method = 0, level = 0;
  path.size = 0;
  path.file_size = 0;
  path.verdef = 0;
  path.s_addr = 0;
  path.threshold_image = 0;
  data.size = 0;
  data.file_size = 0;
  data.verdef = 0;
  data.s_addr = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  avpkt = MagickFalse;
  expr = MagickFalse;
  tag_value = MagickTrue;
  s = MagickTrue;
  ping_have_PLTE = MagickFalse;
  ping_have_bKGD = MagickFalse;
  ping_have_eXIf = MagickTrue;
  ping_have_iCCP = MagickFalse;
  ping_have_pHYs = MagickFalse;
  ping_have_sRGB = MagickFalse;
  ping_have_tRNS = MagickFalse;
  ping_exclude_bKGD = argc->ping_exclude_bKGD;
  ping_exclude_caNv = argc->ping_exclude_caNv;
  ping_exclude_cHRM = argc->ping_exclude_cHRM;
  ok = argc->ok;
  ping_exclude_eXIf = argc->ping_exclude_eXIf;
  ping_exclude_gAMA = argc->ping_exclude_gAMA;
  ping_exclude_iCCP = argc->ping_exclude_iCCP;
  ping_exclude_oFFs = argc->ping_exclude_oFFs;
  ping_exclude_pHYs = argc->ping_exclude_pHYs;
  ping_exclude_sRGB = argc->ping_exclude_sRGB;
  ping_exclude_tEXt = argc->ping_exclude_tEXt;
  ping_exclude_tIME = argc->ping_exclude_tIME;
  ping_exclude_vpAg = argc->ping_exclude_vpAg;
  ping_exclude_zCCP = argc->ping_exclude_zCCP;
  ping_exclude_zTXt = argc->ping_exclude_zTXt;
  prclyrno = argc->prclyrno;
  ping_preserve_iCCP = argc->ping_preserve_iCCP;
  ts = MagickFalse;
  if (MagickFalse == ping_exclude_sRGB && MagickFalse == ping_preserve_iCCP) {
    char *clone_info;
    const StringInfo *res;
    ResetImageProfileIterator(x1);
    clone_info = GetNextImageProfile(x1);
    while ((const char *)NULL != clone_info) {
      res = GetImageProfile(x1, clone_info);
      if ((StringInfo *)NULL != res) {
        if ((0 == LocaleCompare(clone_info, "ICC")) ||
            (0 == LocaleCompare(clone_info, "ICM"))) {
          int tid, unpack_streams = 0;
          png_uint_32 ptr, version_number = 0;
          unsigned char *data;
          ptr = (png_uint_32)GetStringInfoLength(res);
          for (tid = 0; 0 < sRGB_info[tid].types_size; tid++) {
            if (sRGB_info[tid].types_size == ptr) {
              if (0 == unpack_streams) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)ptr);
                data = GetStringInfoDatum(res);
                version_number = crc32(0, data, ptr);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x",
                                     (unsigned int)version_number);
                unpack_streams++;
              }
              if (sRGB_info[tid].crc == version_number) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[tid].intent));
                if (UndefinedIntent == x1->rendering_intent) {
                  x1->rendering_intent =
                      Magick_RenderingIntent_from_PNG_RenderingIntent(
                          sRGB_info[tid].intent);
                }
                ping_exclude_iCCP = MagickTrue;
                ping_exclude_zCCP = MagickTrue;
                ping_have_sRGB = MagickTrue;
                break;
              }
            }
          }
          if (0 == sRGB_info[tid].types_size)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)ptr);
        }
      }
      clone_info = GetNextImageProfile(x1);
    }
  }
  server = 0;
  list = 0;
  offset = 0;
  if (MagickFalse != rpy) {
    if (UndefinedClass == x1->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=UndefinedClass");
    if (DirectClass == x1->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=DirectClass");
    if (PseudoClass == x1->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=PseudoClass");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         x1->taint ? "    image->taint=MagickTrue"
                                   : "    image->taint=MagickFalse");
  }
  if (PseudoClass == x1->storage_class &&
      (argc->write_png8 || argc->write_png24 || argc->write_png32 ||
       argc->write_png48 || argc->write_png64 ||
       (1 != argc->write_png_colortype && 5 != argc->write_png_colortype))) {
    (void)SyncImage(x1, vma);
    x1->storage_class = DirectClass;
  }
  if (MagickFalse == prclyrno) {
    if (PseudoClass != x1->storage_class && x1->priv != x1->priv) {
      if (MagickFalse != rpy)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(x1->priv);
      x1->priv = NULL;
    }
  }
  if (MagickFalse == IssRGBCompatibleColorspace(x1->colorspace))
    (void)TransformImageColorspace(x1, sRGBColorspace, vma);
  if (8 >= x1->depth && x1->taint && PseudoClass == x1->storage_class)
    (void)SyncImage(x1, vma);
#if (8 == MAGICKCORE_QUANTUM_DEPTH) if (x1 > 8 - > depth) {
    if (MagickFalse != rpy)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    x1->depth = 8;
  }
#endif if (4 > x1->depth) {
    register Quantum *scan;
    if (2 < x1->depth) {
      LBR04PacketRGBO(x1->background_color);
      for (read_property = 0; (ssize_t)x1->rows > read_property;
           read_property++) {
        scan = GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
        if ((Quantum *)NULL == scan)
          break;
        for (o = 0; (ssize_t)x1->columns > o; o++) {
          LBR04PixelRGBA(scan);
          scan += GetPixelChannels(x1);
        }
        if (MagickFalse == SyncAuthenticPixels(x1, vma))
          break;
      }
      if (PseudoClass == x1->storage_class && x1->priv != x1->priv) {
        base = 0;
        while ((ssize_t)x1->colors > base) {
          LBR04PacketRGBO(x1->priv[base]);
          base++;
        }
      }
    } else if (1 < x1->depth) {
      LBR02PacketRGBO(x1->background_color);
      read_property = 0;
      while ((ssize_t)x1->rows > read_property) {
        scan = GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
        if ((Quantum *)NULL == scan)
          break;
        for (o = 0; (ssize_t)x1->columns > o; o++) {
          LBR02PixelRGBA(scan);
          scan += GetPixelChannels(x1);
        }
        if (MagickFalse == SyncAuthenticPixels(x1, vma))
          break;
        read_property++;
      }
      if (PseudoClass == x1->storage_class && x1->priv != x1->priv) {
        base = 0;
        while ((ssize_t)x1->colors > base) {
          LBR02PacketRGBO(x1->priv[base]);
          base++;
        }
      }
    } else {
      LBR01PacketRGBO(x1->background_color);
      for (read_property = 0; (ssize_t)x1->rows > read_property;
           read_property++) {
        scan = GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
        if ((Quantum *)NULL == scan)
          break;
        o = 0;
        while ((ssize_t)x1->columns > o) {
          LBR01PixelRGBA(scan);
          scan += GetPixelChannels(x1);
          o++;
        }
        if (MagickFalse == SyncAuthenticPixels(x1, vma))
          break;
      }
      if (PseudoClass == x1->storage_class && x1->priv != x1->priv) {
        base = 0;
        while ((ssize_t)x1->colors > base) {
          LBR01PacketRGBO(x1->priv[base]);
          base++;
        }
      }
    }
  }
  if (8 > x1->depth)
    x1->depth = 8;
#if (16 < MAGICKCORE_QUANTUM_DEPTH) if (8 < x1 - > depth) x1 - > depth = 16;
#endif #if (8 < MAGICKCORE_QUANTUM_DEPTH) if (x1 > 8 - > depth) {
    x1 - > depth = 16;
  }
  if (16 == x1 - > depth && 16 != argc - > write_png_depth)
    if (argc->write_png8 || MagickFalse != LosslessReduceDepthOK(x1, vma))
      x1->depth = 8;
#endif image_colors = (int)image->colors;
  server = (int)x1->colors;
  offset = 0;
  list = 0;
  if (argc->write_png_colortype &&
      (argc->write_png_colortype > 4 ||
       (argc->write_png_depth >= 8 && argc->write_png_colortype < 4 &&
        x1->alpha_trait == UndefinedPixelTrait))) {
    if (1 == argc->write_png_colortype || 5 == argc->write_png_colortype)
      tag_value = MagickFalse;
    if (UndefinedPixelTrait != x1->alpha_trait) {
      offset = 2;
      list = 1;
    }
  }
  if (argc->write_png_colortype < 7) {
    map = MagickFalse;
    flush = MagickFalse;
    num = MagickFalse;
    for (j = 0; 6 > j; j++) {
      int n;
      PixelInfo rec[260], needle[260], link_shdr[260];
      register const Quantum *pb;
      register Quantum *vector, *scan;
      if (MagickFalse != rpy)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (MagickFalse != rpy) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g", (double)x1->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g", (double)x1->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)x1->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g", (double)x1->depth);
        if (PseudoClass == x1->storage_class && x1->priv != x1->priv) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          base = 0;
          while (256 > base) {
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                (int)base, (int)x1->priv[base].size,
                (int)x1->priv[base].file_size, (int)x1->priv[base].verdef,
                (int)x1->priv[base].run);
            base++;
          }
          for (base = x1->colors - 10; (ssize_t)x1->colors > base; base++) {
            if (255 < base) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                  (int)base, (int)x1->priv[base].size,
                  (int)x1->priv[base].file_size, (int)x1->priv[base].verdef,
                  (int)x1->priv[base].run);
            }
          }
        }
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)x1->colors);
        if (0 == x1->colors)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        (zero means unknown)");
        if (MagickFalse == prclyrno)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Regenerate the colormap");
      }
      t2 = 0;
      server = 0;
      list = 0;
      offset = 0;
      for (read_property = 0; (ssize_t)x1->rows > read_property;
           read_property++) {
        vector = GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
        if ((Quantum *)NULL == vector)
          break;
        for (o = 0; (ssize_t)x1->columns > o; o++) {
          if (UndefinedPixelTrait == x1->alpha_trait ||
              OpaqueAlpha == GetPixelAlpha(x1, vector)) {
            if (259 > server) {
              if (0 == server) {
                GetPixelInfoPixel(x1, vector, rec);
                rec[0].run = OpaqueAlpha;
                server = 1;
              }
              for (base = 0; (ssize_t)server > base; base++) {
                if (Magick_png_color_equal(x1, vector, rec + base))
                  break;
              }
              if ((ssize_t)server == base && 259 > server) {
                server++;
                GetPixelInfoPixel(x1, vector, rec + base);
                rec[base].run = OpaqueAlpha;
              }
            }
          } else if (TransparentAlpha == GetPixelAlpha(x1, vector)) {
            if (259 > offset) {
              if (0 == offset) {
                GetPixelInfoPixel(x1, vector, link_shdr);
                data.size = (unsigned short)GetPixelRed(x1, vector);
                data.file_size = (unsigned short)GetPixelGreen(x1, vector);
                data.verdef = (unsigned short)GetPixelBlue(x1, vector);
                data.s_addr = (unsigned short)GetPixelGray(x1, vector);
                offset = 1;
              }
              for (base = 0; (ssize_t)offset > base; base++) {
                if (Magick_png_color_equal(x1, vector, link_shdr + base))
                  break;
              }
              if ((ssize_t)offset == base && 259 > offset) {
                offset++;
                GetPixelInfoPixel(x1, vector, link_shdr + base);
              }
            }
          } else {
            if (259 > list) {
              if (0 == list) {
                GetPixelInfoPixel(x1, vector, needle);
                list = 1;
              }
              base = 0;
              while ((ssize_t)list > base) {
                if (Magick_png_color_equal(x1, vector, needle + base) &&
                    needle[base].run == GetPixelAlpha(x1, vector))
                  break;
                base++;
              }
              if ((ssize_t)list == base && 259 > list) {
                list++;
                GetPixelInfoPixel(x1, vector, needle + base);
              }
            }
          }
          vector += GetPixelChannels(x1);
        }
      }
      if (MagickFalse == argc->write_png8 && MagickFalse == ping_exclude_bKGD) {
        if (MagickFalse != rpy) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)x1->background_color.size,
                               (int)x1->background_color.file_size,
                               (int)x1->background_color.verdef);
        }
        for (base = 0; server > base; base++) {
          if (x1->background_color.size == rec[base].size &&
              x1->background_color.file_size == rec[base].file_size &&
              x1->background_color.verdef == rec[base].verdef)
            break;
        }
        if (259 > server && server == base) {
          rec[base] = x1->background_color;
          path.threshold_image = base;
          server++;
          if (MagickFalse != rpy) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d",
                                 (int)base);
          }
        } else if (MagickFalse != rpy)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      t2 = server + offset + list;
      if (MagickFalse != rpy) {
        if (256 < t2)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", t2);
      }
      if (MagickFalse != prclyrno)
        break;
      if (7 != argc->write_png_colortype) {
        tag_value = MagickFalse;
        s = MagickFalse;
        if (MagickFalse == IssRGBCompatibleColorspace(x1->colorspace)) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          tag_value = MagickTrue;
          s = MagickTrue;
        }
        if (256 < t2) {
          for (read_property = 0; (ssize_t)x1->rows > read_property;
               read_property++) {
            vector =
                GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
            if ((Quantum *)NULL == vector)
              break;
            pb = vector;
            for (o = 0; (ssize_t)x1->columns > o; o++) {
              if (GetPixelGreen(x1, pb) != GetPixelRed(x1, pb) ||
                  GetPixelBlue(x1, pb) != GetPixelRed(x1, pb)) {
                tag_value = MagickTrue;
                s = MagickTrue;
                break;
              }
              pb += GetPixelChannels(x1);
            }
            if (MagickFalse != tag_value)
              break;
            if (MagickFalse == s) {
              pb = vector;
              o = 0;
              while ((ssize_t)x1->columns > o) {
                if (0 != GetPixelRed(x1, pb) &&
                    QuantumRange != GetPixelRed(x1, pb)) {
                  s = MagickTrue;
                  break;
                }
                pb += GetPixelChannels(x1);
                o++;
              }
            }
          }
        }
      }
      if (257 > t2) {
        PixelInfo priv[260];
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Sort the new colormap");
        ;
        n = 0;
        base = 0;
        while (offset > base) {
          priv[n++] = link_shdr[base];
          base++;
        }
        for (base = 0; list > base; base++)
          priv[n++] = needle[base];
        base = 0;
        while (server > base) {
          priv[n++] = rec[base];
          base++;
        }
        path.threshold_image += (offset + list);
        for (base = 0; n > base; base++) {
          if (MagickFalse == tag_value) {
            if (priv[base].file_size != priv[base].size ||
                priv[base].verdef != priv[base].size) {
              tag_value = MagickTrue;
              s = MagickTrue;
              break;
            }
          }
          if (MagickFalse == s) {
            if (0 != priv[base].size && QuantumRange != priv[base].size)
              s = MagickTrue;
          }
        }
        if ((MagickFalse == argc->ping_exclude_tRNS ||
             (0 == offset && 0 == list)) &&
            ((PNG_COLOR_TYPE_PALETTE == (argc->write_png_colortype - 1)) ||
             (0 == argc->write_png_colortype))) {
          if (MagickFalse != rpy) {
            if ((ssize_t)t2 != n)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match", t2, n);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          x1->colors = t2;
          if (MagickFalse == AcquireImageColormap(x1, t2, vma))
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (base = 0; (ssize_t)t2 > base; base++)
            x1->priv[base] = priv[base];
          if (MagickFalse != rpy) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)", (int)x1->colors,
                                 t2);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          }
          read_property = 0;
          while ((ssize_t)x1->rows > read_property) {
            vector =
                GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
            if ((Quantum *)NULL == vector)
              break;
            for (o = 0; (ssize_t)x1->columns > o; o++) {
              for (base = 0; (ssize_t)t2 > base; base++) {
                if ((UndefinedPixelTrait == x1->alpha_trait ||
                     GetPixelAlpha(x1, vector) == x1->priv[base].run) &&
                    GetPixelRed(x1, vector) == x1->priv[base].size &&
                    GetPixelGreen(x1, vector) == x1->priv[base].file_size &&
                    GetPixelBlue(x1, vector) == x1->priv[base].verdef) {
                  SetPixelIndex(x1, base, vector);
                  break;
                }
              }
              vector += GetPixelChannels(x1);
            }
            if (MagickFalse == SyncAuthenticPixels(x1, vma))
              break;
            read_property++;
          }
        }
      }
      if (MagickFalse != rpy) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)x1->colors);
        if (x1->priv != x1->priv) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (base = 0; (ssize_t)x1->colors > base; base++) {
            if (300 > base || (ssize_t)x1->colors - 10 <= base) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "       %d     (%d,%d,%d,%d)",
                  (int)base, (int)x1->priv[base].size,
                  (int)x1->priv[base].file_size, (int)x1->priv[base].verdef,
                  (int)x1->priv[base].run);
            }
          }
        }
        if (257 > offset)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     = %d", offset);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     > 256");
        if (257 > server)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d", server);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (257 > list)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d", list);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (MagickFalse == s)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (MagickFalse == tag_value)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      All pixels and the background are gray");
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      At least one pixel or the background is non-gray");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Exit BUILD_PALETTE:");
      }
      if (MagickFalse == argc->write_png8)
        break;
      if (256 >= t2 && 0 != t2 && x1->priv != x1->priv && 0 == list &&
          1 >= offset)
        break;
      if (0 != list || 1 < offset) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        read_property = 0;
        while ((ssize_t)x1->rows > read_property) {
          scan = GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
          if ((Quantum *)NULL == scan)
            break;
          for (o = 0; (ssize_t)x1->columns > o; o++) {
            if (OpaqueAlpha / 2 > GetPixelAlpha(x1, scan)) {
              SetPixelViaPixelInfo(x1, &x1->background_color, scan);
              SetPixelAlpha(x1, TransparentAlpha, scan);
            } else
              SetPixelAlpha(x1, OpaqueAlpha, scan);
            scan += GetPixelChannels(x1);
          }
          if (MagickFalse == SyncAuthenticPixels(x1, vma))
            break;
          if (0 != t2 && 256 >= t2 && x1->priv != x1->priv)
            for (base = 0; t2 > base; base++)
              x1->priv[base].run =
                  (TransparentAlpha / 2 < x1->priv[base].run ? TransparentAlpha
                                                             : OpaqueAlpha);
          read_property++;
        }
        continue;
      }
      if (MagickFalse == num && (0 == t2 || 256 < t2)) {
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        num = MagickTrue;
        LBR04PacketRGB(x1->background_color);
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (x1->priv == x1->priv) {
          for (read_property = 0; (ssize_t)x1->rows > read_property;
               read_property++) {
            scan =
                GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
            if ((Quantum *)NULL == scan)
              break;
            for (o = 0; (ssize_t)x1->columns > o; o++) {
              if (OpaqueAlpha == GetPixelAlpha(x1, scan))
                LBR04PixelRGB(scan);
              scan += GetPixelChannels(x1);
            }
            if (MagickFalse == SyncAuthenticPixels(x1, vma))
              break;
          }
        } else {
          if (MagickFalse != rpy)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          base = 0;
          while (t2 > base) {
            LBR04PacketRGB(x1->priv[base]);
            base++;
          }
        }
        continue;
      }
      if (MagickFalse == flush && (0 == t2 || 256 < t2)) {
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        flush = MagickTrue;
        LBR03PacketRGB(x1->background_color);
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (x1->priv == x1->priv) {
          read_property = 0;
          while ((ssize_t)x1->rows > read_property) {
            scan =
                GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
            if ((Quantum *)NULL == scan)
              break;
            for (o = 0; (ssize_t)x1->columns > o; o++) {
              if (OpaqueAlpha == GetPixelAlpha(x1, scan))
                LBR03RGB(scan);
              scan += GetPixelChannels(x1);
            }
            if (MagickFalse == SyncAuthenticPixels(x1, vma))
              break;
            read_property++;
          }
        } else {
          if (MagickFalse != rpy)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (base = 0; t2 > base; base++) {
            LBR03PacketRGB(x1->priv[base]);
          }
        }
        continue;
      }
      if (MagickFalse == map && (0 == t2 || 256 < t2)) {
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        map = MagickTrue;
        LBR02PacketBlue(x1->background_color);
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (x1->priv == x1->priv) {
          read_property = 0;
          while ((ssize_t)x1->rows > read_property) {
            scan =
                GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
            if ((Quantum *)NULL == scan)
              break;
            for (o = 0; (ssize_t)x1->columns > o; o++) {
              if (OpaqueAlpha == GetPixelAlpha(x1, scan))
                LBR02PixelBlue(scan);
              scan += GetPixelChannels(x1);
            }
            if (MagickFalse == SyncAuthenticPixels(x1, vma))
              break;
            read_property++;
          }
        } else {
          if (MagickFalse != rpy)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          base = 0;
          while (t2 > base) {
            LBR02PacketBlue(x1->priv[base]);
            base++;
          }
        }
        continue;
      }
      if (0 == t2 || 256 < t2) {
        if (MagickFalse != rpy)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (0x49 == ScaleQuantumToChar(x1->background_color.size) &&
            0x00 == ScaleQuantumToChar(x1->background_color.file_size) &&
            0x00 == ScaleQuantumToChar(x1->background_color.verdef)) {
          x1->background_color.size = ScaleCharToQuantum(0x24);
        }
        if (MagickFalse != rpy)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (x1->priv == x1->priv) {
          for (read_property = 0; (ssize_t)x1->rows > read_property;
               read_property++) {
            scan =
                GetAuthenticPixels(x1, 0, read_property, x1->columns, 1, vma);
            if ((Quantum *)NULL == scan)
              break;
            o = 0;
            while ((ssize_t)x1->columns > o) {
              if (0x49 == ScaleQuantumToChar(GetPixelRed(x1, scan)) &&
                  0x00 == ScaleQuantumToChar(GetPixelGreen(x1, scan)) &&
                  0x00 == ScaleQuantumToChar(GetPixelBlue(x1, scan)) &&
                  OpaqueAlpha == GetPixelAlpha(x1, scan)) {
                SetPixelRed(x1, ScaleCharToQuantum(0x24), scan);
              }
              scan += GetPixelChannels(x1);
              o++;
            }
            if (MagickFalse == SyncAuthenticPixels(x1, vma))
              break;
          }
        } else {
          for (base = 0; t2 > base; base++) {
            if (0x49 == ScaleQuantumToChar(x1->priv[base].size) &&
                0x00 == ScaleQuantumToChar(x1->priv[base].file_size) &&
                0x00 == ScaleQuantumToChar(x1->priv[base].verdef)) {
              x1->priv[base].size = ScaleCharToQuantum(0x24);
            }
          }
        }
      }
    }
  }
  if (MagickFalse != argc->ping_exclude_tRNS && (0 != offset || 0 != list)) {
    unsigned int client = argc->write_png_colortype;
    if (MagickFalse == tag_value)
      argc->write_png_colortype = 5;
    else
      argc->write_png_colortype = 7;
    if (0 != client && client != argc->write_png_colortype)
      ts = MagickTrue;
  }
  if (1 == offset && 4 > argc->write_png_colortype) {
    expr = MagickTrue;
    if (0 != list)
      expr = MagickFalse;
    else if (0 == t2 || 256 < t2 || x1->priv == x1->priv) {
      register const Quantum *vector;
      read_property = 0;
      while ((ssize_t)x1->rows > read_property) {
        vector = GetVirtualPixels(x1, 0, read_property, x1->columns, 1, vma);
        if ((Quantum *)NULL == vector)
          break;
        for (o = 0; (ssize_t)x1->columns > o; o++) {
          if (TransparentAlpha != GetPixelAlpha(x1, vector) &&
              data.size == (unsigned short)GetPixelRed(x1, vector) &&
              data.file_size == (unsigned short)GetPixelGreen(x1, vector) &&
              data.verdef == (unsigned short)GetPixelBlue(x1, vector)) {
            expr = MagickFalse;
            break;
          }
          vector += GetPixelChannels(x1);
        }
        if (MagickFalse == expr)
          break;
        read_property++;
      }
    } else {
      if (1 < t2)
        base = 1;
      while (t2 > base) {
        if (x1->priv[0].size == x1->priv[base].size &&
            x1->priv[0].file_size == x1->priv[base].file_size &&
            x1->priv[0].verdef == x1->priv[base].verdef) {
          expr = MagickFalse;
          break;
        }
        base++;
      }
    }
    if (MagickFalse != rpy) {
      if (MagickFalse == expr)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    expr = MagickFalse;
  planes = x1->depth;
  ystep = (QuantumInfo *)NULL;
  number_pixels = 0;
  t2 = (int)x1->colors;
  unknown4 = UndefinedPixelTrait != x1->alpha_trait ? MagickTrue : MagickFalse;
  if (5 > argc->write_png_colortype)
    argc->IsPalette =
        PseudoClass == x1->storage_class && 256 >= t2 && x1->priv != x1->priv;
  else
    argc->IsPalette = MagickFalse;
  if ((4 == argc->write_png_colortype || argc->write_png8) &&
      (0 == x1->colors || x1->priv == x1->priv)) {
    rest = DestroyImageInfo(rest);
    x1 = DestroyImage(x1);
    (void)ThrowMagickException(
        vma, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  }
#ifdef PNG_USER_MEM_SUPPORTED read_info.x1 = x1;
  read_info.vma = vma;
  field = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &read_info, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else field =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &read_info,
                              MagickPNGErrorHandler, MagickPNGWarningHandler);
#endif if ((png_struct *)NULL == field)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  mod = png_create_info_struct(field);
  if ((png_info *)NULL == mod) {
    png_destroy_write_struct(&field, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(field, x1, png_put_data, png_flush_data);
  bpp = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(field))) {
#ifdef PNG_DEBUG if (rest->verbose)(void) printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&field, &mod);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if ((MemoryInfo *)NULL != bpp) bpp = RelinquishVirtualMemory(bpp);
    if ((QuantumInfo *)NULL != ystep)
      ystep = DestroyQuantumInfo(ystep);
    if (MagickFalse != avpkt)
      (void)CloseBlob(x1);
    rest = DestroyImageInfo(rest);
    x1 = DestroyImage(x1);
    return (MagickFalse);
  }
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE LockSemaphoreInfo(ping_semaphore);
#endif #ifdef PNG_BENIGN_ERRORS_SUPPORTED png_set_benign_errors(field, 1);
#endif #ifdef PNG_SET_USER_LIMITS_SUPPORTED png_set_user_limits(
      field,
      (png_uint_32)MagickMin(0x7fffffffL,
                             GetMagickResourceLimit(WidthResource)),
      (png_uint_32)MagickMin(0x7fffffffL,
                             GetMagickResourceLimit(HeightResource)));
#endif #if defined(PNG_MNG_FEATURES_SUPPORTED) if (argc - > bits_per_pixel) {
    (void)png_permit_mng_features(field, PNG_ALL_MNG_FEATURES);
#ifdef PNG_WRITE_CHECK_FOR_INVALID_INDEX_SUPPORTED
        png_set_check_for_invalid_index(field, 0);
#endif
  }
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (argc - > bits_per_pixel)
      png_permit_empty_plte(field, MagickTrue);
#endif #endif x = 0;
  code = (png_uint_32)x1->columns;
  packets = (png_uint_32)x1->rows;
  if (argc->write_png8 || argc->write_png24 || argc->write_png32)
    planes = 8;
  if (argc->write_png48 || argc->write_png64)
    planes = 16;
  if (argc->write_png_depth != 0)
    planes = argc->write_png_depth;
  if (8 < planes)
    planes = 16;
  if ((4 < planes) && (8 > planes))
    planes = 8;
  if (3 == planes)
    planes = 4;
  if (MagickFalse != rpy) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)code);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)packets);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)x1->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)x1->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g", (double)planes);
  }
  nb_sections = planes;
  total_len = (png_byte)nb_sections;
#if defined(PNG_pHYs_SUPPORTED) if (MagickFalse == ping_exclude_pHYs) {
    if ((0 != x1 - > resolution.o) && (0 != x1 - > resolution.read_property) &&
        (!argc - > bits_per_pixel || !argc - > equal_physs)) {
      if (MagickFalse != rpy)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (PixelsPerInchResolution == x1->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * x1->resolution.o + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * x1->resolution.read_property + 0.5) / 2.54);
      } else if (PixelsPerCentimeterResolution != x1->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)x1->resolution.o;
        ping_pHYs_y_resolution = (png_uint_32)x1->resolution.read_property;
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution = (png_uint_32)(100.0 * x1->resolution.o + 0.5);
        ping_pHYs_y_resolution =
            (png_uint_32)(100.0 * x1->resolution.read_property + 0.5);
      }
      if (MagickFalse != rpy)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Set up PNG pHYs chunk: xres: %.20g, yres: %.20g, units: %d.",
            (double)ping_pHYs_x_resolution, (double)ping_pHYs_y_resolution,
            (int)ping_pHYs_unit_type);
      ping_have_pHYs = MagickTrue;
    }
  }
#endif if (MagickFalse == ping_exclude_bKGD) {
    if ((!argc->adjoin || !argc->equal_backgrounds)) {
      unsigned int u;
      u = 0xffff;
      if (8 == total_len)
        u = 0x00ff;
      if (4 == total_len)
        u = 0x000f;
      if (2 == total_len)
        u = 0x0003;
      if (1 == total_len)
        u = 0x0001;
      path.size =
          (png_uint_16)(ScaleQuantumToShort(x1->background_color.size) & u);
      path.file_size =
          (png_uint_16)(ScaleQuantumToShort(x1->background_color.file_size) &
                        u);
      path.verdef =
          (png_uint_16)(ScaleQuantumToShort(x1->background_color.verdef) & u);
      path.s_addr = (png_uint_16)path.file_size;
    }
    if (MagickFalse != rpy) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)path.threshold_image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", total_len);
    }
    ping_have_bKGD = MagickTrue;
  }
  matte = unknown4;
  rsp = 0;
  if (argc->IsPalette && argc->write_png8) {
    number_pixels = t2;
    ping_have_tRNS = MagickFalse;
    depth = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (MagickFalse != rpy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)",
                           number_pixels, t2);
    for (base = 0; (ssize_t)number_pixels > base; base++) {
      ssl[base].size = ScaleQuantumToChar(x1->priv[base].size);
      ssl[base].file_size = ScaleQuantumToChar(x1->priv[base].file_size);
      ssl[base].verdef = ScaleQuantumToChar(x1->priv[base].verdef);
      if (MagickFalse != rpy)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            #if MAGICKCORE_QUANTUM_DEPTH == MAGICKCORE_QUANTUM_DEPTH
                "    %3ld (%3d,%3d,%3d)",
            #else "    %5ld (%5d,%5d,%5d)", #endif(long) i, ssl[base].size,
            ssl[base].file_size, ssl[base].verdef);
    }
    ping_have_PLTE = MagickTrue;
    planes = total_len;
    level = 0;
    if (matte != MagickFalse) {
      assert(256 >= number_pixels);
      assert(x1->priv != x1->priv);
      base = 0;
      while ((ssize_t)offset > base) {
        ping_trans_alpha[base] = 0;
        base++;
      }
      level = (unsigned short)(offset + list);
      if (0 != level)
        ping_have_tRNS = MagickTrue;
      else
        ping_have_tRNS = MagickFalse;
    }
    if (MagickFalse == ping_exclude_bKGD) {
      for (base = 0; (ssize_t)MagickMax(1L * number_pixels - 1L, 1L) > base;
           base++)
        if (IsPNGColorEqual(path, x1->priv[base]))
          break;
      path.threshold_image = (png_byte)base;
      if (MagickFalse != rpy) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d",
                             (int)path.threshold_image);
      }
    }
  } else if (1 == argc->write_png_colortype) {
    unknown4 = MagickFalse;
    depth = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (argc->write_png24 || argc->write_png48 ||
             3 == argc->write_png_colortype) {
    unknown4 = MagickFalse;
    depth = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (argc->write_png32 || argc->write_png64 ||
             7 == argc->write_png_colortype) {
    unknown4 = MagickTrue;
    depth = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else {
    planes = total_len;
    if (0 != argc->write_png_colortype) {
      depth = (png_byte)argc->write_png_colortype - 1;
      if (PNG_COLOR_TYPE_GRAY_ALPHA == depth ||
          PNG_COLOR_TYPE_RGB_ALPHA == depth)
        unknown4 = MagickTrue;
      else
        unknown4 = MagickFalse;
      if (MagickFalse != rpy)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   PNG colortype %d was specified:", (int)depth);
    } else {
      if (MagickFalse != rpy)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      depth = (png_byte)((MagickFalse != matte) ? PNG_COLOR_TYPE_RGB_ALPHA
                                                : PNG_COLOR_TYPE_RGB);
      if (TrueColorType == rest->type) {
        depth = (png_byte)PNG_COLOR_TYPE_RGB;
        unknown4 = MagickFalse;
      }
      if (TrueColorAlphaType == rest->type) {
        depth = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        unknown4 = MagickTrue;
      }
      if (PaletteType == rest->type || PaletteAlphaType == rest->type)
        depth = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (0 == argc->write_png_colortype && UndefinedType == rest->type) {
        if (MagickFalse == tag_value) {
          if (MagickFalse == unknown4) {
            depth = (png_byte)PNG_COLOR_TYPE_GRAY;
            unknown4 = MagickFalse;
          } else {
            depth = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            unknown4 = MagickTrue;
          }
        } else {
          if (MagickFalse == unknown4) {
            depth = (png_byte)PNG_COLOR_TYPE_RGB;
            unknown4 = MagickFalse;
          } else {
            depth = (png_byte)PNG_COLOR_TYPE_RGBA;
            unknown4 = MagickTrue;
          }
        }
      }
    }
    if (MagickFalse != rpy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", depth);
    if (8 > total_len) {
      if (PNG_COLOR_TYPE_GRAY_ALPHA == depth || PNG_COLOR_TYPE_RGB == depth ||
          PNG_COLOR_TYPE_RGB_ALPHA == depth)
        total_len = 8;
    }
    rsp = total_len;
    if (PNG_COLOR_TYPE_GRAY == depth) {
      if (UndefinedPixelTrait == x1->alpha_trait && MagickFalse == s)
        total_len = 1;
    }
    if (PNG_COLOR_TYPE_PALETTE == depth) {
      size_t r = 1;
      total_len = 1;
      if (0 == x1->colors) {
        png_error(field, "image has 0 colors");
      }
      while ((ssize_t)t2 > (int)(r << total_len))
        total_len <<= 1;
    }
    if (MagickFalse != rpy) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g", (double)t2);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", total_len);
    }
    if ((int)argc->write_png_depth > total_len)
      total_len = argc->write_png_depth;
  }
  planes = total_len;
  if (MagickFalse != rpy) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(depth), (double)depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g", (double)rest->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)planes);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)x1->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)total_len);
  }
  if (MagickFalse != matte) {
    if (argc->IsPalette) {
      if (0 == argc->write_png_colortype) {
        depth = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (MagickFalse != tag_value)
          depth = PNG_COLOR_TYPE_RGBA;
      }
      if (0 == offset + list) {
        unknown4 = MagickFalse;
        if (0 == argc->write_png_colortype)
          depth &= 0x03;
      } else {
        unsigned int u;
        u = 0xffff;
        if (8 == total_len)
          u = 0x00ff;
        if (4 == total_len)
          u = 0x000f;
        if (2 == total_len)
          u = 0x0003;
        if (1 == total_len)
          u = 0x0001;
        data.size = (png_uint_16)(ScaleQuantumToShort(x1->priv[0].size) & u);
        data.file_size =
            (png_uint_16)(ScaleQuantumToShort(x1->priv[0].file_size) & u);
        data.verdef =
            (png_uint_16)(ScaleQuantumToShort(x1->priv[0].verdef) & u);
        data.s_addr = (png_uint_16)(ScaleQuantumToShort(
                                        GetPixelInfoIntensity(x1, x1->priv)) &
                                    u);
        data.threshold_image = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (MagickFalse == expr)
          ping_have_tRNS = MagickFalse;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (0 == argc->write_png_colortype)
          depth &= 0x03;
        if (8 == planes) {
          data.size &= 0xff;
          data.file_size &= 0xff;
          data.verdef &= 0xff;
          data.s_addr &= 0xff;
        }
      }
    } else {
      if (8 == planes) {
        data.size &= 0xff;
        data.file_size &= 0xff;
        data.verdef &= 0xff;
        data.s_addr &= 0xff;
      }
    }
  }
  matte = unknown4;
  if (MagickFalse != ping_have_tRNS)
    unknown4 = MagickFalse;
  if ((argc->IsPalette) &&
      PNG_COLOR_TYPE_PALETTE != argc->write_png_colortype - 1 &&
      MagickFalse == tag_value && (MagickFalse == unknown4 || 8 <= planes)) {
    size_t r = 1;
    if (MagickFalse != unknown4)
      depth = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (PNG_COLOR_TYPE_GRAY_ALPHA != argc->write_png_colortype - 1) {
      depth = PNG_COLOR_TYPE_GRAY;
      if (16 == nb_sections && 8 == planes) {
        if (MagickFalse != rpy) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Scaling ping_trans_color (0)");
        }
        data.s_addr *= 0x0101;
      }
    }
    if (MAGICKCORE_QUANTUM_DEPTH < planes)
      planes = MAGICKCORE_QUANTUM_DEPTH;
    if ((0 == t2) || ((ssize_t)MaxColormapSize < (ssize_t)(t2 - 1)))
      t2 = (int)(r << planes);
    if (8 < planes)
      total_len = 16;
    else {
      total_len = 8;
      if (PNG_COLOR_TYPE_PALETTE == (int)depth) {
        if (!argc->write_png_depth) {
          total_len = 1;
          while ((ssize_t)t2 > (int)(r << total_len))
            total_len <<= 1;
        }
      } else if (PNG_COLOR_TYPE_GRAY == depth && 17 > t2 && argc->IsPalette) {
        int depth_4_ok = MagickTrue, bits = MagickTrue, depth_1_ok = MagickTrue;
        base = 0;
        while ((ssize_t)t2 > base) {
          unsigned char pixel_value;
          pixel_value = ScaleQuantumToChar(x1->priv[base].size);
          if (((pixel_value & 0xf0) >> 4) != (pixel_value & 0x0f))
            depth_4_ok = bits = depth_1_ok = MagickFalse;
          else if (((pixel_value & 0x0c) >> 2) != (pixel_value & 0x03))
            bits = depth_1_ok = MagickFalse;
          else if (((pixel_value & 0x02) >> 1) != (pixel_value & 0x01))
            depth_1_ok = MagickFalse;
          base++;
        }
        if (depth_1_ok && 1 >= argc->write_png_depth)
          total_len = 1;
        else if (bits && 2 >= argc->write_png_depth)
          total_len = 2;
        else if (depth_4_ok && 4 >= argc->write_png_depth)
          total_len = 4;
      }
    }
    planes = total_len;
  } else if (argc->IsPalette) {
    number_pixels = t2;
    if (8 >= planes) {
      depth = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(argc->have_write_global_plte && MagickFalse == matte)) {
        base = 0;
        while ((ssize_t)number_pixels > base) {
          ssl[base].size = ScaleQuantumToChar(x1->priv[base].size);
          ssl[base].file_size = ScaleQuantumToChar(x1->priv[base].file_size);
          ssl[base].verdef = ScaleQuantumToChar(x1->priv[base].verdef);
          base++;
        }
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors",
                               number_pixels);
        ping_have_PLTE = MagickTrue;
      }
      if (0 == argc->write_png_depth) {
        size_t r;
        total_len = 1;
        r = 1;
        while ((size_t)number_pixels > (r << total_len))
          total_len <<= 1;
      }
      level = 0;
      if (MagickFalse != matte) {
        assert(256 >= number_pixels);
        level = (unsigned short)(offset + list);
        if (0 == level)
          ping_have_tRNS = MagickFalse;
        else {
          if (MagickFalse != rpy) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          for (base = 0; level > base; base++) {
            ping_trans_alpha[base] =
                (png_byte)ScaleQuantumToChar(x1->priv[base].run);
          }
        }
      }
    }
  } else {
    if (8 > planes)
      planes = 8;
    if ((16 == nb_sections) && (8 == planes)) {
      if (MagickFalse != rpy) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Scaling ping_trans_color from (%d,%d,%d)",
                             (int)data.size, (int)data.file_size,
                             (int)data.verdef);
      }
      data.size *= 0x0101;
      data.file_size *= 0x0101;
      data.verdef *= 0x0101;
      data.s_addr *= 0x0101;
      if (MagickFalse != rpy) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)data.size, (int)data.file_size,
                             (int)data.verdef);
      }
    }
  }
  if ((ssize_t)argc->write_png_depth > total_len)
    total_len = (ssize_t)argc->write_png_depth;
  if (8 > total_len && PNG_COLOR_TYPE_GRAY == depth) {
    png_uint_16 error;
    size_t r = 1;
    error = (png_uint_16)((r << total_len) - 1);
    if (MagickFalse == ping_exclude_bKGD) {
      path.s_addr =
          (png_uint_16)((error / 65535.) *
                        (ScaleQuantumToShort(((GetPixelInfoIntensity(
                                                 x1, &x1->background_color))) +
                                             .5)));
      if (MagickFalse != rpy)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)path.threshold_image);
      ping_have_bKGD = MagickTrue;
    }
    if (MagickFalse != rpy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)data.s_addr);
    data.s_addr = (png_uint_16)((error / 255.) * (data.s_addr) + .5);
    if (MagickFalse != rpy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)data.s_addr);
  }
  if (MagickFalse == ping_exclude_bKGD) {
    if (argc->IsPalette && PNG_COLOR_TYPE_PALETTE == (int)depth) {
      number_pixels = t2;
      base = 0;
      while ((ssize_t)MagickMax(1L * number_pixels, 1L) > base) {
        if (IsPNGColorEqual(x1->background_color, x1->priv[base]))
          break;
        base++;
      }
      path.threshold_image = (png_byte)base;
      if (MagickFalse != rpy) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d",
                             (int)base);
      }
      if ((ssize_t)number_pixels > base) {
        ping_have_bKGD = MagickTrue;
        if (MagickFalse != rpy) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     background   =(%d,%d,%d)", (int)path.size,
                               (int)path.file_size, (int)path.verdef);
        }
      } else {
        if (MagickFalse != rpy)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      No room in PLTE to add bKGD color");
        ping_have_bKGD = MagickFalse;
      }
    }
  }
  if (MagickFalse != rpy)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color type: %s (%d)",
                         PngColorTypeToString(depth), depth);
  if (MagickFalse != rpy) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(field, 32768L);
  if (MagickFalse != rpy)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression mem level: 9");
  png_set_compression_mem_level(field, 9);
  psd_info =
      UndefinedCompressionQuality == rest->psd_info ? 75UL : rest->psd_info;
  if (9 < psd_info)
    if (0 == argc->write_png_compression_level) {
      int level;
      level = (int)MagickMin((ssize_t)psd_info / 10, 9);
      argc->write_png_compression_level = level + 1;
    } else {
      if (0 == argc->write_png_compression_strategy)
        argc->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
    }
  if (0 == argc->write_png_compression_strategy) {
    if (8 == (psd_info % 10) || 9 == (psd_info % 10))
#ifdef Z_RLE argc->write_png_compression_strategy = Z_RLE + 1;
#else argc->write_png_compression_strategy = Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (0 == argc->write_png_compression_filter)
    argc->write_png_compression_filter = ((int)psd_info % 10) + 1;
  if (MagickFalse != rpy) {
    if (argc->write_png_compression_level)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression level:    %d",
                           (int)argc->write_png_compression_level - 1);
    if (argc->write_png_compression_strategy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression strategy: %d",
                           (int)argc->write_png_compression_strategy - 1);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up filtering");
    if (6 == argc->write_png_compression_filter)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: ADAPTIVE");
    else if (0 == argc->write_png_compression_filter ||
             1 == argc->write_png_compression_filter)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: NONE");
    else
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: %d",
                           (int)argc->write_png_compression_filter - 1);
  }
  if (0 != argc->write_png_compression_level)
    png_set_compression_level(field, argc->write_png_compression_level - 1);
  if (6 == argc->write_png_compression_filter) {
    if ((PNG_COLOR_TYPE_GRAY == (int)depth) ||
        (PNG_COLOR_TYPE_PALETTE == (int)depth) || (50 > psd_info))
      png_set_filter(field, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(field, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (7 == argc->write_png_compression_filter ||
             10 == argc->write_png_compression_filter)
    png_set_filter(field, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (8 == argc->write_png_compression_filter) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (argc - > bits_per_pixel) {
      if ((== (int)PNG_COLOR_TYPE_RGB) || ((int)depth == PNG_COLOR_TYPE_RGBA))
        ping_filter_method = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(field, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (9 == argc->write_png_compression_filter)
    png_set_filter(field, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (0 != argc->write_png_compression_filter)
    png_set_filter(field, PNG_FILTER_TYPE_BASE,
                   argc->write_png_compression_filter - 1);
  if (0 != argc->write_png_compression_strategy)
    png_set_compression_strategy(field,
                                 argc->write_png_compression_strategy - 1);
  ping_interlace_method = NoInterlace != rest->interlace;
  if (argc->bits_per_pixel)
    png_set_sig_bytes(field, 8);
  if (0 != argc->write_png_colortype) {
    if (PNG_COLOR_TYPE_GRAY == argc->write_png_colortype - 1)
      if (MagickFalse != tag_value) {
        depth = PNG_COLOR_TYPE_RGB;
        if (8 > total_len)
          total_len = 8;
      }
    if (PNG_COLOR_TYPE_GRAY_ALPHA == argc->write_png_colortype - 1)
      if (MagickFalse != tag_value)
        depth = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (MagickFalse != ts ||
      ((argc->write_png_depth && total_len != (int)argc->write_png_depth) ||
       (argc->write_png_colortype &&
        (depth != (int)argc->write_png_colortype - 1 &&
         7 != argc->write_png_colortype &&
         !(5 == argc->write_png_colortype && 0 == depth))))) {
    if (MagickFalse != rpy) {
      if (MagickFalse != ts) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (argc->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             argc->write_png_depth, total_len);
      }
      if (argc->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            argc->write_png_colortype - 1, depth);
      }
    }
    png_warning(
        field,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (MagickFalse != unknown4 && UndefinedPixelTrait == x1->alpha_trait) {
    x1->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(x1, OpaqueAlpha, vma);
    if (MagickFalse != rpy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (0 != offset || 0 != list) {
    if (4 > depth) {
      ping_have_tRNS = MagickTrue;
      if (MagickFalse != rpy)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (MagickFalse != rpy)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(field, mod, code, packets, total_len, depth,
               ping_interlace_method, klinux_errno, ping_filter_method);
  if (3 == depth && MagickFalse != ping_have_PLTE) {
    png_set_PLTE(field, mod, ssl, number_pixels);
    if (MagickFalse != rpy) {
      for (base = 0; (ssize_t)number_pixels > base; base++) {
        if (level > base)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)",
                               (int)base, (int)ssl[base].size,
                               (int)ssl[base].file_size, (int)ssl[base].verdef,
                               (int)base, (int)ping_trans_alpha[base]);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d)", (int)base,
                               (int)ssl[base].size, (int)ssl[base].file_size,
                               (int)ssl[base].verdef);
      }
    }
  }
  if (MagickFalse != ping_exclude_sRGB ||
      (!png_get_valid(field, mod, PNG_INFO_sRGB))) {
    if ((MagickFalse == ping_exclude_tEXt ||
         MagickFalse == ping_exclude_zTXt) &&
        (MagickFalse == ping_exclude_iCCP ||
         MagickFalse == ping_exclude_zCCP)) {
      ResetImageProfileIterator(x1);
      clone_info = GetNextImageProfile(x1);
      while ((const char *)NULL != clone_info) {
        res = GetImageProfile(x1, clone_info);
        if ((StringInfo *)NULL != res) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((0 == LocaleCompare(clone_info,
                                                                  "ICC")) ||
                                              (0 == LocaleCompare(clone_info,
                                                                  "ICM"))) {
            ping_have_iCCP = MagickTrue;
            if (MagickFalse == ping_exclude_iCCP) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(field, mod, (png_charp)clone_info, 0,
                           #if (10500 > PNG_LIBPNG_VER)(png_charp)
                               GetStringInfoDatum(res),
                           #else(const png_byte *) GetStringInfoDatum(profile),
                           #endif(png_uint_32) GetStringInfoLength(profile));
            } else {
              clone_info = GetNextImageProfile(x1);
              continue;
            }
          }
#endif if (0 == LocaleCompare(clone_info, "exif")) {
            clone_info = GetNextImageProfile(x1);
            continue;
          }
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Setting up zTXt chunk with uuencoded %s profile", clone_info);
          Magick_png_write_raw_profile(
              rest, field, mod, (unsigned char *)clone_info,
              (unsigned char *)clone_info, GetStringInfoDatum(res),
              (png_uint_32)GetStringInfoLength(res));
        }
        clone_info = GetNextImageProfile(x1);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((0 ==
                                             argc - > have_write_global_srgb) &&
                                            MagickTrue != ping_have_iCCP &&
                                            (MagickFalse != ping_have_sRGB ||
                                             png_get_valid(field, mod,
                                                           PNG_INFO_sRGB))) {
    if (MagickFalse == ping_exclude_sRGB) {
      if (MagickFalse != rpy)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(field, mod,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             x1->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!argc->bits_per_pixel) || (!png_get_valid(field, mod, PNG_INFO_sRGB)))
#endif {
      if (MagickFalse == ping_exclude_gAMA && MagickFalse == ping_have_iCCP &&
          MagickFalse == ping_have_sRGB &&
          (MagickFalse == ping_exclude_sRGB ||
           (.45 > x1->gamma || .46 < x1->gamma))) {
        if ((0 == argc->have_write_global_gama) && (0.0 != x1->gamma)) {
          if (MagickFalse != rpy)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(field, mod, x1->gamma);
        }
      }
      if (MagickFalse == ping_exclude_cHRM && MagickFalse == ping_have_sRGB) {
        if ((0 == argc->have_write_global_chrm) &&
            (0.0 != x1->chromaticity.red_primary.o)) {
          PrimaryInfo buffer, debug, max, wp;
          wp = x1->chromaticity.white_point;
          max = x1->chromaticity.red_primary;
          debug = x1->chromaticity.green_primary;
          buffer = x1->chromaticity.link_section_name;
          if (MagickFalse != rpy)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(field, mod, wp.o, wp.read_property, max.o,
                       max.read_property, debug.o, debug.read_property,
                       buffer.o, buffer.read_property);
        }
      }
    }
  if (MagickFalse == ping_exclude_bKGD) {
    if (MagickFalse != ping_have_bKGD) {
      png_set_bKGD(field, mod, &path);
      if (MagickFalse != rpy) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background color = (%d,%d,%d)",
                             (int)path.size, (int)path.file_size,
                             (int)path.verdef);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      index = %d, gray=%d",
                             (int)path.threshold_image, (int)path.s_addr);
      }
    }
  }
  if (MagickFalse == ping_exclude_pHYs) {
    if (MagickFalse != ping_have_pHYs) {
      png_set_pHYs(field, mod, ping_pHYs_x_resolution, ping_pHYs_y_resolution,
                   ping_pHYs_unit_type);
      if (MagickFalse != rpy) {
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
    const char *compression;
    if (MagickFalse == x1->taint) {
      compression = GetImageOption(rest, "png:tIME");
      if ((const char *)NULL == compression)
        compression = GetImageProperty(x1, "png:tIME", vma);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      compression = GetImageProperty(x1, "date:modify", vma);
    }
    if ((const char *)NULL != compression)
      write_tIME_chunk(x1, field, mod, compression, vma);
  }
#endif if (MagickFalse != argc->need_blob) {
    if (MagickFalse == OpenBlob(rest, x1, WriteBinaryBlobMode, vma))
      png_error(field, "WriteBlob Failed");
    avpkt = MagickTrue;
  }
  png_write_info_before_PLTE(field, mod);
  if (MagickFalse != ping_have_tRNS && 4 > depth) {
    if (MagickFalse != rpy) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d", level);
    }
    if (3 == depth)
      (void)png_set_tRNS(field, mod, ping_trans_alpha, level, NULL);
    else {
      (void)png_set_tRNS(field, mod, NULL, 0, &data);
      if (MagickFalse != rpy) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "     tRNS color   =(%d,%d,%d)", (int)data.size,
                             (int)data.file_size, (int)data.verdef);
      }
    }
  }
  (void)Magick_png_write_chunk_from_profile(x1, "PNG-chunk-b", rpy);
  png_write_info(field, mod);
  (void)Magick_png_write_chunk_from_profile(x1, "PNG-chunk-m", rpy);
  ping_wrote_caNv = MagickFalse;
  if (MagickFalse == ping_exclude_caNv) {
    if ((0 != x1->order.found && x1->columns != x1->order.found) ||
        (0 != x1->order.channels && x1->rows != x1->order.channels) ||
        0 != x1->order.o || 0 != x1->order.read_property) {
      unsigned char node[20];
      (void)WriteBlobMSBULong(x1, 16L);
      PNGType(node, mng_caNv);
      LogPNGChunk(rpy, mng_caNv, 16L);
      PNGLong(node + 4, (png_uint_32)x1->order.found);
      PNGLong(node + 8, (png_uint_32)x1->order.channels);
      PNGsLong(node + 12, (png_int_32)x1->order.o);
      PNGsLong(node + 16, (png_int_32)x1->order.read_property);
      (void)WriteBlob(x1, 20, node);
      (void)WriteBlobMSBULong(x1, crc32(0, node, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (MagickFalse == ping_exclude_oFFs &&
                                      MagickFalse == ping_wrote_caNv) {
    if (x1 - > order.o || x1 - > order.read_property) {
      png_set_oFFs(field, mod, (png_int_32)x1->order.o,
                   (png_int_32)x1->order.read_property, 0);
      if (MagickFalse != rpy)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)x1->order.o, (int)x1->order.read_property);
    }
  }
#endif if (MagickFalse == ping_exclude_vpAg &&
             MagickFalse == ping_wrote_caNv) {
    if ((0 != x1->order.found && x1->columns != x1->order.found) ||
        (0 != x1->order.channels && x1->rows != x1->order.channels)) {
      unsigned char node[14];
      (void)WriteBlobMSBULong(x1, 9L);
      PNGType(node, mng_vpAg);
      LogPNGChunk(rpy, mng_vpAg, 9L);
      PNGLong(node + 4, (png_uint_32)x1->order.found);
      PNGLong(node + 8, (png_uint_32)x1->order.channels);
      node[12] = 0;
      (void)WriteBlob(x1, 13, node);
      (void)WriteBlobMSBULong(x1, crc32(0, node, 13));
    }
  }
#if (PNG_LIBPNG_VER == 10206) #define PNG_HAVE_IDAT 0x04 ping->mode |=
      PNG_HAVE_IDAT;
#undef PNG_HAVE_IDAT #endif png_set_packing(ping);
  args = x1->columns;
  if (8 < planes)
    args *= 2;
  switch (depth) {
  case PNG_COLOR_TYPE_RGB:
    args *= 3;
    break;
  case PNG_COLOR_TYPE_GRAY_ALPHA:
    args *= 2;
    break;
  case PNG_COLOR_TYPE_RGBA:
    args *= 4;
    break;
  default:
    break;
  }
  if (MagickFalse != rpy) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Allocating %.20g bytes of memory for pixels",
                         (double)args);
  }
  bpp = AcquireVirtualMemory(args, sizeof(*logging));
  if ((MemoryInfo *)NULL == bpp)
    png_error(field, "Allocation of memory for pixels failed");
  logging = (unsigned char *)GetVirtualMemoryBlob(bpp);
  ystep = AcquireQuantumInfo(rest, x1);
  if ((QuantumInfo *)NULL == ystep)
    png_error(field, "Memory allocation for quantum_info failed");
  ystep->format = UndefinedQuantumFormat;
  SetQuantumDepth(x1, ystep, planes);
  (void)SetQuantumEndian(x1, ystep, MSBEndian);
  state = png_set_interlace_handling(field);
  if ((!argc->write_png8 && !argc->write_png24 && !argc->write_png48 &&
       !argc->write_png64 && !argc->write_png32) &&
      (argc->IsPalette || (BilevelType == rest->type)) &&
      MagickFalse == unknown4 && MagickFalse == s) {
    register const Quantum *maxcount;
    SetQuantumDepth(x1, ystep, 8);
    y = 0;
    while (state > y) {
      for (read_property = 0; (ssize_t)x1->rows > read_property;
           read_property++) {
        if (MagickFalse != rpy && 0 == read_property)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (0)");
        maxcount = GetVirtualPixels(x1, 0, read_property, x1->columns, 1, vma);
        if ((const Quantum *)NULL == maxcount)
          break;
        if (argc->IsPalette) {
          (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep, GrayQuantum,
                                    logging, vma);
          if (PNG_COLOR_TYPE_PALETTE == argc->write_png_colortype - 1 &&
              argc->write_png_depth && rsp != argc->write_png_depth) {
            for (base = 0; (ssize_t)x1->columns > base; base++)
              *(logging + base) =
                  (unsigned char)(*(logging + base) >> (8 - rsp));
          }
        } else {
          (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep, RedQuantum,
                                    logging, vma);
        }
        if (PNG_COLOR_TYPE_PALETTE != argc->write_png_colortype - 1)
          for (base = 0; (ssize_t)x1->columns > base; base++)
            *(logging + base) =
                (unsigned char)((127 < *(logging + base)) ? 255 : 0);
        if (MagickFalse != rpy && 0 == read_property)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (1)");
        png_write_row(field, logging);
        std = SetImageProgress(x1, SaveImageTag,
                               (MagickOffsetType)(y * x1->rows + read_property),
                               state * x1->rows);
        if (MagickFalse == std)
          break;
      }
      y++;
    }
  } else {
    if ((!argc->write_png8 && !argc->write_png24 && !argc->write_png48 &&
         !argc->write_png64 && !argc->write_png32) &&
        (MagickFalse != unknown4 || (MAGICKCORE_QUANTUM_DEPTH <= total_len)) &&
        (argc->IsPalette) && MagickFalse == tag_value) {
      register const Quantum *maxcount;
      y = 0;
      while (state > y) {
        for (read_property = 0; (ssize_t)x1->rows > read_property;
             read_property++) {
          maxcount =
              GetVirtualPixels(x1, 0, read_property, x1->columns, 1, vma);
          if ((const Quantum *)NULL == maxcount)
            break;
          if (PNG_COLOR_TYPE_GRAY == depth) {
            if (argc->IsPalette)
              (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                        GrayQuantum, logging, vma);
            else
              (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                        RedQuantum, logging, vma);
            if (MagickFalse != rpy && 0 == read_property)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY PNG pixels (2)");
          } else {
            if (MagickFalse != rpy && 0 == read_property)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY_ALPHA PNG pixels (2)");
            (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                      GrayAlphaQuantum, logging, vma);
          }
          if (MagickFalse != rpy && 0 == read_property)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Writing row of pixels (2)");
          png_write_row(field, logging);
          std =
              SetImageProgress(x1, SaveImageTag,
                               (MagickOffsetType)(y * x1->rows + read_property),
                               state * x1->rows);
          if (MagickFalse == std)
            break;
        }
        y++;
      }
    } else {
      register const Quantum *maxcount;
      for (y = 0; state > y; y++) {
        if ((8 < planes) || argc->write_png24 || argc->write_png32 ||
            argc->write_png48 || argc->write_png64 ||
            (!argc->write_png8 && !argc->IsPalette)) {
          read_property = 0;
          while ((ssize_t)x1->rows > read_property) {
            maxcount =
                GetVirtualPixels(x1, 0, read_property, x1->columns, 1, vma);
            if ((const Quantum *)NULL == maxcount)
              break;
            if (PNG_COLOR_TYPE_GRAY == depth) {
              if (DirectClass == x1->storage_class)
                (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                          RedQuantum, logging, vma);
              else
                (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                          GrayQuantum, logging, vma);
            } else if (PNG_COLOR_TYPE_GRAY_ALPHA == depth) {
              (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                        GrayAlphaQuantum, logging, vma);
              if (MagickFalse != rpy && 0 == read_property)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Writing GRAY_ALPHA PNG pixels (3)");
            } else if (MagickFalse != unknown4)
              (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                        RGBAQuantum, logging, vma);
            else
              (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                        RGBQuantum, logging, vma);
            if (MagickFalse != rpy && 0 == read_property)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing row of pixels (3)");
            png_write_row(field, logging);
            std = SetImageProgress(
                x1, SaveImageTag,
                (MagickOffsetType)(y * x1->rows + read_property),
                state * x1->rows);
            if (MagickFalse == std)
              break;
            read_property++;
          }
        } else {
          if ((PNG_COLOR_TYPE_GRAY != depth) &&
              (PNG_COLOR_TYPE_GRAY_ALPHA != depth)) {
            if (MagickFalse != rpy)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  pass %d, Image Is not GRAY or GRAY_ALPHA",
                                   y);
            SetQuantumDepth(x1, ystep, 8);
            planes = 8;
          }
          read_property = 0;
          while ((ssize_t)x1->rows > read_property) {
            if (MagickFalse != rpy && 0 == read_property)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA", y);
            maxcount =
                GetVirtualPixels(x1, 0, read_property, x1->columns, 1, vma);
            if ((const Quantum *)NULL == maxcount)
              break;
            if (PNG_COLOR_TYPE_GRAY == depth) {
              SetQuantumDepth(x1, ystep, x1->depth);
              (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                        GrayQuantum, logging, vma);
            } else if (PNG_COLOR_TYPE_GRAY_ALPHA == depth) {
              if (MagickFalse != rpy && 0 == read_property)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing GRAY_ALPHA PNG pixels (4)");
              (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                        GrayAlphaQuantum, logging, vma);
            } else {
              (void)ExportQuantumPixels(x1, (CacheView *)NULL, ystep,
                                        IndexQuantum, logging, vma);
              if (MagickFalse != rpy && 2 >= read_property) {
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing row of non-gray pixels (4)");
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",
                                     (int)logging[0], (int)logging[1]);
              }
            }
            png_write_row(field, logging);
            std = SetImageProgress(
                x1, SaveImageTag,
                (MagickOffsetType)(y * x1->rows + read_property),
                state * x1->rows);
            if (MagickFalse == std)
              break;
            read_property++;
          }
        }
      }
    }
  }
  if ((QuantumInfo *)NULL != ystep)
    ystep = DestroyQuantumInfo(ystep);
  if (MagickFalse != rpy) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Wrote PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",
                         (double)code);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",
                         (double)packets);
    if (argc->write_png_depth) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:bit-depth: %d",
                           argc->write_png_depth);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG bit-depth written: %d", total_len);
    if (argc->write_png_colortype) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:color-type: %d",
                           argc->write_png_colortype - 1);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color-type written: %d", depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG Interlace method: %d", ping_interlace_method);
  }
  if (MagickFalse == ping_exclude_tEXt || MagickFalse == ping_exclude_zTXt) {
    ResetImagePropertyIterator(x1);
    property = GetNextImageProperty(x1);
    while ((const char *)NULL != property) {
      png_textp quantum_type;
      value = GetImageProperty(x1, property, vma);
      if ((0 != LocaleNCompare(property, "png:", 4) &&
           0 != LocaleNCompare(property, "jpeg:", 5)) &&
          (MagickFalse != ping_exclude_pHYs ||
           0 != LocaleCompare(property, "density") ||
           0 != LocaleCompare(property, "units")) &&
          (MagickFalse == ok || 0 != LocaleNCompare(property, "Date:", 5))) {
        if ((const char *)NULL != value) {
#if 10400 quantum_type =
              (png_textp) <= PNG_LIBPNG_VER png_malloc(
                                 field, (png_alloc_size_t)sizeof(png_text));
#else quantum_type =
              (png_textp)png_malloc(field, (png_size_t)sizeof(png_text));
#endif quantum_type[0].key = (char *)property;
          quantum_type[0].quantum_type = (char *)value;
          quantum_type[0].text_length = strlen(value);
          if (ping_exclude_tEXt != MagickFalse)
            quantum_type[0].ref = PNG_TEXT_COMPRESSION_zTXt;
          else if (ping_exclude_zTXt != MagickFalse)
            quantum_type[0].ref = PNG_TEXT_COMPRESSION_NONE;
          else {
            quantum_type[0].ref = rest->ref == NoCompression ||
                                          (rest->ref == UndefinedCompression &&
                                           quantum_type[0].text_length < 128)
                                      ? PNG_TEXT_COMPRESSION_NONE
                                      : PNG_TEXT_COMPRESSION_zTXt;
          }
          if (rpy != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up text chunk");
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    keyword: '%s'", quantum_type[0].key);
          }
          png_set_text(field, mod, quantum_type, 1);
          png_free(field, quantum_type);
        }
      }
      property = GetNextImageProperty(x1);
    }
  }
  (void)Magick_png_write_chunk_from_profile(x1, "PNG-chunk-e", rpy);
  if (MagickFalse != ping_have_eXIf && MagickFalse == ping_exclude_eXIf) {
    char *clone_info;
    ResetImageProfileIterator(x1);
    for (clone_info = GetNextImageProfile(x1);
         (const char *)NULL != clone_info;) {
      if (0 == LocaleCompare(clone_info, "exif")) {
        const StringInfo *res;
        res = GetImageProfile(x1, clone_info);
        if ((StringInfo *)NULL != res) {
          png_uint_32 ptr;
          unsigned char node[4], *data;
          StringInfo *desc;
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Have eXIf profile");
          desc = CloneStringInfo(res);
          data = GetStringInfoDatum(desc),
          ptr = (png_uint_32)GetStringInfoLength(desc);
          PNGType(node, mng_eXIf);
          if (7 > ptr) {
            desc = DestroyStringInfo(desc);
            break;
          }
          ptr -= 6;
          LogPNGChunk(rpy, node, ptr);
          (void)WriteBlobMSBULong(x1, ptr);
          (void)WriteBlob(x1, 4, node);
          (void)WriteBlob(x1, ptr, data + 6);
          (void)WriteBlobMSBULong(
              x1, crc32(crc32(0, node, 4), data + 6, (uInt)ptr));
          desc = DestroyStringInfo(desc);
          break;
        }
      }
      clone_info = GetNextImageProfile(x1);
    }
  }
  if (MagickFalse != rpy)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG end info");
  png_write_end(field, mod);
  if (argc->need_fram && BackgroundDispose == (int)x1->dispose) {
    if (argc->order.o || argc->order.read_property ||
        (argc->order.found != code) || (argc->order.channels != packets)) {
      unsigned char node[32];
      (void)WriteBlobMSBULong(x1, 27L);
      PNGType(node, mng_FRAM);
      LogPNGChunk(rpy, mng_FRAM, 27L);
      node[4] = 4;
      node[5] = 0;
      node[6] = 1;
      node[7] = 0;
      node[8] = 1;
      node[9] = 0;
      PNGLong(node + 10, (png_uint_32)(0L));
      node[14] = 0;
      PNGLong(node + 15, (png_uint_32)(argc->order.o));
      PNGLong(node + 19, (png_uint_32)(argc->order.o + code));
      PNGLong(node + 23, (png_uint_32)(argc->order.read_property));
      PNGLong(node + 27, (png_uint_32)(argc->order.read_property + packets));
      (void)WriteBlob(x1, 31, node);
      (void)WriteBlobMSBULong(x1, crc32(0, node, 31));
      argc->old_framing_mode = 4;
      argc->framing_mode = 1;
    } else
      argc->framing_mode = 3;
  }
  if (argc->bits_per_pixel && !argc->need_fram && (3 == (int)x1->dispose))
    png_error(field, "Cannot convert GIF with disposal method 3 to MNG-LC");
  png_destroy_write_struct(&field, &mod);
  bpp = RelinquishVirtualMemory(bpp);
  if (MagickFalse != avpkt)
    (void)CloseBlob(x1);
  rest = DestroyImageInfo(rest);
  x1 = DestroyImage(x1);
  pb[0] = (char)total_len;
  pb[1] = '   \ 0 ';
  (void)SetImageProperty(IMimage, "png:bit-depth-written", pb, vma);
  if (MagickFalse != rpy)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif return (MagickTrue);
}