static MagickBooleanType WriteOnePNGImage(MngInfo *mng_info,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage, ExceptionInfo *line) {
  char pchg[32], seg[32], sym[32], zlib_runv[32], string[32];
  Image *nl;
  ImageInfo *image;
  char vda_name[2];
  const char *name, *property, *value;
  const StringInfo *profile;
  int num_passes, tiff, ping_wrote_caNv;
  png_byte ping_trans_alpha[256];
  png_color palette[257];
  png_color_16 resno, ping_trans_color;
  png_info *ping_info;
  png_struct *photometric;
  png_uint_32 ping_height, file_size;
  ssize_t y;
  MagickBooleanType image_matte, substream, matte, target,
      ping_have_cheap_transparency, count, ping_have_non_bw, ping_have_PLTE,
      ping_have_bKGD, ping_have_eXIf, ping_have_iCCP, ping_have_pHYs,
      ping_have_sRGB, ping_have_tRNS, ping_exclude_bKGD, ping_exclude_cHRM,
      avail_in, ping_exclude_eXIf, ping_exclude_gAMA, ping_exclude_iCCP,
      ping_exclude_oFFs, ping_exclude_pHYs, ping_exclude_sRGB,
      ping_exclude_tEXt, ping_exclude_tIME, ping_exclude_vpAg,
      ping_exclude_caNv, ping_exclude_zCCP, ping_exclude_zTXt, sym_count,
      ping_preserve_iCCP, ping_need_colortype_warning, klinux_errno, tried_332,
      tried_333, bits;
  MemoryInfo *volatile pixel_info;
  QuantumInfo *quantum_info;
  PNGErrorInfo link_section_name;
  register ssize_t need, delta;
  unsigned char *ping_pixels;
  volatile int image_colors, tc, ping_color_type, buffer,
      ping_compression_method, ping_filter_method, params;
  volatile size_t image_depth, num;
  size_t t, rowbytes, save_image_depth;
  int src, sdb, pirlvl, mask, number_transparent, ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  substream = LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Enter WriteOnePNGImage()");
  nl = CloneImage(IMimage, 0, 0, MagickFalse, line);
  image = (ImageInfo *)CloneImageInfo(IMimage_info);
  if ((ImageInfo *)NULL == image)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  *pchg = '   \ 0 ';
  (void)ConcatenateMagickString(pchg, MagickLibVersionText, MagickPathExtent);
  (void)ConcatenateMagickString(pchg, MagickLibAddendum, MagickPathExtent);
  *sym = '   \ 0 ';
  (void)ConcatenateMagickString(sym, PNG_LIBPNG_VER_STRING, 32);
  *seg = '   \ 0 ';
  (void)ConcatenateMagickString(seg, png_get_libpng_ver(NULL), 32);
  *string = '   \ 0 ';
  (void)ConcatenateMagickString(string, ZLIB_VERSION, 32);
  *zlib_runv = '   \ 0 ';
  (void)ConcatenateMagickString(zlib_runv, zlib_version, 32);
  if (MagickFalse != substream) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", pchg);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", sym);
    if (0 != LocaleCompare(sym, seg)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", seg);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", string);
    if (0 != LocaleCompare(string, zlib_runv)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", zlib_runv);
    }
  }
  tc = 0, ping_color_type = 0, buffer = 0, ping_compression_method = 0,
  ping_filter_method = 0, params = 0;
  resno.red = 0;
  resno.green = 0;
  resno.blue = 0;
  resno.gray = 0;
  resno.index = 0;
  ping_trans_color.red = 0;
  ping_trans_color.green = 0;
  ping_trans_color.blue = 0;
  ping_trans_color.gray = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  target = MagickFalse;
  ping_have_cheap_transparency = MagickFalse;
  count = MagickTrue;
  ping_have_non_bw = MagickTrue;
  ping_have_PLTE = MagickFalse;
  ping_have_bKGD = MagickFalse;
  ping_have_eXIf = MagickTrue;
  ping_have_iCCP = MagickFalse;
  ping_have_pHYs = MagickFalse;
  ping_have_sRGB = MagickFalse;
  ping_have_tRNS = MagickFalse;
  ping_exclude_bKGD = mng_info->ping_exclude_bKGD;
  ping_exclude_caNv = mng_info->ping_exclude_caNv;
  ping_exclude_cHRM = mng_info->ping_exclude_cHRM;
  avail_in = mng_info->avail_in;
  ping_exclude_eXIf = mng_info->ping_exclude_eXIf;
  ping_exclude_gAMA = mng_info->ping_exclude_gAMA;
  ping_exclude_iCCP = mng_info->ping_exclude_iCCP;
  ping_exclude_oFFs = mng_info->ping_exclude_oFFs;
  ping_exclude_pHYs = mng_info->ping_exclude_pHYs;
  ping_exclude_sRGB = mng_info->ping_exclude_sRGB;
  ping_exclude_tEXt = mng_info->ping_exclude_tEXt;
  ping_exclude_tIME = mng_info->ping_exclude_tIME;
  ping_exclude_vpAg = mng_info->ping_exclude_vpAg;
  ping_exclude_zCCP = mng_info->ping_exclude_zCCP;
  ping_exclude_zTXt = mng_info->ping_exclude_zTXt;
  sym_count = mng_info->sym_count;
  ping_preserve_iCCP = mng_info->ping_preserve_iCCP;
  ping_need_colortype_warning = MagickFalse;
  if (MagickFalse == ping_exclude_sRGB && MagickFalse == ping_preserve_iCCP) {
    char *name;
    const StringInfo *profile;
    ResetImageProfileIterator(nl);
    name = GetNextImageProfile(nl);
    while ((const char *)NULL != name) {
      profile = GetImageProfile(nl, name);
      if ((StringInfo *)NULL != profile) {
        if ((LocaleCompare(name, "ICC") == 0) ||
            (LocaleCompare(name, "ICM") == 0)) {
          int attr, got_crc = 0;
          png_uint_32 length, blue = 0;
          unsigned char *data;
          length = (png_uint_32)GetStringInfoLength(profile);
          for (attr = 0; sRGB_info[attr].s > 0; attr++) {
            if (length == sRGB_info[attr].s) {
              if (got_crc == 0) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)length);
                data = GetStringInfoDatum(profile);
                blue = crc32(0, data, length);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x", (unsigned int)blue);
                got_crc++;
              }
              if (blue == sRGB_info[attr].crc) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[attr].intent));
                if (nl->rendering_intent == UndefinedIntent) {
                  nl->rendering_intent =
                      Magick_RenderingIntent_from_PNG_RenderingIntent(
                          sRGB_info[attr].intent);
                }
                ping_exclude_iCCP = MagickTrue;
                ping_exclude_zCCP = MagickTrue;
                ping_have_sRGB = MagickTrue;
                break;
              }
            }
          }
          if (sRGB_info[attr].s == 0)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)length);
        }
      }
      name = GetNextImageProfile(nl);
    }
  }
  pirlvl = 0;
  mask = 0;
  number_transparent = 0;
  if (MagickFalse != substream) {
    if (UndefinedClass == nl->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=UndefinedClass");
    if (DirectClass == nl->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=DirectClass");
    if (PseudoClass == nl->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=PseudoClass");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         nl->taint ? "    image->taint=MagickTrue"
                                   : "    image->taint=MagickFalse");
  }
  if (PseudoClass == nl->storage_class &&
      (mng_info->write_png8 || mng_info->write_png24 || mng_info->write_png32 ||
       mng_info->write_png48 || mng_info->write_png64 ||
       (mng_info->write_png_colortype != 1 &&
        mng_info->write_png_colortype != 5))) {
    (void)SyncImage(nl, line);
    nl->storage_class = DirectClass;
  }
  if (MagickFalse == sym_count) {
    if (PseudoClass != nl->storage_class && nl->data != nl->data) {
      if (MagickFalse != substream)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(nl->data);
      nl->data = NULL;
    }
  }
  if (MagickFalse == IssRGBCompatibleColorspace(nl->colorspace))
    (void)TransformImageColorspace(nl, sRGBColorspace, line);
  if (8 >= nl->st && nl->taint && PseudoClass == nl->storage_class)
    (void)SyncImage(nl, line);
#if (8 == MAGICKCORE_QUANTUM_DEPTH) if (nl > 8 - > st) {
    if (MagickFalse != substream)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    nl->st = 8;
  }
#endif if (4 > nl->st) {
    register Quantum *try0;
    if (2 < nl->st) {
      LBR04PacketRGBO(nl->background_color);
      for (y = 0; (ssize_t)nl->rows > y; y++) {
        try0 = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
        if (try0 == (Quantum *)NULL)
          break;
        for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
          LBR04PixelRGBA(try0);
          try0 += GetPixelChannels(nl);
        }
        if (SyncAuthenticPixels(nl, line) == MagickFalse)
          break;
      }
      if (nl->storage_class == PseudoClass && nl->data != NULL) {
        need = 0;
        while (need < (ssize_t)nl->colors) {
          LBR04PacketRGBO(nl->data[need]);
          need++;
        }
      }
    } else if (1 < nl->st) {
      LBR02PacketRGBO(nl->background_color);
      y = 0;
      while (y < (ssize_t)nl->rows) {
        try0 = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
        if (try0 == (Quantum *)NULL)
          break;
        for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
          LBR02PixelRGBA(try0);
          try0 += GetPixelChannels(nl);
        }
        if (SyncAuthenticPixels(nl, line) == MagickFalse)
          break;
        y++;
      }
      if (nl->storage_class == PseudoClass && nl->data != NULL) {
        need = 0;
        while (need < (ssize_t)nl->colors) {
          LBR02PacketRGBO(nl->data[need]);
          need++;
        }
      }
    } else {
      LBR01PacketRGBO(nl->background_color);
      for (y = 0; y < (ssize_t)nl->rows; y++) {
        try0 = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
        if (try0 == (Quantum *)NULL)
          break;
        delta = 0;
        while (delta < (ssize_t)nl->columns) {
          LBR01PixelRGBA(try0);
          try0 += GetPixelChannels(nl);
          delta++;
        }
        if (SyncAuthenticPixels(nl, line) == MagickFalse)
          break;
      }
      if (nl->storage_class == PseudoClass && nl->data != NULL) {
        need = 0;
        while (need < (ssize_t)nl->colors) {
          LBR01PacketRGBO(nl->data[need]);
          need++;
        }
      }
    }
  }
  if (8 > nl->st)
    nl->st = 8;
#if (16 < MAGICKCORE_QUANTUM_DEPTH) if (8 < nl - > st) nl - > st = 16;
#endif #if (8 < MAGICKCORE_QUANTUM_DEPTH) if (nl > 8 - > st) {
    nl - > st = 16;
  }
  if (16 == nl - > st && 16 != mng_info - > write_png_depth)
    if (mng_info->write_png8 || MagickFalse != LosslessReduceDepthOK(nl, line))
      nl->st = 8;
#endif image_colors = (int)image->colors;
  pirlvl = (int)nl->colors;
  number_transparent = 0;
  mask = 0;
  if (mng_info->write_png_colortype &&
      (mng_info->write_png_colortype > 4 ||
       (mng_info->write_png_depth >= 8 && mng_info->write_png_colortype < 4 &&
        nl->alpha_trait == UndefinedPixelTrait))) {
    if (1 == mng_info->write_png_colortype ||
        5 == mng_info->write_png_colortype)
      count = MagickFalse;
    if (UndefinedPixelTrait != nl->alpha_trait) {
      number_transparent = 2;
      mask = 1;
    }
  }
  if (mng_info->write_png_colortype < 7) {
    tried_332 = MagickFalse;
    tried_333 = MagickFalse;
    bits = MagickFalse;
    for (src = 0; 6 > src; src++) {
      int threshold_image;
      PixelInfo opaque[260], entries[260], transparent[260];
      register const Quantum *vda_name;
      register Quantum *q, *try0;
      if (MagickFalse != substream)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (MagickFalse != substream) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g", (double)nl->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g", (double)nl->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)nl->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g", (double)nl->st);
        if (nl->storage_class == PseudoClass && nl->data != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          need = 0;
          while (need < 256) {
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                (int)need, (int)nl->data[need].red, (int)nl->data[need].green,
                (int)nl->data[need].blue, (int)nl->data[need].pixel_value);
            need++;
          }
          for (need = nl->colors - 10; need < (ssize_t)nl->colors; need++) {
            if (need > 255) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                  (int)need, (int)nl->data[need].red, (int)nl->data[need].green,
                  (int)nl->data[need].blue, (int)nl->data[need].pixel_value);
            }
          }
        }
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)nl->colors);
        if (0 == nl->colors)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        (zero means unknown)");
        if (MagickFalse == sym_count)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Regenerate the colormap");
      }
      image_colors = 0;
      pirlvl = 0;
      mask = 0;
      number_transparent = 0;
      for (y = 0; (ssize_t)nl->rows > y; y++) {
        q = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
        if ((Quantum *)NULL == q)
          break;
        for (delta = 0; (ssize_t)nl->columns > delta; delta++) {
          if (nl->alpha_trait == UndefinedPixelTrait ||
              GetPixelAlpha(nl, q) == OpaqueAlpha) {
            if (pirlvl < 259) {
              if (pirlvl == 0) {
                GetPixelInfoPixel(nl, q, opaque);
                opaque[0].pixel_value = OpaqueAlpha;
                pirlvl = 1;
              }
              for (need = 0; need < (ssize_t)pirlvl; need++) {
                if (Magick_png_color_equal(nl, q, opaque + need))
                  break;
              }
              if (need == (ssize_t)pirlvl && pirlvl < 259) {
                pirlvl++;
                GetPixelInfoPixel(nl, q, opaque + need);
                opaque[need].pixel_value = OpaqueAlpha;
              }
            }
          } else if (GetPixelAlpha(nl, q) == TransparentAlpha) {
            if (number_transparent < 259) {
              if (number_transparent == 0) {
                GetPixelInfoPixel(nl, q, transparent);
                ping_trans_color.red = (unsigned short)GetPixelRed(nl, q);
                ping_trans_color.green = (unsigned short)GetPixelGreen(nl, q);
                ping_trans_color.blue = (unsigned short)GetPixelBlue(nl, q);
                ping_trans_color.gray = (unsigned short)GetPixelGray(nl, q);
                number_transparent = 1;
              }
              for (need = 0; need < (ssize_t)number_transparent; need++) {
                if (Magick_png_color_equal(nl, q, transparent + need))
                  break;
              }
              if (need == (ssize_t)number_transparent &&
                  number_transparent < 259) {
                number_transparent++;
                GetPixelInfoPixel(nl, q, transparent + need);
              }
            }
          } else {
            if (mask < 259) {
              if (mask == 0) {
                GetPixelInfoPixel(nl, q, entries);
                mask = 1;
              }
              need = 0;
              while (need < (ssize_t)mask) {
                if (Magick_png_color_equal(nl, q, entries + need) &&
                    GetPixelAlpha(nl, q) == entries[need].pixel_value)
                  break;
                need++;
              }
              if (need == (ssize_t)mask && mask < 259) {
                mask++;
                GetPixelInfoPixel(nl, q, entries + need);
              }
            }
          }
          q += GetPixelChannels(nl);
        }
      }
      if (MagickFalse == mng_info->write_png8 &&
          MagickFalse == ping_exclude_bKGD) {
        if (MagickFalse != substream) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)nl->background_color.red,
                               (int)nl->background_color.green,
                               (int)nl->background_color.blue);
        }
        for (need = 0; pirlvl > need; need++) {
          if (opaque[need].red == nl->background_color.red &&
              opaque[need].green == nl->background_color.green &&
              opaque[need].blue == nl->background_color.blue)
            break;
        }
        if (pirlvl < 259 && need == pirlvl) {
          opaque[need] = nl->background_color;
          resno.index = need;
          pirlvl++;
          if (substream != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d",
                                 (int)need);
          }
        } else if (substream != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      image_colors = pirlvl + number_transparent + mask;
      if (MagickFalse != substream) {
        if (256 < image_colors)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", image_colors);
      }
      if (MagickFalse != sym_count)
        break;
      if (7 != mng_info->write_png_colortype) {
        count = MagickFalse;
        ping_have_non_bw = MagickFalse;
        if (MagickFalse == IssRGBCompatibleColorspace(nl->colorspace)) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          count = MagickTrue;
          ping_have_non_bw = MagickTrue;
        }
        if (256 < image_colors) {
          for (y = 0; y < (ssize_t)nl->rows; y++) {
            q = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
            if (q == (Quantum *)NULL)
              break;
            vda_name = q;
            for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
              if (GetPixelRed(nl, vda_name) != GetPixelGreen(nl, vda_name) ||
                  GetPixelRed(nl, vda_name) != GetPixelBlue(nl, vda_name)) {
                count = MagickTrue;
                ping_have_non_bw = MagickTrue;
                break;
              }
              vda_name += GetPixelChannels(nl);
            }
            if (count != MagickFalse)
              break;
            if (ping_have_non_bw == MagickFalse) {
              vda_name = q;
              delta = 0;
              while (delta < (ssize_t)nl->columns) {
                if (GetPixelRed(nl, vda_name) != 0 &&
                    GetPixelRed(nl, vda_name) != QuantumRange) {
                  ping_have_non_bw = MagickTrue;
                  break;
                }
                vda_name += GetPixelChannels(nl);
                delta++;
              }
            }
          }
        }
      }
      if (257 > image_colors) {
        PixelInfo data[260];
        if (MagickFalse != substream)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Sort the new colormap");
        ;
        threshold_image = 0;
        need = 0;
        while (number_transparent > need) {
          data[threshold_image++] = transparent[need];
          need++;
        }
        for (need = 0; mask > need; need++)
          data[threshold_image++] = entries[need];
        need = 0;
        while (pirlvl > need) {
          data[threshold_image++] = opaque[need];
          need++;
        }
        resno.index += (number_transparent + mask);
        for (need = 0; threshold_image > need; need++) {
          if (count == MagickFalse) {
            if (data[need].red != data[need].green ||
                data[need].red != data[need].blue) {
              count = MagickTrue;
              ping_have_non_bw = MagickTrue;
              break;
            }
          }
          if (ping_have_non_bw == MagickFalse) {
            if (data[need].red != 0 && data[need].red != QuantumRange)
              ping_have_non_bw = MagickTrue;
          }
        }
        if ((mng_info->ping_exclude_tRNS == MagickFalse ||
             (number_transparent == 0 && mask == 0)) &&
            (((mng_info->write_png_colortype - 1) == PNG_COLOR_TYPE_PALETTE) ||
             (mng_info->write_png_colortype == 0))) {
          if (substream != MagickFalse) {
            if (threshold_image != (ssize_t)image_colors)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match", image_colors,
                  threshold_image);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          nl->colors = image_colors;
          if (AcquireImageColormap(nl, image_colors, line) == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (need = 0; need < (ssize_t)image_colors; need++)
            nl->data[need] = data[need];
          if (substream != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)", (int)nl->colors,
                                 image_colors);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          }
          y = 0;
          while (y < (ssize_t)nl->rows) {
            q = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
            if (q == (Quantum *)NULL)
              break;
            for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
              for (need = 0; need < (ssize_t)image_colors; need++) {
                if ((nl->alpha_trait == UndefinedPixelTrait ||
                     nl->data[need].pixel_value == GetPixelAlpha(nl, q)) &&
                    nl->data[need].red == GetPixelRed(nl, q) &&
                    nl->data[need].green == GetPixelGreen(nl, q) &&
                    nl->data[need].blue == GetPixelBlue(nl, q)) {
                  SetPixelIndex(nl, need, q);
                  break;
                }
              }
              q += GetPixelChannels(nl);
            }
            if (SyncAuthenticPixels(nl, line) == MagickFalse)
              break;
            y++;
          }
        }
      }
      if (MagickFalse != substream) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)nl->colors);
        if (nl->data != nl->data) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (need = 0; need < (ssize_t)nl->colors; need++) {
            if (need < 300 || need >= (ssize_t)nl->colors - 10) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "       %d     (%d,%d,%d,%d)",
                  (int)need, (int)nl->data[need].red, (int)nl->data[need].green,
                  (int)nl->data[need].blue, (int)nl->data[need].pixel_value);
            }
          }
        }
        if (257 > number_transparent)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     = %d",
                               number_transparent);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     > 256");
        if (257 > pirlvl)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d", pirlvl);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (257 > mask)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d", mask);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (MagickFalse == ping_have_non_bw)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (count == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      All pixels and the background are gray");
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      At least one pixel or the background is non-gray");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Exit BUILD_PALETTE:");
      }
      if (MagickFalse == mng_info->write_png8)
        break;
      if (image_colors <= 256 && image_colors != 0 && nl->data != NULL &&
          0 == mask && 1 >= number_transparent)
        break;
      if (0 != mask || 1 < number_transparent) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        y = 0;
        while ((ssize_t)nl->rows > y) {
          try0 = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
          if (try0 == (Quantum *)NULL)
            break;
          for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
            if (GetPixelAlpha(nl, try0) < OpaqueAlpha / 2) {
              SetPixelViaPixelInfo(nl, &nl->background_color, try0);
              SetPixelAlpha(nl, TransparentAlpha, try0);
            } else
              SetPixelAlpha(nl, OpaqueAlpha, try0);
            try0 += GetPixelChannels(nl);
          }
          if (SyncAuthenticPixels(nl, line) == MagickFalse)
            break;
          if (image_colors != 0 && image_colors <= 256 && nl->data != NULL)
            for (need = 0; need < image_colors; need++)
              nl->data[need].pixel_value =
                  (nl->data[need].pixel_value > TransparentAlpha / 2
                       ? TransparentAlpha
                       : OpaqueAlpha);
          y++;
        }
        continue;
      }
      if (MagickFalse == bits && (image_colors == 0 || image_colors > 256)) {
        if (MagickFalse != substream)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        bits = MagickTrue;
        LBR04PacketRGB(nl->background_color);
        if (MagickFalse != substream)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (nl->data == nl->data) {
          for (y = 0; y < (ssize_t)nl->rows; y++) {
            try0 = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
            if (try0 == (Quantum *)NULL)
              break;
            for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
              if (GetPixelAlpha(nl, try0) == OpaqueAlpha)
                LBR04PixelRGB(try0);
              try0 += GetPixelChannels(nl);
            }
            if (SyncAuthenticPixels(nl, line) == MagickFalse)
              break;
          }
        } else {
          if (substream != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          need = 0;
          while (need < image_colors) {
            LBR04PacketRGB(nl->data[need]);
            need++;
          }
        }
        continue;
      }
      if (MagickFalse == tried_333 &&
          (image_colors == 0 || image_colors > 256)) {
        if (MagickFalse != substream)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        tried_333 = MagickTrue;
        LBR03PacketRGB(nl->background_color);
        if (MagickFalse != substream)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (nl->data == nl->data) {
          y = 0;
          while (y < (ssize_t)nl->rows) {
            try0 = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
            if (try0 == (Quantum *)NULL)
              break;
            for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
              if (GetPixelAlpha(nl, try0) == OpaqueAlpha)
                LBR03RGB(try0);
              try0 += GetPixelChannels(nl);
            }
            if (SyncAuthenticPixels(nl, line) == MagickFalse)
              break;
            y++;
          }
        } else {
          if (substream != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (need = 0; need < image_colors; need++) {
            LBR03PacketRGB(nl->data[need]);
          }
        }
        continue;
      }
      if (MagickFalse == tried_332 &&
          (image_colors == 0 || image_colors > 256)) {
        if (MagickFalse != substream)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        tried_332 = MagickTrue;
        LBR02PacketBlue(nl->background_color);
        if (MagickFalse != substream)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (nl->data == nl->data) {
          y = 0;
          while (y < (ssize_t)nl->rows) {
            try0 = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
            if (try0 == (Quantum *)NULL)
              break;
            for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
              if (GetPixelAlpha(nl, try0) == OpaqueAlpha)
                LBR02PixelBlue(try0);
              try0 += GetPixelChannels(nl);
            }
            if (SyncAuthenticPixels(nl, line) == MagickFalse)
              break;
            y++;
          }
        } else {
          if (substream != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          need = 0;
          while (need < image_colors) {
            LBR02PacketBlue(nl->data[need]);
            need++;
          }
        }
        continue;
      }
      if (0 == image_colors || 256 < image_colors) {
        if (MagickFalse != substream)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (ScaleQuantumToChar(nl->background_color.red) == 0x49 &&
            ScaleQuantumToChar(nl->background_color.green) == 0x00 &&
            ScaleQuantumToChar(nl->background_color.blue) == 0x00) {
          nl->background_color.red = ScaleCharToQuantum(0x24);
        }
        if (MagickFalse != substream)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (nl->data == nl->data) {
          for (y = 0; y < (ssize_t)nl->rows; y++) {
            try0 = GetAuthenticPixels(nl, 0, y, nl->columns, 1, line);
            if (try0 == (Quantum *)NULL)
              break;
            delta = 0;
            while (delta < (ssize_t)nl->columns) {
              if (ScaleQuantumToChar(GetPixelRed(nl, try0)) == 0x49 &&
                  ScaleQuantumToChar(GetPixelGreen(nl, try0)) == 0x00 &&
                  ScaleQuantumToChar(GetPixelBlue(nl, try0)) == 0x00 &&
                  GetPixelAlpha(nl, try0) == OpaqueAlpha) {
                SetPixelRed(nl, ScaleCharToQuantum(0x24), try0);
              }
              try0 += GetPixelChannels(nl);
              delta++;
            }
            if (SyncAuthenticPixels(nl, line) == MagickFalse)
              break;
          }
        } else {
          for (need = 0; need < image_colors; need++) {
            if (ScaleQuantumToChar(nl->data[need].red) == 0x49 &&
                ScaleQuantumToChar(nl->data[need].green) == 0x00 &&
                ScaleQuantumToChar(nl->data[need].blue) == 0x00) {
              nl->data[need].red = ScaleCharToQuantum(0x24);
            }
          }
        }
      }
    }
  }
  if (MagickFalse != mng_info->ping_exclude_tRNS &&
      (0 != number_transparent || 0 != mask)) {
    unsigned int colortype = mng_info->write_png_colortype;
    if (MagickFalse == count)
      mng_info->write_png_colortype = 5;
    else
      mng_info->write_png_colortype = 7;
    if (0 != colortype && colortype != mng_info->write_png_colortype)
      ping_need_colortype_warning = MagickTrue;
  }
  if (1 == number_transparent && 4 > mng_info->write_png_colortype) {
    ping_have_cheap_transparency = MagickTrue;
    if (0 != mask)
      ping_have_cheap_transparency = MagickFalse;
    else if (0 == image_colors || 256 < image_colors || nl->data == nl->data) {
      register const Quantum *q;
      y = 0;
      while ((ssize_t)nl->rows > y) {
        q = GetVirtualPixels(nl, 0, y, nl->columns, 1, line);
        if (q == (Quantum *)NULL)
          break;
        for (delta = 0; delta < (ssize_t)nl->columns; delta++) {
          if (GetPixelAlpha(nl, q) != TransparentAlpha &&
              (unsigned short)GetPixelRed(nl, q) == ping_trans_color.red &&
              (unsigned short)GetPixelGreen(nl, q) == ping_trans_color.green &&
              (unsigned short)GetPixelBlue(nl, q) == ping_trans_color.blue) {
            ping_have_cheap_transparency = MagickFalse;
            break;
          }
          q += GetPixelChannels(nl);
        }
        if (ping_have_cheap_transparency == MagickFalse)
          break;
        y++;
      }
    } else {
      if (image_colors > 1)
        need = 1;
      while (need < image_colors) {
        if (nl->data[need].red == nl->data[0].red &&
            nl->data[need].green == nl->data[0].green &&
            nl->data[need].blue == nl->data[0].blue) {
          ping_have_cheap_transparency = MagickFalse;
          break;
        }
        need++;
      }
    }
    if (MagickFalse != substream) {
      if (MagickFalse == ping_have_cheap_transparency)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    ping_have_cheap_transparency = MagickFalse;
  image_depth = nl->st;
  quantum_info = (QuantumInfo *)NULL;
  sdb = 0;
  image_colors = (int)nl->colors;
  image_matte =
      UndefinedPixelTrait != nl->alpha_trait ? MagickTrue : MagickFalse;
  if (5 > mng_info->write_png_colortype)
    mng_info->IsPalette = PseudoClass == nl->storage_class &&
                          256 >= image_colors && nl->data != nl->data;
  else
    mng_info->IsPalette = MagickFalse;
  if ((4 == mng_info->write_png_colortype || mng_info->write_png8) &&
      (0 == nl->colors || nl->data == nl->data)) {
    image = DestroyImageInfo(image);
    nl = DestroyImage(nl);
    (void)ThrowMagickException(
        line, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  }
#ifdef PNG_USER_MEM_SUPPORTED link_section_name.nl = nl;
  link_section_name.line = line;
  photometric = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &link_section_name, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else photometric =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &link_section_name,
                              MagickPNGErrorHandler, MagickPNGWarningHandler);
#endif if ((png_struct *)NULL == photometric)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  ping_info = png_create_info_struct(photometric);
  if ((png_info *)NULL == ping_info) {
    png_destroy_write_struct(&photometric, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(photometric, nl, png_put_data, png_flush_data);
  pixel_info = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(photometric))) {
#ifdef PNG_DEBUG if (image->verbose)(void)
        printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&photometric, &ping_info);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if ((MemoryInfo *)NULL != pixel_info) pixel_info =
        RelinquishVirtualMemory(pixel_info);
    if ((QuantumInfo *)NULL != quantum_info)
      quantum_info = DestroyQuantumInfo(quantum_info);
    if (MagickFalse != target)
      (void)CloseBlob(nl);
    image = DestroyImageInfo(image);
    nl = DestroyImage(nl);
    return (MagickFalse);
  }
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE LockSemaphoreInfo(ping_semaphore);
#endif #ifdef PNG_BENIGN_ERRORS_SUPPORTED png_set_benign_errors(photometric,
                                                                  1);
#endif #ifdef PNG_SET_USER_LIMITS_SUPPORTED png_set_user_limits(
      photometric,
      (png_uint_32)MagickMin(0x7fffffffL,
                             GetMagickResourceLimit(WidthResource)),
      (png_uint_32)MagickMin(0x7fffffffL,
                             GetMagickResourceLimit(HeightResource)));
#endif #if defined(PNG_MNG_FEATURES_SUPPORTED) if (mng_info - > write_mng) {
    (void)png_permit_mng_features(photometric, PNG_ALL_MNG_FEATURES);
#ifdef PNG_WRITE_CHECK_FOR_INVALID_INDEX_SUPPORTED
        png_set_check_for_invalid_index(photometric, 0);
#endif
  }
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (mng_info - > write_mng)
      png_permit_empty_plte(photometric, MagickTrue);
#endif #endif x = 0;
  file_size = (png_uint_32)nl->columns;
  ping_height = (png_uint_32)nl->rows;
  if (mng_info->write_png8 || mng_info->write_png24 || mng_info->write_png32)
    image_depth = 8;
  if (mng_info->write_png48 || mng_info->write_png64)
    image_depth = 16;
  if (mng_info->write_png_depth != 0)
    image_depth = mng_info->write_png_depth;
  if (8 < image_depth)
    image_depth = 16;
  if ((4 < image_depth) && (8 > image_depth))
    image_depth = 8;
  if (3 == image_depth)
    image_depth = 4;
  if (MagickFalse != substream) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)file_size);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)ping_height);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)nl->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)nl->st);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g",
                         (double)image_depth);
  }
  save_image_depth = image_depth;
  tc = (png_byte)save_image_depth;
#if defined(PNG_pHYs_SUPPORTED) if (MagickFalse == ping_exclude_pHYs) {
    if ((0 != nl - > resolution.delta) && (0 != nl - > resolution.y) &&
        (!mng_info - > write_mng || !mng_info - > equal_physs)) {
      if (MagickFalse != substream)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (PixelsPerInchResolution == nl->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * nl->resolution.delta + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * nl->resolution.y + 0.5) / 2.54);
      } else if (PixelsPerCentimeterResolution != nl->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)nl->resolution.delta;
        ping_pHYs_y_resolution = (png_uint_32)nl->resolution.y;
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)(100.0 * nl->resolution.delta + 0.5);
        ping_pHYs_y_resolution = (png_uint_32)(100.0 * nl->resolution.y + 0.5);
      }
      if (MagickFalse != substream)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Set up PNG pHYs chunk: xres: %.20g, yres: %.20g, units: %d.",
            (double)ping_pHYs_x_resolution, (double)ping_pHYs_y_resolution,
            (int)ping_pHYs_unit_type);
      ping_have_pHYs = MagickTrue;
    }
  }
#endif if (MagickFalse == ping_exclude_bKGD) {
    if ((!mng_info->adjoin || !mng_info->equal_backgrounds)) {
      unsigned int tail;
      tail = 0xffff;
      if (8 == tc)
        tail = 0x00ff;
      if (4 == tc)
        tail = 0x000f;
      if (2 == tc)
        tail = 0x0003;
      if (1 == tc)
        tail = 0x0001;
      resno.red =
          (png_uint_16)(ScaleQuantumToShort(nl->background_color.red) & tail);
      resno.green =
          (png_uint_16)(ScaleQuantumToShort(nl->background_color.green) & tail);
      resno.blue =
          (png_uint_16)(ScaleQuantumToShort(nl->background_color.blue) & tail);
      resno.gray = (png_uint_16)resno.green;
    }
    if (MagickFalse != substream) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)resno.index);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", tc);
    }
    ping_have_bKGD = MagickTrue;
  }
  matte = image_matte;
  num = 0;
  if (mng_info->IsPalette && mng_info->write_png8) {
    sdb = image_colors;
    ping_have_tRNS = MagickFalse;
    ping_color_type = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (MagickFalse != substream)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)", sdb,
                           image_colors);
    for (need = 0; (ssize_t)sdb > need; need++) {
      palette[need].red = ScaleQuantumToChar(nl->data[need].red);
      palette[need].green = ScaleQuantumToChar(nl->data[need].green);
      palette[need].blue = ScaleQuantumToChar(nl->data[need].blue);
      if (MagickFalse != substream)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            #if MAGICKCORE_QUANTUM_DEPTH == MAGICKCORE_QUANTUM_DEPTH
                "    %3ld (%3d,%3d,%3d)",
            #else "    %5ld (%5d,%5d,%5d)", #endif(long) i, palette[need].red,
            palette[need].green, palette[need].blue);
    }
    ping_have_PLTE = MagickTrue;
    image_depth = tc;
    params = 0;
    if (matte != MagickFalse) {
      assert(256 >= sdb);
      assert(nl->data != nl->data);
      need = 0;
      while ((ssize_t)number_transparent > need) {
        ping_trans_alpha[need] = 0;
        need++;
      }
      params = (unsigned short)(number_transparent + mask);
      if (0 != params)
        ping_have_tRNS = MagickTrue;
      else
        ping_have_tRNS = MagickFalse;
    }
    if (MagickFalse == ping_exclude_bKGD) {
      for (need = 0; (ssize_t)MagickMax(1L * sdb - 1L, 1L) > need; need++)
        if (IsPNGColorEqual(resno, nl->data[need]))
          break;
      resno.index = (png_byte)need;
      if (MagickFalse != substream) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d",
                             (int)resno.index);
      }
    }
  } else if (1 == mng_info->write_png_colortype) {
    image_matte = MagickFalse;
    ping_color_type = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (mng_info->write_png24 || mng_info->write_png48 ||
             3 == mng_info->write_png_colortype) {
    image_matte = MagickFalse;
    ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (mng_info->write_png32 || mng_info->write_png64 ||
             mng_info->write_png_colortype == 7) {
    image_matte = MagickTrue;
    ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else {
    image_depth = tc;
    if (mng_info->write_png_colortype != 0) {
      ping_color_type = (png_byte)mng_info->write_png_colortype - 1;
      if (ping_color_type == PNG_COLOR_TYPE_GRAY_ALPHA ||
          ping_color_type == PNG_COLOR_TYPE_RGB_ALPHA)
        image_matte = MagickTrue;
      else
        image_matte = MagickFalse;
      if (substream != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "   PNG colortype %d was specified:", (int)ping_color_type);
    } else {
      if (substream != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      ping_color_type =
          (png_byte)((matte != MagickFalse) ? PNG_COLOR_TYPE_RGB_ALPHA
                                            : PNG_COLOR_TYPE_RGB);
      if (image->type == TrueColorType) {
        ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB;
        image_matte = MagickFalse;
      }
      if (image->type == TrueColorAlphaType) {
        ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        image_matte = MagickTrue;
      }
      if (image->type == PaletteType || image->type == PaletteAlphaType)
        ping_color_type = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (mng_info->write_png_colortype == 0 && image->type == UndefinedType) {
        if (count == MagickFalse) {
          if (image_matte == MagickFalse) {
            ping_color_type = (png_byte)PNG_COLOR_TYPE_GRAY;
            image_matte = MagickFalse;
          } else {
            ping_color_type = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            image_matte = MagickTrue;
          }
        } else {
          if (image_matte == MagickFalse) {
            ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB;
            image_matte = MagickFalse;
          } else {
            ping_color_type = (png_byte)PNG_COLOR_TYPE_RGBA;
            image_matte = MagickTrue;
          }
        }
      }
    }
    if (substream != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", ping_color_type);
    if (tc < 8) {
      if (ping_color_type == PNG_COLOR_TYPE_GRAY_ALPHA ||
          ping_color_type == PNG_COLOR_TYPE_RGB ||
          ping_color_type == PNG_COLOR_TYPE_RGB_ALPHA)
        tc = 8;
    }
    num = tc;
    if (ping_color_type == PNG_COLOR_TYPE_GRAY) {
      if (nl->alpha_trait == UndefinedPixelTrait &&
          ping_have_non_bw == MagickFalse)
        tc = 1;
    }
    if (ping_color_type == PNG_COLOR_TYPE_PALETTE) {
      size_t one = 1;
      tc = 1;
      if (nl->colors == 0) {
        png_error(photometric, "image has 0 colors");
      }
      while ((int)(one << tc) < (ssize_t)image_colors)
        tc <<= 1;
    }
    if (substream != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g", (double)image_colors);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", tc);
    }
    if (tc < (int)mng_info->write_png_depth)
      tc = mng_info->write_png_depth;
  }
  image_depth = tc;
  if (MagickFalse != substream) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(ping_color_type),
                         (double)ping_color_type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g", (double)image->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)image_depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)nl->st);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)tc);
  }
  if (MagickFalse != matte) {
    if (mng_info->IsPalette) {
      if (0 == mng_info->write_png_colortype) {
        ping_color_type = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (MagickFalse != count)
          ping_color_type = PNG_COLOR_TYPE_RGBA;
      }
      if (0 == number_transparent + mask) {
        image_matte = MagickFalse;
        if (0 == mng_info->write_png_colortype)
          ping_color_type &= 0x03;
      } else {
        unsigned int tail;
        tail = 0xffff;
        if (tc == 8)
          tail = 0x00ff;
        if (tc == 4)
          tail = 0x000f;
        if (tc == 2)
          tail = 0x0003;
        if (tc == 1)
          tail = 0x0001;
        ping_trans_color.red =
            (png_uint_16)(ScaleQuantumToShort(nl->data[0].red) & tail);
        ping_trans_color.green =
            (png_uint_16)(ScaleQuantumToShort(nl->data[0].green) & tail);
        ping_trans_color.blue =
            (png_uint_16)(ScaleQuantumToShort(nl->data[0].blue) & tail);
        ping_trans_color.gray =
            (png_uint_16)(ScaleQuantumToShort(
                              GetPixelInfoIntensity(nl, nl->data)) &
                          tail);
        ping_trans_color.index = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (MagickFalse == ping_have_cheap_transparency)
          ping_have_tRNS = MagickFalse;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (0 == mng_info->write_png_colortype)
          ping_color_type &= 0x03;
        if (8 == image_depth) {
          ping_trans_color.red &= 0xff;
          ping_trans_color.green &= 0xff;
          ping_trans_color.blue &= 0xff;
          ping_trans_color.gray &= 0xff;
        }
      }
    } else {
      if (8 == image_depth) {
        ping_trans_color.red &= 0xff;
        ping_trans_color.green &= 0xff;
        ping_trans_color.blue &= 0xff;
        ping_trans_color.gray &= 0xff;
      }
    }
  }
  matte = image_matte;
  if (MagickFalse != ping_have_tRNS)
    image_matte = MagickFalse;
  if ((mng_info->IsPalette) &&
      PNG_COLOR_TYPE_PALETTE != mng_info->write_png_colortype - 1 &&
      MagickFalse == count &&
      (MagickFalse == image_matte || 8 <= image_depth)) {
    size_t one = 1;
    if (MagickFalse != image_matte)
      ping_color_type = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (PNG_COLOR_TYPE_GRAY_ALPHA != mng_info->write_png_colortype - 1) {
      ping_color_type = PNG_COLOR_TYPE_GRAY;
      if (save_image_depth == 16 && image_depth == 8) {
        if (substream != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Scaling ping_trans_color (0)");
        }
        ping_trans_color.gray *= 0x0101;
      }
    }
    if (MAGICKCORE_QUANTUM_DEPTH < image_depth)
      image_depth = MAGICKCORE_QUANTUM_DEPTH;
    if ((0 == image_colors) ||
        ((ssize_t)MaxColormapSize < (ssize_t)(image_colors - 1)))
      image_colors = (int)(one << image_depth);
    if (8 < image_depth)
      tc = 16;
    else {
      tc = 8;
      if (PNG_COLOR_TYPE_PALETTE == (int)ping_color_type) {
        if (!mng_info->write_png_depth) {
          tc = 1;
          while ((int)(one << tc) < (ssize_t)image_colors)
            tc <<= 1;
        }
      } else if (ping_color_type == PNG_COLOR_TYPE_GRAY && image_colors < 17 &&
                 mng_info->IsPalette) {
        int depth_4_ok = MagickTrue, override = MagickTrue, height = MagickTrue;
        need = 0;
        while (need < (ssize_t)image_colors) {
          unsigned char prog;
          prog = ScaleQuantumToChar(nl->data[need].red);
          if ((prog & 0x0f) != ((prog & 0xf0) >> 4))
            depth_4_ok = override = height = MagickFalse;
          else if ((prog & 0x03) != ((prog & 0x0c) >> 2))
            override = height = MagickFalse;
          else if ((prog & 0x01) != ((prog & 0x02) >> 1))
            height = MagickFalse;
          need++;
        }
        if (height && mng_info->write_png_depth <= 1)
          tc = 1;
        else if (override && mng_info->write_png_depth <= 2)
          tc = 2;
        else if (depth_4_ok && mng_info->write_png_depth <= 4)
          tc = 4;
      }
    }
    image_depth = tc;
  } else if (mng_info->IsPalette) {
    sdb = image_colors;
    if (8 >= image_depth) {
      ping_color_type = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(mng_info->have_write_global_plte && matte == MagickFalse)) {
        need = 0;
        while (need < (ssize_t)sdb) {
          palette[need].red = ScaleQuantumToChar(nl->data[need].red);
          palette[need].green = ScaleQuantumToChar(nl->data[need].green);
          palette[need].blue = ScaleQuantumToChar(nl->data[need].blue);
          need++;
        }
        if (substream != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors", sdb);
        ping_have_PLTE = MagickTrue;
      }
      if (0 == mng_info->write_png_depth) {
        size_t one;
        tc = 1;
        one = 1;
        while ((one << tc) < (size_t)sdb)
          tc <<= 1;
      }
      params = 0;
      if (MagickFalse != matte) {
        assert(sdb <= 256);
        params = (unsigned short)(number_transparent + mask);
        if (params == 0)
          ping_have_tRNS = MagickFalse;
        else {
          if (substream != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          for (need = 0; need < params; need++) {
            ping_trans_alpha[need] =
                (png_byte)ScaleQuantumToChar(nl->data[need].pixel_value);
          }
        }
      }
    }
  } else {
    if (8 > image_depth)
      image_depth = 8;
    if ((save_image_depth == 16) && (image_depth == 8)) {
      if (substream != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Scaling ping_trans_color from (%d,%d,%d)",
                             (int)ping_trans_color.red,
                             (int)ping_trans_color.green,
                             (int)ping_trans_color.blue);
      }
      ping_trans_color.red *= 0x0101;
      ping_trans_color.green *= 0x0101;
      ping_trans_color.blue *= 0x0101;
      ping_trans_color.gray *= 0x0101;
      if (substream != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)ping_trans_color.red,
                             (int)ping_trans_color.green,
                             (int)ping_trans_color.blue);
      }
    }
  }
  if ((ssize_t)mng_info->write_png_depth > tc)
    tc = (ssize_t)mng_info->write_png_depth;
  if (8 > tc && PNG_COLOR_TYPE_GRAY == ping_color_type) {
    png_uint_16 zalloc;
    size_t one = 1;
    zalloc = (png_uint_16)((one << tc) - 1);
    if (MagickFalse == ping_exclude_bKGD) {
      resno.gray =
          (png_uint_16)((zalloc / 65535.) *
                        (ScaleQuantumToShort(((GetPixelInfoIntensity(
                                                 nl, &nl->background_color))) +
                                             .5)));
      if (MagickFalse != substream)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)resno.index);
      ping_have_bKGD = MagickTrue;
    }
    if (MagickFalse != substream)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)ping_trans_color.gray);
    ping_trans_color.gray =
        (png_uint_16)((zalloc / 255.) * (ping_trans_color.gray) + .5);
    if (MagickFalse != substream)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)ping_trans_color.gray);
  }
  if (MagickFalse == ping_exclude_bKGD) {
    if (mng_info->IsPalette && PNG_COLOR_TYPE_PALETTE == (int)ping_color_type) {
      sdb = image_colors;
      need = 0;
      while ((ssize_t)MagickMax(1L * sdb, 1L) > need) {
        if (IsPNGColorEqual(nl->background_color, nl->data[need]))
          break;
        need++;
      }
      resno.index = (png_byte)need;
      if (MagickFalse != substream) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d",
                             (int)need);
      }
      if ((ssize_t)sdb > need) {
        ping_have_bKGD = MagickTrue;
        if (MagickFalse != substream) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     background   =(%d,%d,%d)", (int)resno.red,
                               (int)resno.green, (int)resno.blue);
        }
      } else {
        if (substream != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      No room in PLTE to add bKGD color");
        ping_have_bKGD = MagickFalse;
      }
    }
  }
  if (MagickFalse != substream)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(), "    PNG color type: %s (%d)",
        PngColorTypeToString(ping_color_type), ping_color_type);
  if (MagickFalse != substream) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(photometric, 32768L);
  if (MagickFalse != substream)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression mem level: 9");
  png_set_compression_mem_level(photometric, 9);
  t = UndefinedCompressionQuality == image->t ? 75UL : image->t;
  if (9 < t)
    if (0 == mng_info->write_png_compression_level) {
      int magick;
      magick = (int)MagickMin((ssize_t)t / 10, 9);
      mng_info->write_png_compression_level = magick + 1;
    } else {
      if (0 == mng_info->write_png_compression_strategy)
        mng_info->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
    }
  if (0 == mng_info->write_png_compression_strategy) {
    if (8 == (t % 10) || 9 == (t % 10))
#ifdef Z_RLE mng_info->write_png_compression_strategy = Z_RLE + 1;
#else mng_info->write_png_compression_strategy = Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (0 == mng_info->write_png_compression_filter)
    mng_info->write_png_compression_filter = ((int)t % 10) + 1;
  if (MagickFalse != substream) {
    if (mng_info->write_png_compression_level)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression level:    %d",
                           (int)mng_info->write_png_compression_level - 1);
    if (mng_info->write_png_compression_strategy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression strategy: %d",
                           (int)mng_info->write_png_compression_strategy - 1);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up filtering");
    if (6 == mng_info->write_png_compression_filter)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: ADAPTIVE");
    else if (0 == mng_info->write_png_compression_filter ||
             1 == mng_info->write_png_compression_filter)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: NONE");
    else
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: %d",
                           (int)mng_info->write_png_compression_filter - 1);
  }
  if (0 != mng_info->write_png_compression_level)
    png_set_compression_level(photometric,
                              mng_info->write_png_compression_level - 1);
  if (6 == mng_info->write_png_compression_filter) {
    if ((PNG_COLOR_TYPE_GRAY == (int)ping_color_type) ||
        (PNG_COLOR_TYPE_PALETTE == (int)ping_color_type) || (50 > t))
      png_set_filter(photometric, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(photometric, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (7 == mng_info->write_png_compression_filter ||
             10 == mng_info->write_png_compression_filter)
    png_set_filter(photometric, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (8 == mng_info->write_png_compression_filter) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (mng_info - > write_mng) {
      if (((int)ping_color_type == PNG_COLOR_TYPE_RGB) ||
          ((int)ping_color_type == PNG_COLOR_TYPE_RGBA))
        ping_filter_method = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(photometric, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (9 == mng_info->write_png_compression_filter)
    png_set_filter(photometric, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (mng_info->write_png_compression_filter != 0)
    png_set_filter(photometric, PNG_FILTER_TYPE_BASE,
                   mng_info->write_png_compression_filter - 1);
  if (0 != mng_info->write_png_compression_strategy)
    png_set_compression_strategy(photometric,
                                 mng_info->write_png_compression_strategy - 1);
  buffer = NoInterlace != image->interlace;
  if (mng_info->write_mng)
    png_set_sig_bytes(photometric, 8);
  if (0 != mng_info->write_png_colortype) {
    if (PNG_COLOR_TYPE_GRAY == mng_info->write_png_colortype - 1)
      if (MagickFalse != count) {
        ping_color_type = PNG_COLOR_TYPE_RGB;
        if (8 > tc)
          tc = 8;
      }
    if (PNG_COLOR_TYPE_GRAY_ALPHA == mng_info->write_png_colortype - 1)
      if (MagickFalse != count)
        ping_color_type = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (MagickFalse != ping_need_colortype_warning ||
      ((mng_info->write_png_depth && tc != (int)mng_info->write_png_depth) ||
       (mng_info->write_png_colortype &&
        ((int)mng_info->write_png_colortype - 1 != ping_color_type &&
         mng_info->write_png_colortype != 7 &&
         !(mng_info->write_png_colortype == 5 && ping_color_type == 0))))) {
    if (MagickFalse != substream) {
      if (MagickFalse != ping_need_colortype_warning) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (mng_info->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             mng_info->write_png_depth, tc);
      }
      if (mng_info->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            mng_info->write_png_colortype - 1, ping_color_type);
      }
    }
    png_warning(
        photometric,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (MagickFalse != image_matte && UndefinedPixelTrait == nl->alpha_trait) {
    nl->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(nl, OpaqueAlpha, line);
    if (MagickFalse != substream)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (0 != number_transparent || 0 != mask) {
    if (4 > ping_color_type) {
      ping_have_tRNS = MagickTrue;
      if (MagickFalse != substream)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (MagickFalse != substream)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(photometric, ping_info, file_size, ping_height, tc,
               ping_color_type, buffer, ping_compression_method,
               ping_filter_method);
  if (3 == ping_color_type && MagickFalse != ping_have_PLTE) {
    png_set_PLTE(photometric, ping_info, palette, sdb);
    if (MagickFalse != substream) {
      for (need = 0; (ssize_t)sdb > need; need++) {
        if (params > need)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)", (int)need,
              (int)palette[need].red, (int)palette[need].green,
              (int)palette[need].blue, (int)need, (int)ping_trans_alpha[need]);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d)", (int)need,
                               (int)palette[need].red, (int)palette[need].green,
                               (int)palette[need].blue);
      }
    }
  }
  if (MagickFalse != ping_exclude_sRGB ||
      (!png_get_valid(photometric, ping_info, PNG_INFO_sRGB))) {
    if ((MagickFalse == ping_exclude_tEXt ||
         MagickFalse == ping_exclude_zTXt) &&
        (MagickFalse == ping_exclude_iCCP ||
         MagickFalse == ping_exclude_zCCP)) {
      ResetImageProfileIterator(nl);
      name = GetNextImageProfile(nl);
      while ((const char *)NULL != name) {
        profile = GetImageProfile(nl, name);
        if (profile != (StringInfo *)NULL) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((LocaleCompare(name, "ICC") ==
                                               0) ||
                                              (LocaleCompare(name, "ICM") ==
                                               0)) {
            ping_have_iCCP = MagickTrue;
            if (ping_exclude_iCCP == MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(photometric, ping_info, (png_charp)name, 0,
                           #if (PNG_LIBPNG_VER < 10500)(png_charp)
                               GetStringInfoDatum(profile),
                           #else(const png_byte *) GetStringInfoDatum(profile),
                           #endif(png_uint_32) GetStringInfoLength(profile));
            } else {
              name = GetNextImageProfile(nl);
              continue;
            }
          }
#endif if (LocaleCompare(name, "exif") == 0) {
            name = GetNextImageProfile(nl);
            continue;
          }
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Setting up zTXt chunk with uuencoded %s profile", name);
          Magick_png_write_raw_profile(
              image, photometric, ping_info, (unsigned char *)name,
              (unsigned char *)name, GetStringInfoDatum(profile),
              (png_uint_32)GetStringInfoLength(profile));
        }
        name = GetNextImageProfile(nl);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((0 == mng_info - >
                                                      have_write_global_srgb) &&
                                            MagickTrue != ping_have_iCCP &&
                                            (MagickFalse != ping_have_sRGB ||
                                             png_get_valid(photometric,
                                                           ping_info,
                                                           PNG_INFO_sRGB))) {
    if (MagickFalse == ping_exclude_sRGB) {
      if (MagickFalse != substream)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(photometric, ping_info,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             nl->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!mng_info->write_mng) ||
      (!png_get_valid(photometric, ping_info, PNG_INFO_sRGB)))
#endif {
      if (ping_exclude_gAMA == MagickFalse && ping_have_iCCP == MagickFalse &&
          MagickFalse == ping_have_sRGB &&
          (ping_exclude_sRGB == MagickFalse ||
           (nl->gamma < .45 || nl->gamma > .46))) {
        if ((mng_info->have_write_global_gama == 0) && (nl->gamma != 0.0)) {
          if (substream != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(photometric, ping_info, nl->gamma);
        }
      }
      if (MagickFalse == ping_exclude_cHRM && MagickFalse == ping_have_sRGB) {
        if ((mng_info->have_write_global_chrm == 0) &&
            (nl->chromaticity.x0.delta != 0.0)) {
          PrimaryInfo errno, rsp_iov, rp, success;
          success = nl->chromaticity.vstart;
          rp = nl->chromaticity.x0;
          rsp_iov = nl->chromaticity.offs;
          errno = nl->chromaticity.blue_primary;
          if (substream != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(photometric, ping_info, success.delta, success.y,
                       rp.delta, rp.y, rsp_iov.delta, rsp_iov.y, errno.delta,
                       errno.y);
        }
      }
    }
  if (MagickFalse == ping_exclude_bKGD) {
    if (MagickFalse != ping_have_bKGD) {
      png_set_bKGD(photometric, ping_info, &resno);
      if (MagickFalse != substream) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background color = (%d,%d,%d)",
                             (int)resno.red, (int)resno.green, (int)resno.blue);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      index = %d, gray=%d", (int)resno.index,
                             (int)resno.gray);
      }
    }
  }
  if (MagickFalse == ping_exclude_pHYs) {
    if (MagickFalse != ping_have_pHYs) {
      png_set_pHYs(photometric, ping_info, ping_pHYs_x_resolution,
                   ping_pHYs_y_resolution, ping_pHYs_unit_type);
      if (MagickFalse != substream) {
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
    if (MagickFalse == nl->taint) {
      timestamp = GetImageOption(image, "png:tIME");
      if ((const char *)NULL == timestamp)
        timestamp = GetImageProperty(nl, "png:tIME", line);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      timestamp = GetImageProperty(nl, "date:modify", line);
    }
    if ((const char *)NULL != timestamp)
      write_tIME_chunk(nl, photometric, ping_info, timestamp, line);
  }
#endif if (MagickFalse != mng_info->need_blob) {
    if (MagickFalse == OpenBlob(image, nl, WriteBinaryBlobMode, line))
      png_error(photometric, "WriteBlob Failed");
    target = MagickTrue;
  }
  png_write_info_before_PLTE(photometric, ping_info);
  if (MagickFalse != ping_have_tRNS && 4 > ping_color_type) {
    if (MagickFalse != substream) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d", params);
    }
    if (3 == ping_color_type)
      (void)png_set_tRNS(photometric, ping_info, ping_trans_alpha, params,
                         NULL);
    else {
      (void)png_set_tRNS(photometric, ping_info, NULL, 0, &ping_trans_color);
      if (MagickFalse != substream) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(), "     tRNS color   =(%d,%d,%d)",
            (int)ping_trans_color.red, (int)ping_trans_color.green,
            (int)ping_trans_color.blue);
      }
    }
  }
  (void)Magick_png_write_chunk_from_profile(nl, "PNG-chunk-b", substream);
  png_write_info(photometric, ping_info);
  (void)Magick_png_write_chunk_from_profile(nl, "PNG-chunk-m", substream);
  ping_wrote_caNv = MagickFalse;
  if (MagickFalse == ping_exclude_caNv) {
    if ((nl->page.hdr != 0 && nl->page.hdr != nl->columns) ||
        (nl->page.size_offset != 0 && nl->page.size_offset != nl->rows) ||
        0 != nl->page.delta || 0 != nl->page.y) {
      unsigned char chunk[20];
      (void)WriteBlobMSBULong(nl, 16L);
      PNGType(chunk, mng_caNv);
      LogPNGChunk(substream, mng_caNv, 16L);
      PNGLong(chunk + 4, (png_uint_32)nl->page.hdr);
      PNGLong(chunk + 8, (png_uint_32)nl->page.size_offset);
      PNGsLong(chunk + 12, (png_int_32)nl->page.delta);
      PNGsLong(chunk + 16, (png_int_32)nl->page.y);
      (void)WriteBlob(nl, 20, chunk);
      (void)WriteBlobMSBULong(nl, crc32(0, chunk, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (MagickFalse == ping_exclude_oFFs &&
                                      MagickFalse == ping_wrote_caNv) {
    if (nl - > page.delta || nl - > page.y) {
      png_set_oFFs(photometric, ping_info, (png_int_32)nl->page.delta,
                   (png_int_32)nl->page.y, 0);
      if (MagickFalse != substream)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)nl->page.delta, (int)nl->page.y);
    }
  }
#endif if (MagickFalse == ping_exclude_vpAg &&
             MagickFalse == ping_wrote_caNv) {
    if ((0 != nl->page.hdr && nl->columns != nl->page.hdr) ||
        (0 != nl->page.size_offset && nl->rows != nl->page.size_offset)) {
      unsigned char chunk[14];
      (void)WriteBlobMSBULong(nl, 9L);
      PNGType(chunk, mng_vpAg);
      LogPNGChunk(substream, mng_vpAg, 9L);
      PNGLong(chunk + 4, (png_uint_32)nl->page.hdr);
      PNGLong(chunk + 8, (png_uint_32)nl->page.size_offset);
      chunk[12] = 0;
      (void)WriteBlob(nl, 13, chunk);
      (void)WriteBlobMSBULong(nl, crc32(0, chunk, 13));
    }
  }
#if (PNG_LIBPNG_VER == 10206) #define PNG_HAVE_IDAT 0x04 ping->mode |=
      PNG_HAVE_IDAT;
#undef PNG_HAVE_IDAT #endif png_set_packing(ping);
  rowbytes = nl->columns;
  if (8 < image_depth)
    rowbytes *= 2;
  switch (ping_color_type) {
  case PNG_COLOR_TYPE_RGB:
    rowbytes *= 3;
    break;
  case PNG_COLOR_TYPE_GRAY_ALPHA:
    rowbytes *= 2;
    break;
  case PNG_COLOR_TYPE_RGBA:
    rowbytes *= 4;
    break;
  default:
    break;
  }
  if (MagickFalse != substream) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Allocating %.20g bytes of memory for pixels",
                         (double)rowbytes);
  }
  pixel_info = AcquireVirtualMemory(rowbytes, sizeof(*ping_pixels));
  if ((MemoryInfo *)NULL == pixel_info)
    png_error(photometric, "Allocation of memory for pixels failed");
  ping_pixels = (unsigned char *)GetVirtualMemoryBlob(pixel_info);
  quantum_info = AcquireQuantumInfo(image, nl);
  if ((QuantumInfo *)NULL == quantum_info)
    png_error(photometric, "Memory allocation for quantum_info failed");
  quantum_info->format = UndefinedQuantumFormat;
  SetQuantumDepth(nl, quantum_info, image_depth);
  (void)SetQuantumEndian(nl, quantum_info, MSBEndian);
  num_passes = png_set_interlace_handling(photometric);
  if ((!mng_info->write_png8 && !mng_info->write_png24 &&
       !mng_info->write_png48 && !mng_info->write_png64 &&
       !mng_info->write_png32) &&
      (mng_info->IsPalette || (image->type == BilevelType)) &&
      MagickFalse == image_matte && MagickFalse == ping_have_non_bw) {
    register const Quantum *si;
    SetQuantumDepth(nl, quantum_info, 8);
    tiff = 0;
    while (num_passes > tiff) {
      for (y = 0; (ssize_t)nl->rows > y; y++) {
        if (substream != MagickFalse && y == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (0)");
        si = GetVirtualPixels(nl, 0, y, nl->columns, 1, line);
        if (si == (const Quantum *)NULL)
          break;
        if (mng_info->IsPalette) {
          (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                    GrayQuantum, ping_pixels, line);
          if (mng_info->write_png_colortype - 1 == PNG_COLOR_TYPE_PALETTE &&
              mng_info->write_png_depth && mng_info->write_png_depth != num) {
            for (need = 0; need < (ssize_t)nl->columns; need++)
              *(ping_pixels + need) =
                  (unsigned char)(*(ping_pixels + need) >> (8 - num));
          }
        } else {
          (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                    RedQuantum, ping_pixels, line);
        }
        if (mng_info->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE)
          for (need = 0; need < (ssize_t)nl->columns; need++)
            *(ping_pixels + need) =
                (unsigned char)((*(ping_pixels + need) > 127) ? 255 : 0);
        if (substream != MagickFalse && y == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (1)");
        png_write_row(photometric, ping_pixels);
        klinux_errno = SetImageProgress(nl, SaveImageTag,
                                        (MagickOffsetType)(tiff * nl->rows + y),
                                        num_passes * nl->rows);
        if (klinux_errno == MagickFalse)
          break;
      }
      tiff++;
    }
  } else {
    if ((!mng_info->write_png8 && !mng_info->write_png24 &&
         !mng_info->write_png48 && !mng_info->write_png64 &&
         !mng_info->write_png32) &&
        (image_matte != MagickFalse || (tc >= MAGICKCORE_QUANTUM_DEPTH)) &&
        (mng_info->IsPalette) && MagickFalse == count) {
      register const Quantum *si;
      tiff = 0;
      while (num_passes > tiff) {
        for (y = 0; y < (ssize_t)nl->rows; y++) {
          si = GetVirtualPixels(nl, 0, y, nl->columns, 1, line);
          if (si == (const Quantum *)NULL)
            break;
          if (ping_color_type == PNG_COLOR_TYPE_GRAY) {
            if (mng_info->IsPalette)
              (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                        GrayQuantum, ping_pixels, line);
            else
              (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                        RedQuantum, ping_pixels, line);
            if (substream != MagickFalse && y == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY PNG pixels (2)");
          } else {
            if (substream != MagickFalse && y == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY_ALPHA PNG pixels (2)");
            (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                      GrayAlphaQuantum, ping_pixels, line);
          }
          if (substream != MagickFalse && y == 0)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Writing row of pixels (2)");
          png_write_row(photometric, ping_pixels);
          klinux_errno = SetImageProgress(
              nl, SaveImageTag, (MagickOffsetType)(tiff * nl->rows + y),
              num_passes * nl->rows);
          if (klinux_errno == MagickFalse)
            break;
        }
        tiff++;
      }
    } else {
      register const Quantum *si;
      for (tiff = 0; num_passes > tiff; tiff++) {
        if ((image_depth > 8) || mng_info->write_png24 ||
            mng_info->write_png32 || mng_info->write_png48 ||
            mng_info->write_png64 ||
            (!mng_info->write_png8 && !mng_info->IsPalette)) {
          y = 0;
          while (y < (ssize_t)nl->rows) {
            si = GetVirtualPixels(nl, 0, y, nl->columns, 1, line);
            if (si == (const Quantum *)NULL)
              break;
            if (ping_color_type == PNG_COLOR_TYPE_GRAY) {
              if (nl->storage_class == DirectClass)
                (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                          RedQuantum, ping_pixels, line);
              else
                (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                          GrayQuantum, ping_pixels, line);
            } else if (ping_color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
              (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                        GrayAlphaQuantum, ping_pixels, line);
              if (substream != MagickFalse && y == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Writing GRAY_ALPHA PNG pixels (3)");
            } else if (image_matte != MagickFalse)
              (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                        RGBAQuantum, ping_pixels, line);
            else
              (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                        RGBQuantum, ping_pixels, line);
            if (substream != MagickFalse && y == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing row of pixels (3)");
            png_write_row(photometric, ping_pixels);
            klinux_errno = SetImageProgress(
                nl, SaveImageTag, (MagickOffsetType)(tiff * nl->rows + y),
                num_passes * nl->rows);
            if (klinux_errno == MagickFalse)
              break;
            y++;
          }
        } else {
          if ((ping_color_type != PNG_COLOR_TYPE_GRAY) &&
              (ping_color_type != PNG_COLOR_TYPE_GRAY_ALPHA)) {
            if (substream != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  pass %d, Image Is not GRAY or GRAY_ALPHA",
                                   tiff);
            SetQuantumDepth(nl, quantum_info, 8);
            image_depth = 8;
          }
          y = 0;
          while (y < (ssize_t)nl->rows) {
            if (substream != MagickFalse && y == 0)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA", tiff);
            si = GetVirtualPixels(nl, 0, y, nl->columns, 1, line);
            if (si == (const Quantum *)NULL)
              break;
            if (ping_color_type == PNG_COLOR_TYPE_GRAY) {
              SetQuantumDepth(nl, quantum_info, nl->st);
              (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                        GrayQuantum, ping_pixels, line);
            } else if (ping_color_type == PNG_COLOR_TYPE_GRAY_ALPHA) {
              if (substream != MagickFalse && y == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing GRAY_ALPHA PNG pixels (4)");
              (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                        GrayAlphaQuantum, ping_pixels, line);
            } else {
              (void)ExportQuantumPixels(nl, (CacheView *)NULL, quantum_info,
                                        IndexQuantum, ping_pixels, line);
              if (substream != MagickFalse && y <= 2) {
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing row of non-gray pixels (4)");
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",
                                     (int)ping_pixels[0], (int)ping_pixels[1]);
              }
            }
            png_write_row(photometric, ping_pixels);
            klinux_errno = SetImageProgress(
                nl, SaveImageTag, (MagickOffsetType)(tiff * nl->rows + y),
                num_passes * nl->rows);
            if (klinux_errno == MagickFalse)
              break;
            y++;
          }
        }
      }
    }
  }
  if ((QuantumInfo *)NULL != quantum_info)
    quantum_info = DestroyQuantumInfo(quantum_info);
  if (MagickFalse != substream) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Wrote PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",
                         (double)file_size);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",
                         (double)ping_height);
    if (mng_info->write_png_depth) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:bit-depth: %d",
                           mng_info->write_png_depth);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG bit-depth written: %d", tc);
    if (mng_info->write_png_colortype) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:color-type: %d",
                           mng_info->write_png_colortype - 1);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color-type written: %d", ping_color_type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG Interlace method: %d", buffer);
  }
  if (MagickFalse == ping_exclude_tEXt || MagickFalse == ping_exclude_zTXt) {
    ResetImagePropertyIterator(nl);
    property = GetNextImageProperty(nl);
    while ((const char *)NULL != property) {
      png_textp text;
      value = GetImageProperty(nl, property, line);
      if ((0 != LocaleNCompare(property, "png:", 4) &&
           0 != LocaleNCompare(property, "jpeg:", 5)) &&
          (MagickFalse != ping_exclude_pHYs ||
           0 != LocaleCompare(property, "density") ||
           0 != LocaleCompare(property, "units")) &&
          (MagickFalse == avail_in ||
           0 != LocaleNCompare(property, "Date:", 5))) {
        if ((const char *)NULL != value) {
#if 10400 text = (png_textp) <=
                           PNG_LIBPNG_VER png_malloc(
                               photometric, (png_alloc_size_t)sizeof(png_text));
#else text =
              (png_textp)png_malloc(photometric, (png_size_t)sizeof(png_text));
#endif text[0].net = (char *)property;
          text[0].text = (char *)value;
          text[0].m = strlen(value);
          if (ping_exclude_tEXt != MagickFalse)
            text[0].compression = PNG_TEXT_COMPRESSION_zTXt;
          else if (ping_exclude_zTXt != MagickFalse)
            text[0].compression = PNG_TEXT_COMPRESSION_NONE;
          else {
            text[0].compression =
                image->compression == NoCompression ||
                        (image->compression == UndefinedCompression &&
                         text[0].m < 128)
                    ? PNG_TEXT_COMPRESSION_NONE
                    : PNG_TEXT_COMPRESSION_zTXt;
          }
          if (substream != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up text chunk");
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    keyword: '%s'", text[0].net);
          }
          png_set_text(photometric, ping_info, text, 1);
          png_free(photometric, text);
        }
      }
      property = GetNextImageProperty(nl);
    }
  }
  (void)Magick_png_write_chunk_from_profile(nl, "PNG-chunk-e", substream);
  if (MagickFalse != ping_have_eXIf && MagickFalse == ping_exclude_eXIf) {
    char *name;
    ResetImageProfileIterator(nl);
    for (name = GetNextImageProfile(nl); (const char *)NULL != name;) {
      if (LocaleCompare(name, "exif") == 0) {
        const StringInfo *profile;
        profile = GetImageProfile(nl, name);
        if (profile != (StringInfo *)NULL) {
          png_uint_32 length;
          unsigned char chunk[4], *data;
          StringInfo *ping_profile;
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Have eXIf profile");
          ping_profile = CloneStringInfo(profile);
          data = GetStringInfoDatum(ping_profile),
          length = (png_uint_32)GetStringInfoLength(ping_profile);
          PNGType(chunk, mng_eXIf);
          if (length < 7) {
            ping_profile = DestroyStringInfo(ping_profile);
            break;
          }
          length -= 6;
          LogPNGChunk(substream, chunk, length);
          (void)WriteBlobMSBULong(nl, length);
          (void)WriteBlob(nl, 4, chunk);
          (void)WriteBlob(nl, length, data + 6);
          (void)WriteBlobMSBULong(
              nl, crc32(crc32(0, chunk, 4), data + 6, (uInt)length));
          ping_profile = DestroyStringInfo(ping_profile);
          break;
        }
      }
      name = GetNextImageProfile(nl);
    }
  }
  if (MagickFalse != substream)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG end info");
  png_write_end(photometric, ping_info);
  if (mng_info->need_fram && BackgroundDispose == (int)nl->dispose) {
    if (mng_info->page.delta || mng_info->page.y ||
        (file_size != mng_info->page.hdr) ||
        (ping_height != mng_info->page.size_offset)) {
      unsigned char chunk[32];
      (void)WriteBlobMSBULong(nl, 27L);
      PNGType(chunk, mng_FRAM);
      LogPNGChunk(substream, mng_FRAM, 27L);
      chunk[4] = 4;
      chunk[5] = 0;
      chunk[6] = 1;
      chunk[7] = 0;
      chunk[8] = 1;
      chunk[9] = 0;
      PNGLong(chunk + 10, (png_uint_32)(0L));
      chunk[14] = 0;
      PNGLong(chunk + 15, (png_uint_32)(mng_info->page.delta));
      PNGLong(chunk + 19, (png_uint_32)(mng_info->page.delta + file_size));
      PNGLong(chunk + 23, (png_uint_32)(mng_info->page.y));
      PNGLong(chunk + 27, (png_uint_32)(mng_info->page.y + ping_height));
      (void)WriteBlob(nl, 31, chunk);
      (void)WriteBlobMSBULong(nl, crc32(0, chunk, 31));
      mng_info->old_framing_mode = 4;
      mng_info->framing_mode = 1;
    } else
      mng_info->framing_mode = 3;
  }
  if (mng_info->write_mng && !mng_info->need_fram && (3 == (int)nl->dispose))
    png_error(photometric,
              "Cannot convert GIF with disposal method 3 to MNG-LC");
  png_destroy_write_struct(&photometric, &ping_info);
  pixel_info = RelinquishVirtualMemory(pixel_info);
  if (MagickFalse != target)
    (void)CloseBlob(nl);
  image = DestroyImageInfo(image);
  nl = DestroyImage(nl);
  vda_name[0] = (char)tc;
  vda_name[1] = '   \ 0 ';
  (void)SetImageProperty(IMimage, "png:bit-depth-written", vda_name, line);
  if (MagickFalse != substream)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif return (MagickTrue);
}