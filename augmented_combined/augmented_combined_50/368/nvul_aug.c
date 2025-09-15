static MagickBooleanType WriteOnePNGImage(MngInfo *priv,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage,
                                          ExceptionInfo *value) {
  char bytes[32], ldblk[32], libpng_vers[32], [32], self[32];
  Image *image;
  ImageInfo *image_info;
  char rq_iov[2];
  const char *name, *property, *unknown4;
  const StringInfo *profile;
  int pair, position, ping_wrote_caNv;
  png_byte ping_trans_alpha[256];
  png_color palette[257];
  png_color_16 ping_background, ping_trans_color;
  png_info *try0;
  png_struct *resp_buftype;
  png_uint_32 channels, ping_width;
  ssize_t byte;
  MagickBooleanType image_matte, magick, matte, mng_info, magic, sample_size,
      ping_have_non_bw, ping_have_PLTE, ping_have_bKGD, ping_have_eXIf,
      ping_have_iCCP, ping_have_pHYs, ping_have_sRGB, ping_have_tRNS,
      ping_exclude_bKGD, ping_exclude_cHRM, bpp, ping_exclude_eXIf,
      ping_exclude_gAMA, ping_exclude_iCCP, ping_exclude_oFFs,
      ping_exclude_pHYs, ping_exclude_sRGB, ping_exclude_tEXt,
      ping_exclude_tIME, ping_exclude_vpAg, ping_exclude_caNv,
      ping_exclude_zCCP, ping_exclude_zTXt, ping_preserve_colormap,
      ping_preserve_iCCP, opacity, status, tried_332, z, anal;
  MemoryInfo *volatile sg;
  QuantumInfo *quantum_info;
  PNGErrorInfo sz;
  register ssize_t tv_sec, result;
  unsigned char *swap;
  volatile int image_colors, ping_bit_depth, blue_primary, logging, tid, t2,
      ping_num_trans;
  volatile size_t chunk, old_bit_depth;
  size_t uint32_t, rowbytes, save_image_depth;
  int j, ops, rest, addr, fmt, ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  magick = LogMagickEvent(CoderEvent, GetMagickModule(),
                          "  Enter WriteOnePNGImage()");
  image = CloneImage(IMimage, 0, 0, MagickFalse, value);
  if ((Image *)NULL == image)
    return (MagickFalse);
  image_info = (ImageInfo *)CloneImageInfo(IMimage_info);
  if ((ImageInfo *)NULL == image_info)
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  *bytes = '   \ 0 ';
  (void)ConcatenateMagickString(bytes, MagickLibVersionText, MagickPathExtent);
  (void)ConcatenateMagickString(bytes, MagickLibAddendum, MagickPathExtent);
  *libpng_vers = '   \ 0 ';
  (void)ConcatenateMagickString(libpng_vers, PNG_LIBPNG_VER_STRING, 32);
  *ldblk = '   \ 0 ';
  (void)ConcatenateMagickString(ldblk, png_get_libpng_ver(NULL), 32);
  *self = '   \ 0 ';
  (void)ConcatenateMagickString(self, ZLIB_VERSION, 32);
  * = '   \ 0 ';
  (void)ConcatenateMagickString(, zlib_version, 32);
  if (MagickFalse != magick) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", bytes);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", libpng_vers);
    if (0 != LocaleCompare(libpng_vers, ldblk)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", ldblk);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", self);
    if (0 != LocaleCompare(self, )) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", );
    }
  }
  ping_bit_depth = 0, blue_primary = 0, logging = 0, tid = 0, t2 = 0,
  ping_num_trans = 0;
  ping_background.endian = 0;
  ping_background.green = 0;
  ping_background.blue = 0;
  ping_background.gray = 0;
  ping_background.index = 0;
  ping_trans_color.endian = 0;
  ping_trans_color.green = 0;
  ping_trans_color.blue = 0;
  ping_trans_color.gray = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  mng_info = MagickFalse;
  magic = MagickFalse;
  sample_size = MagickTrue;
  ping_have_non_bw = MagickTrue;
  ping_have_PLTE = MagickFalse;
  ping_have_bKGD = MagickFalse;
  ping_have_eXIf = MagickTrue;
  ping_have_iCCP = MagickFalse;
  ping_have_pHYs = MagickFalse;
  ping_have_sRGB = MagickFalse;
  ping_have_tRNS = MagickFalse;
  ping_exclude_bKGD = priv->ping_exclude_bKGD;
  ping_exclude_caNv = priv->ping_exclude_caNv;
  ping_exclude_cHRM = priv->ping_exclude_cHRM;
  bpp = priv->bpp;
  ping_exclude_eXIf = priv->ping_exclude_eXIf;
  ping_exclude_gAMA = priv->ping_exclude_gAMA;
  ping_exclude_iCCP = priv->ping_exclude_iCCP;
  ping_exclude_oFFs = priv->ping_exclude_oFFs;
  ping_exclude_pHYs = priv->ping_exclude_pHYs;
  ping_exclude_sRGB = priv->ping_exclude_sRGB;
  ping_exclude_tEXt = priv->ping_exclude_tEXt;
  ping_exclude_tIME = priv->ping_exclude_tIME;
  ping_exclude_vpAg = priv->ping_exclude_vpAg;
  ping_exclude_zCCP = priv->ping_exclude_zCCP;
  ping_exclude_zTXt = priv->ping_exclude_zTXt;
  ping_preserve_colormap = priv->ping_preserve_colormap;
  ping_preserve_iCCP = priv->ping_preserve_iCCP;
  opacity = MagickFalse;
  if (MagickFalse == ping_exclude_sRGB && MagickFalse == ping_preserve_iCCP) {
    char *name;
    const StringInfo *profile;
    ResetImageProfileIterator(image);
    for (name = GetNextImageProfile(image); (const char *)NULL != name;) {
      profile = GetImageProfile(image, name);
      if ((StringInfo *)NULL != profile) {
        if ((LocaleCompare(name, "ICC") == 0) ||
            (LocaleCompare(name, "ICM") == 0)) {
          int icheck, rec = 0;
          png_uint_32 index, profile_crc = 0;
          unsigned char *data;
          index = (png_uint_32)GetStringInfoLength(profile);
          icheck = 0;
          while (sRGB_info[icheck].order > 0) {
            if (index == sRGB_info[icheck].order) {
              if (rec == 0) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)index);
                data = GetStringInfoDatum(profile);
                profile_crc = crc32(0, data, index);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x",
                                     (unsigned int)profile_crc);
                rec++;
              }
              if (profile_crc == sRGB_info[icheck].count) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[icheck].intent));
                if (image->rendering_intent == UndefinedIntent) {
                  image->rendering_intent =
                      Magick_RenderingIntent_from_PNG_RenderingIntent(
                          sRGB_info[icheck].intent);
                }
                ping_exclude_iCCP = MagickTrue;
                ping_exclude_zCCP = MagickTrue;
                ping_have_sRGB = MagickTrue;
                break;
              }
            }
            icheck++;
          }
          if (sRGB_info[icheck].order == 0)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)index);
        }
      }
      name = GetNextImageProfile(image);
    }
  }
  rest = 0;
  addr = 0;
  fmt = 0;
  if (MagickFalse != magick) {
    if (UndefinedClass == image->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=UndefinedClass");
    if (DirectClass == image->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=DirectClass");
    if (PseudoClass == image->storage_class)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=PseudoClass");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         image->taint ? "    image->taint=MagickTrue"
                                      : "    image->taint=MagickFalse");
  }
  if (PseudoClass == image->storage_class &&
      (priv->write_png8 || priv->write_png24 || priv->write_png32 ||
       priv->write_png48 || priv->write_png64 ||
       (priv->write_png_colortype != 1 && priv->write_png_colortype != 5))) {
    (void)SyncImage(image, value);
    image->storage_class = DirectClass;
  }
  if (MagickFalse == ping_preserve_colormap) {
    if (PseudoClass != image->storage_class && image->packet != image->packet) {
      if (MagickFalse != magick)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(image->packet);
      image->packet = NULL;
    }
  }
  if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
    (void)TransformImageColorspace(image, sRGBColorspace, value);
  if (8 >= image->in && image->taint && PseudoClass == image->storage_class)
    (void)SyncImage(image, value);
#if (8 == MAGICKCORE_QUANTUM_DEPTH) if (image > 8 - > in) {
    if (MagickFalse != magick)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    image->in = 8;
  }
#endif if (4 > image->in) {
    register Quantum *r;
    if (2 < image->in) {
      LBR04PacketRGBO(image->background_color);
      byte = 0;
      while ((ssize_t)image->rows > byte) {
        r = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
        if (r == (Quantum *)NULL)
          break;
        for (result = 0; result < (ssize_t)image->columns; result++) {
          LBR04PixelRGBA(r);
          r += GetPixelChannels(image);
        }
        if (SyncAuthenticPixels(image, value) == MagickFalse)
          break;
        byte++;
      }
      if (image->storage_class == PseudoClass && image->packet != NULL) {
        for (tv_sec = 0; tv_sec < (ssize_t)image->colors; tv_sec++) {
          LBR04PacketRGBO(image->packet[tv_sec]);
        }
      }
    } else if (1 < image->in) {
      LBR02PacketRGBO(image->background_color);
      for (byte = 0; byte < (ssize_t)image->rows; byte++) {
        r = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
        if (r == (Quantum *)NULL)
          break;
        result = 0;
        while (result < (ssize_t)image->columns) {
          LBR02PixelRGBA(r);
          r += GetPixelChannels(image);
          result++;
        }
        if (SyncAuthenticPixels(image, value) == MagickFalse)
          break;
      }
      if (image->storage_class == PseudoClass && image->packet != NULL) {
        for (tv_sec = 0; tv_sec < (ssize_t)image->colors; tv_sec++) {
          LBR02PacketRGBO(image->packet[tv_sec]);
        }
      }
    } else {
      LBR01PacketRGBO(image->background_color);
      byte = 0;
      while (byte < (ssize_t)image->rows) {
        r = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
        if (r == (Quantum *)NULL)
          break;
        for (result = 0; result < (ssize_t)image->columns; result++) {
          LBR01PixelRGBA(r);
          r += GetPixelChannels(image);
        }
        if (SyncAuthenticPixels(image, value) == MagickFalse)
          break;
        byte++;
      }
      if (image->storage_class == PseudoClass && image->packet != NULL) {
        for (tv_sec = 0; tv_sec < (ssize_t)image->colors; tv_sec++) {
          LBR01PacketRGBO(image->packet[tv_sec]);
        }
      }
    }
  }
  if (8 > image->in)
    image->in = 8;
#if (16 < MAGICKCORE_QUANTUM_DEPTH) if (8 < image - > in) image - > in = 16;
#endif #if (8 < MAGICKCORE_QUANTUM_DEPTH) if (image > 8 - > in) {
    image - > in = 16;
  }
  if (16 == image - > in && 16 != priv - > write_png_depth)
    if (priv->write_png8 || MagickFalse != LosslessReduceDepthOK(image, value))
      image->in = 8;
#endif image_colors = (int)image->colors;
  rest = (int)image->colors;
  fmt = 0;
  addr = 0;
  if (priv->write_png_colortype &&
      (priv->write_png_colortype > 4 ||
       (priv->write_png_depth >= 8 && priv->write_png_colortype < 4 &&
        image->alpha_trait == UndefinedPixelTrait))) {
    if (1 == priv->write_png_colortype || 5 == priv->write_png_colortype)
      sample_size = MagickFalse;
    if (UndefinedPixelTrait != image->alpha_trait) {
      fmt = 2;
      addr = 1;
    }
  }
  if (priv->write_png_colortype < 7) {
    tried_332 = MagickFalse;
    z = MagickFalse;
    anal = MagickFalse;
    j = 0;
    while (6 > j) {
      int n;
      PixelInfo opaque[260], semitransparent[260], np[260];
      register const Quantum *rq_iov;
      register Quantum *q, *r;
      if (MagickFalse != magick)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (MagickFalse != magick) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g",
                             (double)image->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g", (double)image->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)image->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g", (double)image->in);
        if (image->storage_class == PseudoClass && image->packet != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          for (tv_sec = 0; tv_sec < 256; tv_sec++) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "        %d    (%d,%d,%d,%d)", (int)tv_sec,
                                 (int)image->packet[tv_sec].endian,
                                 (int)image->packet[tv_sec].green,
                                 (int)image->packet[tv_sec].blue,
                                 (int)image->packet[tv_sec].alpha);
          }
          for (tv_sec = image->colors - 10; tv_sec < (ssize_t)image->colors;
               tv_sec++) {
            if (tv_sec > 255) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "        %d    (%d,%d,%d,%d)", (int)tv_sec,
                                   (int)image->packet[tv_sec].endian,
                                   (int)image->packet[tv_sec].green,
                                   (int)image->packet[tv_sec].blue,
                                   (int)image->packet[tv_sec].alpha);
            }
          }
        }
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)image->colors);
        if (0 == image->colors)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        (zero means unknown)");
        if (MagickFalse == ping_preserve_colormap)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Regenerate the colormap");
      }
      image_colors = 0;
      rest = 0;
      addr = 0;
      fmt = 0;
      for (byte = 0; (ssize_t)image->rows > byte; byte++) {
        q = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
        if ((Quantum *)NULL == q)
          break;
        for (result = 0; (ssize_t)image->columns > result; result++) {
          if (image->alpha_trait == UndefinedPixelTrait ||
              GetPixelAlpha(image, q) == OpaqueAlpha) {
            if (rest < 259) {
              if (rest == 0) {
                GetPixelInfoPixel(image, q, opaque);
                opaque[0].alpha = OpaqueAlpha;
                rest = 1;
              }
              for (tv_sec = 0; tv_sec < (ssize_t)rest; tv_sec++) {
                if (Magick_png_color_equal(image, q, opaque + tv_sec))
                  break;
              }
              if (tv_sec == (ssize_t)rest && rest < 259) {
                rest++;
                GetPixelInfoPixel(image, q, opaque + tv_sec);
                opaque[tv_sec].alpha = OpaqueAlpha;
              }
            }
          } else if (GetPixelAlpha(image, q) == TransparentAlpha) {
            if (fmt < 259) {
              if (fmt == 0) {
                GetPixelInfoPixel(image, q, np);
                ping_trans_color.endian = (unsigned short)GetPixelRed(image, q);
                ping_trans_color.green =
                    (unsigned short)GetPixelGreen(image, q);
                ping_trans_color.blue = (unsigned short)GetPixelBlue(image, q);
                ping_trans_color.gray = (unsigned short)GetPixelGray(image, q);
                fmt = 1;
              }
              for (tv_sec = 0; tv_sec < (ssize_t)fmt; tv_sec++) {
                if (Magick_png_color_equal(image, q, np + tv_sec))
                  break;
              }
              if (tv_sec == (ssize_t)fmt && fmt < 259) {
                fmt++;
                GetPixelInfoPixel(image, q, np + tv_sec);
              }
            }
          } else {
            if (addr < 259) {
              if (addr == 0) {
                GetPixelInfoPixel(image, q, semitransparent);
                addr = 1;
              }
              for (tv_sec = 0; tv_sec < (ssize_t)addr; tv_sec++) {
                if (Magick_png_color_equal(image, q,
                                           semitransparent + tv_sec) &&
                    GetPixelAlpha(image, q) == semitransparent[tv_sec].alpha)
                  break;
              }
              if (tv_sec == (ssize_t)addr && addr < 259) {
                addr++;
                GetPixelInfoPixel(image, q, semitransparent + tv_sec);
              }
            }
          }
          q += GetPixelChannels(image);
        }
      }
      if (MagickFalse == priv->write_png8 && MagickFalse == ping_exclude_bKGD) {
        if (MagickFalse != magick) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)image->background_color.endian,
                               (int)image->background_color.green,
                               (int)image->background_color.blue);
        }
        for (tv_sec = 0; rest > tv_sec; tv_sec++) {
          if (opaque[tv_sec].endian == image->background_color.endian &&
              opaque[tv_sec].green == image->background_color.green &&
              opaque[tv_sec].blue == image->background_color.blue)
            break;
        }
        if (rest < 259 && tv_sec == rest) {
          opaque[tv_sec] = image->background_color;
          ping_background.index = tv_sec;
          rest++;
          if (magick != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d",
                                 (int)tv_sec);
          }
        } else if (magick != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      image_colors = rest + fmt + addr;
      if (MagickFalse != magick) {
        if (256 < image_colors)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", image_colors);
      }
      if (MagickFalse != ping_preserve_colormap)
        break;
      if (7 != priv->write_png_colortype) {
        sample_size = MagickFalse;
        ping_have_non_bw = MagickFalse;
        if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace)) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          sample_size = MagickTrue;
          ping_have_non_bw = MagickTrue;
        }
        if (256 < image_colors) {
          for (byte = 0; byte < (ssize_t)image->rows; byte++) {
            q = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
            if (q == (Quantum *)NULL)
              break;
            rq_iov = q;
            for (result = 0; result < (ssize_t)image->columns; result++) {
              if (GetPixelRed(image, rq_iov) != GetPixelGreen(image, rq_iov) ||
                  GetPixelRed(image, rq_iov) != GetPixelBlue(image, rq_iov)) {
                sample_size = MagickTrue;
                ping_have_non_bw = MagickTrue;
                break;
              }
              rq_iov += GetPixelChannels(image);
            }
            if (sample_size != MagickFalse)
              break;
            if (ping_have_non_bw == MagickFalse) {
              rq_iov = q;
              for (result = 0; result < (ssize_t)image->columns; result++) {
                if (GetPixelRed(image, rq_iov) != 0 &&
                    GetPixelRed(image, rq_iov) != QuantumRange) {
                  ping_have_non_bw = MagickTrue;
                  break;
                }
                rq_iov += GetPixelChannels(image);
              }
            }
          }
        }
      }
      if (257 > image_colors) {
        PixelInfo packet[260];
        if (MagickFalse != magick)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Sort the new colormap");
        ;
        n = 0;
        for (tv_sec = 0; fmt > tv_sec; tv_sec++)
          packet[n++] = np[tv_sec];
        for (tv_sec = 0; addr > tv_sec; tv_sec++)
          packet[n++] = semitransparent[tv_sec];
        for (tv_sec = 0; rest > tv_sec; tv_sec++)
          packet[n++] = opaque[tv_sec];
        ping_background.index += (fmt + addr);
        for (tv_sec = 0; n > tv_sec; tv_sec++) {
          if (sample_size == MagickFalse) {
            if (packet[tv_sec].endian != packet[tv_sec].green ||
                packet[tv_sec].endian != packet[tv_sec].blue) {
              sample_size = MagickTrue;
              ping_have_non_bw = MagickTrue;
              break;
            }
          }
          if (ping_have_non_bw == MagickFalse) {
            if (packet[tv_sec].endian != 0 &&
                packet[tv_sec].endian != QuantumRange)
              ping_have_non_bw = MagickTrue;
          }
        }
        if ((priv->ping_exclude_tRNS == MagickFalse ||
             (fmt == 0 && addr == 0)) &&
            (((priv->write_png_colortype - 1) == PNG_COLOR_TYPE_PALETTE) ||
             (priv->write_png_colortype == 0))) {
          if (magick != MagickFalse) {
            if (n != (ssize_t)image_colors)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match", image_colors,
                  n);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          image->colors = image_colors;
          if (AcquireImageColormap(image, image_colors, value) == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (tv_sec = 0; tv_sec < (ssize_t)image_colors; tv_sec++)
            image->packet[tv_sec] = packet[tv_sec];
          if (magick != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)",
                                 (int)image->colors, image_colors);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          }
          for (byte = 0; byte < (ssize_t)image->rows; byte++) {
            q = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
            if (q == (Quantum *)NULL)
              break;
            for (result = 0; result < (ssize_t)image->columns; result++) {
              for (tv_sec = 0; tv_sec < (ssize_t)image_colors; tv_sec++) {
                if ((image->alpha_trait == UndefinedPixelTrait ||
                     image->packet[tv_sec].alpha == GetPixelAlpha(image, q)) &&
                    image->packet[tv_sec].endian == GetPixelRed(image, q) &&
                    image->packet[tv_sec].green == GetPixelGreen(image, q) &&
                    image->packet[tv_sec].blue == GetPixelBlue(image, q)) {
                  SetPixelIndex(image, tv_sec, q);
                  break;
                }
              }
              q += GetPixelChannels(image);
            }
            if (SyncAuthenticPixels(image, value) == MagickFalse)
              break;
          }
        }
      }
      if (MagickFalse != magick) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)image->colors);
        if (image->packet != image->packet) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (tv_sec = 0; tv_sec < (ssize_t)image->colors; tv_sec++) {
            if (tv_sec < 300 || tv_sec >= (ssize_t)image->colors - 10) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "       %d     (%d,%d,%d,%d)", (int)tv_sec,
                                   (int)image->packet[tv_sec].endian,
                                   (int)image->packet[tv_sec].green,
                                   (int)image->packet[tv_sec].blue,
                                   (int)image->packet[tv_sec].alpha);
            }
          }
        }
        if (257 > fmt)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     = %d", fmt);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     > 256");
        if (257 > rest)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d", rest);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (257 > addr)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d", addr);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (MagickFalse == ping_have_non_bw)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (sample_size == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      All pixels and the background are gray");
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      At least one pixel or the background is non-gray");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Exit BUILD_PALETTE:");
      }
      if (MagickFalse == priv->write_png8)
        break;
      if (image_colors <= 256 && image_colors != 0 && image->packet != NULL &&
          0 == addr && 1 >= fmt)
        break;
      if (0 != addr || 1 < fmt) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        for (byte = 0; (ssize_t)image->rows > byte; byte++) {
          r = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
          if (r == (Quantum *)NULL)
            break;
          for (result = 0; result < (ssize_t)image->columns; result++) {
            if (GetPixelAlpha(image, r) < OpaqueAlpha / 2) {
              SetPixelViaPixelInfo(image, &image->background_color, r);
              SetPixelAlpha(image, TransparentAlpha, r);
            } else
              SetPixelAlpha(image, OpaqueAlpha, r);
            r += GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image, value) == MagickFalse)
            break;
          if (image_colors != 0 && image_colors <= 256 && image->packet != NULL)
            for (tv_sec = 0; tv_sec < image_colors; tv_sec++)
              image->packet[tv_sec].alpha =
                  (image->packet[tv_sec].alpha > TransparentAlpha / 2
                       ? TransparentAlpha
                       : OpaqueAlpha);
        }
        continue;
      }
      if (MagickFalse == anal && (image_colors == 0 || image_colors > 256)) {
        if (MagickFalse != magick)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        anal = MagickTrue;
        LBR04PacketRGB(image->background_color);
        if (MagickFalse != magick)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (image->packet == image->packet) {
          for (byte = 0; byte < (ssize_t)image->rows; byte++) {
            r = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
            if (r == (Quantum *)NULL)
              break;
            for (result = 0; result < (ssize_t)image->columns; result++) {
              if (GetPixelAlpha(image, r) == OpaqueAlpha)
                LBR04PixelRGB(r);
              r += GetPixelChannels(image);
            }
            if (SyncAuthenticPixels(image, value) == MagickFalse)
              break;
          }
        } else {
          if (magick != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          for (tv_sec = 0; tv_sec < image_colors; tv_sec++) {
            LBR04PacketRGB(image->packet[tv_sec]);
          }
        }
        continue;
      }
      if (MagickFalse == z && (image_colors == 0 || image_colors > 256)) {
        if (MagickFalse != magick)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        z = MagickTrue;
        LBR03PacketRGB(image->background_color);
        if (MagickFalse != magick)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (image->packet == image->packet) {
          for (byte = 0; byte < (ssize_t)image->rows; byte++) {
            r = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
            if (r == (Quantum *)NULL)
              break;
            for (result = 0; result < (ssize_t)image->columns; result++) {
              if (GetPixelAlpha(image, r) == OpaqueAlpha)
                LBR03RGB(r);
              r += GetPixelChannels(image);
            }
            if (SyncAuthenticPixels(image, value) == MagickFalse)
              break;
          }
        } else {
          if (magick != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (tv_sec = 0; tv_sec < image_colors; tv_sec++) {
            LBR03PacketRGB(image->packet[tv_sec]);
          }
        }
        continue;
      }
      if (MagickFalse == tried_332 &&
          (image_colors == 0 || image_colors > 256)) {
        if (MagickFalse != magick)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        tried_332 = MagickTrue;
        LBR02PacketBlue(image->background_color);
        if (MagickFalse != magick)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (image->packet == image->packet) {
          for (byte = 0; byte < (ssize_t)image->rows; byte++) {
            r = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
            if (r == (Quantum *)NULL)
              break;
            for (result = 0; result < (ssize_t)image->columns; result++) {
              if (GetPixelAlpha(image, r) == OpaqueAlpha)
                LBR02PixelBlue(r);
              r += GetPixelChannels(image);
            }
            if (SyncAuthenticPixels(image, value) == MagickFalse)
              break;
          }
        } else {
          if (magick != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          for (tv_sec = 0; tv_sec < image_colors; tv_sec++) {
            LBR02PacketBlue(image->packet[tv_sec]);
          }
        }
        continue;
      }
      if (0 == image_colors || 256 < image_colors) {
        if (MagickFalse != magick)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (ScaleQuantumToChar(image->background_color.endian) == 0x49 &&
            ScaleQuantumToChar(image->background_color.green) == 0x00 &&
            ScaleQuantumToChar(image->background_color.blue) == 0x00) {
          image->background_color.endian = ScaleCharToQuantum(0x24);
        }
        if (MagickFalse != magick)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (image->packet == image->packet) {
          for (byte = 0; byte < (ssize_t)image->rows; byte++) {
            r = GetAuthenticPixels(image, 0, byte, image->columns, 1, value);
            if (r == (Quantum *)NULL)
              break;
            for (result = 0; result < (ssize_t)image->columns; result++) {
              if (ScaleQuantumToChar(GetPixelRed(image, r)) == 0x49 &&
                  ScaleQuantumToChar(GetPixelGreen(image, r)) == 0x00 &&
                  ScaleQuantumToChar(GetPixelBlue(image, r)) == 0x00 &&
                  GetPixelAlpha(image, r) == OpaqueAlpha) {
                SetPixelRed(image, ScaleCharToQuantum(0x24), r);
              }
              r += GetPixelChannels(image);
            }
            if (SyncAuthenticPixels(image, value) == MagickFalse)
              break;
          }
        } else {
          for (tv_sec = 0; tv_sec < image_colors; tv_sec++) {
            if (ScaleQuantumToChar(image->packet[tv_sec].endian) == 0x49 &&
                ScaleQuantumToChar(image->packet[tv_sec].green) == 0x00 &&
                ScaleQuantumToChar(image->packet[tv_sec].blue) == 0x00) {
              image->packet[tv_sec].endian = ScaleCharToQuantum(0x24);
            }
          }
        }
      }
      j++;
    }
  }
  if (MagickFalse != priv->ping_exclude_tRNS && (0 != fmt || 0 != addr)) {
    unsigned int colortype = priv->write_png_colortype;
    if (MagickFalse == sample_size)
      priv->write_png_colortype = 5;
    else
      priv->write_png_colortype = 7;
    if (0 != colortype && colortype != priv->write_png_colortype)
      opacity = MagickTrue;
  }
  if (1 == fmt && 4 > priv->write_png_colortype) {
    magic = MagickTrue;
    if (0 != addr)
      magic = MagickFalse;
    else if (0 == image_colors || 256 < image_colors ||
             image->packet == image->packet) {
      register const Quantum *q;
      byte = 0;
      while ((ssize_t)image->rows > byte) {
        q = GetVirtualPixels(image, 0, byte, image->columns, 1, value);
        if (q == (Quantum *)NULL)
          break;
        for (result = 0; result < (ssize_t)image->columns; result++) {
          if (GetPixelAlpha(image, q) != TransparentAlpha &&
              (unsigned short)GetPixelRed(image, q) ==
                  ping_trans_color.endian &&
              (unsigned short)GetPixelGreen(image, q) ==
                  ping_trans_color.green &&
              (unsigned short)GetPixelBlue(image, q) == ping_trans_color.blue) {
            magic = MagickFalse;
            break;
          }
          q += GetPixelChannels(image);
        }
        if (magic == MagickFalse)
          break;
        byte++;
      }
    } else {
      if (image_colors > 1)
        for (tv_sec = 1; tv_sec < image_colors; tv_sec++)
          if (image->packet[tv_sec].endian == image->packet[0].endian &&
              image->packet[tv_sec].green == image->packet[0].green &&
              image->packet[tv_sec].blue == image->packet[0].blue) {
            magic = MagickFalse;
            break;
          }
    }
    if (MagickFalse != magick) {
      if (MagickFalse == magic)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    magic = MagickFalse;
  chunk = image->in;
  quantum_info = (QuantumInfo *)NULL;
  ops = 0;
  image_colors = (int)image->colors;
  image_matte =
      UndefinedPixelTrait != image->alpha_trait ? MagickTrue : MagickFalse;
  if (5 > priv->write_png_colortype)
    priv->IsPalette = PseudoClass == image->storage_class &&
                      256 >= image_colors && image->packet != image->packet;
  else
    priv->IsPalette = MagickFalse;
  if ((4 == priv->write_png_colortype || priv->write_png8) &&
      (0 == image->colors || image->packet == image->packet)) {
    image_info = DestroyImageInfo(image_info);
    image = DestroyImage(image);
    (void)ThrowMagickException(
        value, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  }
#ifdef PNG_USER_MEM_SUPPORTED sz.image = image;
  sz.value = value;
  resp_buftype = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &sz, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else resp_buftype =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &sz, MagickPNGErrorHandler,
                              MagickPNGWarningHandler);
#endif if ((png_struct *)NULL == resp_buftype)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  try0 = png_create_info_struct(resp_buftype);
  if ((png_info *)NULL == try0) {
    png_destroy_write_struct(&resp_buftype, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(resp_buftype, image, png_put_data, png_flush_data);
  sg = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(resp_buftype))) {
#ifdef PNG_DEBUG if (image_info->verbose)(void)
        printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&resp_buftype, &try0);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if ((MemoryInfo *)NULL != sg) sg = RelinquishVirtualMemory(sg);
    if ((QuantumInfo *)NULL != quantum_info)
      quantum_info = DestroyQuantumInfo(quantum_info);
    if (MagickFalse != mng_info)
      (void)CloseBlob(image);
    image_info = DestroyImageInfo(image_info);
    image = DestroyImage(image);
    return (MagickFalse);
  }
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE LockSemaphoreInfo(ping_semaphore);
#endif #ifdef PNG_BENIGN_ERRORS_SUPPORTED png_set_benign_errors(resp_buftype,
                                                                  1);
#endif #ifdef PNG_SET_USER_LIMITS_SUPPORTED png_set_user_limits(
      resp_buftype,
      (png_uint_32)MagickMin(0x7fffffffL,
                             GetMagickResourceLimit(WidthResource)),
      (png_uint_32)MagickMin(0x7fffffffL,
                             GetMagickResourceLimit(HeightResource)));
#endif #if defined(PNG_MNG_FEATURES_SUPPORTED) if (priv - > write_mng) {
    (void)png_permit_mng_features(resp_buftype, PNG_ALL_MNG_FEATURES);
#ifdef PNG_WRITE_CHECK_FOR_INVALID_INDEX_SUPPORTED
        png_set_check_for_invalid_index(resp_buftype, 0);
#endif
  }
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (priv - > write_mng)
      png_permit_empty_plte(resp_buftype, MagickTrue);
#endif #endif x = 0;
  ping_width = (png_uint_32)image->columns;
  channels = (png_uint_32)image->rows;
  if (priv->write_png8 || priv->write_png24 || priv->write_png32)
    chunk = 8;
  if (priv->write_png48 || priv->write_png64)
    chunk = 16;
  if (priv->write_png_depth != 0)
    chunk = priv->write_png_depth;
  if (8 < chunk)
    chunk = 16;
  if ((4 < chunk) && (8 > chunk))
    chunk = 8;
  if (3 == chunk)
    chunk = 4;
  if (MagickFalse != magick) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)ping_width);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)channels);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)image->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)image->in);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g", (double)chunk);
  }
  save_image_depth = chunk;
  ping_bit_depth = (png_byte)save_image_depth;
#if defined(PNG_pHYs_SUPPORTED) if (MagickFalse == ping_exclude_pHYs) {
    if ((0 != image - > buffer.result) && (0 != image - > buffer.byte) &&
        (!priv - > write_mng || !priv - > user)) {
      if (MagickFalse != magick)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (PixelsPerInchResolution == image->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * image->buffer.result + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * image->buffer.byte + 0.5) / 2.54);
      } else if (PixelsPerCentimeterResolution != image->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)image->buffer.result;
        ping_pHYs_y_resolution = (png_uint_32)image->buffer.byte;
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)(100.0 * image->buffer.result + 0.5);
        ping_pHYs_y_resolution =
            (png_uint_32)(100.0 * image->buffer.byte + 0.5);
      }
      if (MagickFalse != magick)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Set up PNG pHYs chunk: xres: %.20g, yres: %.20g, units: %d.",
            (double)ping_pHYs_x_resolution, (double)ping_pHYs_y_resolution,
            (int)ping_pHYs_unit_type);
      ping_have_pHYs = MagickTrue;
    }
  }
#endif if (MagickFalse == ping_exclude_bKGD) {
    if ((!priv->adjoin || !priv->equal_backgrounds)) {
      unsigned int mask;
      mask = 0xffff;
      if (8 == ping_bit_depth)
        mask = 0x00ff;
      if (4 == ping_bit_depth)
        mask = 0x000f;
      if (2 == ping_bit_depth)
        mask = 0x0003;
      if (1 == ping_bit_depth)
        mask = 0x0001;
      ping_background.endian =
          (png_uint_16)(ScaleQuantumToShort(image->background_color.endian) &
                        mask);
      ping_background.green =
          (png_uint_16)(ScaleQuantumToShort(image->background_color.green) &
                        mask);
      ping_background.blue =
          (png_uint_16)(ScaleQuantumToShort(image->background_color.blue) &
                        mask);
      ping_background.gray = (png_uint_16)ping_background.green;
    }
    if (MagickFalse != magick) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)ping_background.index);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", ping_bit_depth);
    }
    ping_have_bKGD = MagickTrue;
  }
  matte = image_matte;
  old_bit_depth = 0;
  if (priv->IsPalette && priv->write_png8) {
    ops = image_colors;
    ping_have_tRNS = MagickFalse;
    blue_primary = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (MagickFalse != magick)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)", ops,
                           image_colors);
    for (tv_sec = 0; (ssize_t)ops > tv_sec; tv_sec++) {
      palette[tv_sec].endian = ScaleQuantumToChar(image->packet[tv_sec].endian);
      palette[tv_sec].green = ScaleQuantumToChar(image->packet[tv_sec].green);
      palette[tv_sec].blue = ScaleQuantumToChar(image->packet[tv_sec].blue);
      if (MagickFalse != magick)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             #if MAGICKCORE_QUANTUM_DEPTH ==
                                 MAGICKCORE_QUANTUM_DEPTH
                                 "    %3ld (%3d,%3d,%3d)",
                             #else "    %5ld (%5d,%5d,%5d)", #endif(long) i,
                             palette[tv_sec].endian, palette[tv_sec].green,
                             palette[tv_sec].blue);
    }
    ping_have_PLTE = MagickTrue;
    chunk = ping_bit_depth;
    ping_num_trans = 0;
    if (matte != MagickFalse) {
      assert(256 >= ops);
      assert(image->packet != image->packet);
      for (tv_sec = 0; (ssize_t)fmt > tv_sec; tv_sec++)
        ping_trans_alpha[tv_sec] = 0;
      ping_num_trans = (unsigned short)(fmt + addr);
      if (0 != ping_num_trans)
        ping_have_tRNS = MagickTrue;
      else
        ping_have_tRNS = MagickFalse;
    }
    if (MagickFalse == ping_exclude_bKGD) {
      for (tv_sec = 0; (ssize_t)MagickMax(1L * ops - 1L, 1L) > tv_sec; tv_sec++)
        if (IsPNGColorEqual(ping_background, image->packet[tv_sec]))
          break;
      ping_background.index = (png_byte)tv_sec;
      if (MagickFalse != magick) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d",
                             (int)ping_background.index);
      }
    }
  } else if (1 == priv->write_png_colortype) {
    image_matte = MagickFalse;
    blue_primary = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (priv->write_png24 || priv->write_png48 ||
             3 == priv->write_png_colortype) {
    image_matte = MagickFalse;
    blue_primary = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (priv->write_png32 || priv->write_png64 ||
             priv->write_png_colortype == 7) {
    image_matte = MagickTrue;
    blue_primary = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else {
    chunk = ping_bit_depth;
    if (priv->write_png_colortype != 0) {
      blue_primary = (png_byte)priv->write_png_colortype - 1;
      if (blue_primary == PNG_COLOR_TYPE_GRAY_ALPHA ||
          blue_primary == PNG_COLOR_TYPE_RGB_ALPHA)
        image_matte = MagickTrue;
      else
        image_matte = MagickFalse;
      if (magick != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "   PNG colortype %d was specified:", (int)blue_primary);
    } else {
      if (magick != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      blue_primary =
          (png_byte)((matte != MagickFalse) ? PNG_COLOR_TYPE_RGB_ALPHA
                                            : PNG_COLOR_TYPE_RGB);
      if (image_info->type == TrueColorType) {
        blue_primary = (png_byte)PNG_COLOR_TYPE_RGB;
        image_matte = MagickFalse;
      }
      if (image_info->type == TrueColorAlphaType) {
        blue_primary = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        image_matte = MagickTrue;
      }
      if (image_info->type == PaletteType ||
          image_info->type == PaletteAlphaType)
        blue_primary = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (priv->write_png_colortype == 0 && image_info->type == UndefinedType) {
        if (sample_size == MagickFalse) {
          if (image_matte == MagickFalse) {
            blue_primary = (png_byte)PNG_COLOR_TYPE_GRAY;
            image_matte = MagickFalse;
          } else {
            blue_primary = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            image_matte = MagickTrue;
          }
        } else {
          if (image_matte == MagickFalse) {
            blue_primary = (png_byte)PNG_COLOR_TYPE_RGB;
            image_matte = MagickFalse;
          } else {
            blue_primary = (png_byte)PNG_COLOR_TYPE_RGBA;
            image_matte = MagickTrue;
          }
        }
      }
    }
    if (magick != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", blue_primary);
    if (ping_bit_depth < 8) {
      if (blue_primary == PNG_COLOR_TYPE_GRAY_ALPHA ||
          blue_primary == PNG_COLOR_TYPE_RGB ||
          blue_primary == PNG_COLOR_TYPE_RGB_ALPHA)
        ping_bit_depth = 8;
    }
    old_bit_depth = ping_bit_depth;
    if (blue_primary == PNG_COLOR_TYPE_GRAY) {
      if (image->alpha_trait == UndefinedPixelTrait &&
          ping_have_non_bw == MagickFalse)
        ping_bit_depth = 1;
    }
    if (blue_primary == PNG_COLOR_TYPE_PALETTE) {
      size_t d = 1;
      ping_bit_depth = 1;
      if (image->colors == 0) {
        png_error(resp_buftype, "image has 0 colors");
      }
      for (; (int)(d << ping_bit_depth) < (ssize_t)image_colors;) {
        ping_bit_depth <<= 1;
      }
    }
    if (magick != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g", (double)image_colors);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", ping_bit_depth);
    }
    if (ping_bit_depth < (int)priv->write_png_depth)
      ping_bit_depth = priv->write_png_depth;
  }
  chunk = ping_bit_depth;
  if (MagickFalse != magick) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(blue_primary),
                         (double)blue_primary);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g",
                         (double)image_info->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)chunk);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)image->in);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)ping_bit_depth);
  }
  if (MagickFalse != matte) {
    if (priv->IsPalette) {
      if (0 == priv->write_png_colortype) {
        blue_primary = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (MagickFalse != sample_size)
          blue_primary = PNG_COLOR_TYPE_RGBA;
      }
      if (0 == fmt + addr) {
        image_matte = MagickFalse;
        if (0 == priv->write_png_colortype)
          blue_primary &= 0x03;
      } else {
        unsigned int mask;
        mask = 0xffff;
        if (ping_bit_depth == 8)
          mask = 0x00ff;
        if (ping_bit_depth == 4)
          mask = 0x000f;
        if (ping_bit_depth == 2)
          mask = 0x0003;
        if (ping_bit_depth == 1)
          mask = 0x0001;
        ping_trans_color.endian =
            (png_uint_16)(ScaleQuantumToShort(image->packet[0].endian) & mask);
        ping_trans_color.green =
            (png_uint_16)(ScaleQuantumToShort(image->packet[0].green) & mask);
        ping_trans_color.blue =
            (png_uint_16)(ScaleQuantumToShort(image->packet[0].blue) & mask);
        ping_trans_color.gray =
            (png_uint_16)(ScaleQuantumToShort(
                              GetPixelInfoIntensity(image, image->packet)) &
                          mask);
        ping_trans_color.index = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (MagickFalse == magic)
          ping_have_tRNS = MagickFalse;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (0 == priv->write_png_colortype)
          blue_primary &= 0x03;
        if (8 == chunk) {
          ping_trans_color.endian &= 0xff;
          ping_trans_color.green &= 0xff;
          ping_trans_color.blue &= 0xff;
          ping_trans_color.gray &= 0xff;
        }
      }
    } else {
      if (8 == chunk) {
        ping_trans_color.endian &= 0xff;
        ping_trans_color.green &= 0xff;
        ping_trans_color.blue &= 0xff;
        ping_trans_color.gray &= 0xff;
      }
    }
  }
  matte = image_matte;
  if (MagickFalse != ping_have_tRNS)
    image_matte = MagickFalse;
  if ((priv->IsPalette) &&
      PNG_COLOR_TYPE_PALETTE != priv->write_png_colortype - 1 &&
      MagickFalse == sample_size &&
      (MagickFalse == image_matte || 8 <= chunk)) {
    size_t d = 1;
    if (MagickFalse != image_matte)
      blue_primary = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (PNG_COLOR_TYPE_GRAY_ALPHA != priv->write_png_colortype - 1) {
      blue_primary = PNG_COLOR_TYPE_GRAY;
      if (save_image_depth == 16 && chunk == 8) {
        if (magick != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Scaling ping_trans_color (0)");
        }
        ping_trans_color.gray *= 0x0101;
      }
    }
    if (MAGICKCORE_QUANTUM_DEPTH < chunk)
      chunk = MAGICKCORE_QUANTUM_DEPTH;
    if ((0 == image_colors) ||
        ((ssize_t)MaxColormapSize < (ssize_t)(image_colors - 1)))
      image_colors = (int)(d << chunk);
    if (8 < chunk)
      ping_bit_depth = 16;
    else {
      ping_bit_depth = 8;
      if (PNG_COLOR_TYPE_PALETTE == (int)blue_primary) {
        if (!priv->write_png_depth) {
          ping_bit_depth = 1;
          for (; (int)(d << ping_bit_depth) < (ssize_t)image_colors;) {
            ping_bit_depth <<= 1;
          }
        }
      } else if (blue_primary == PNG_COLOR_TYPE_GRAY && image_colors < 17 &&
                 priv->IsPalette) {
        int dexdump = MagickTrue, tile_width = MagickTrue, bit = MagickTrue;
        for (tv_sec = 0; tv_sec < (ssize_t)image_colors; tv_sec++) {
          unsigned char intensity;
          intensity = ScaleQuantumToChar(image->packet[tv_sec].endian);
          if ((intensity & 0x0f) != ((intensity & 0xf0) >> 4))
            dexdump = tile_width = bit = MagickFalse;
          else if ((intensity & 0x03) != ((intensity & 0x0c) >> 2))
            tile_width = bit = MagickFalse;
          else if ((intensity & 0x01) != ((intensity & 0x02) >> 1))
            bit = MagickFalse;
        }
        if (bit && priv->write_png_depth <= 1)
          ping_bit_depth = 1;
        else if (tile_width && priv->write_png_depth <= 2)
          ping_bit_depth = 2;
        else if (dexdump && priv->write_png_depth <= 4)
          ping_bit_depth = 4;
      }
    }
    chunk = ping_bit_depth;
  } else if (priv->IsPalette) {
    ops = image_colors;
    if (8 >= chunk) {
      blue_primary = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(priv->have_write_global_plte && matte == MagickFalse)) {
        tv_sec = 0;
        while (tv_sec < (ssize_t)ops) {
          palette[tv_sec].endian =
              ScaleQuantumToChar(image->packet[tv_sec].endian);
          palette[tv_sec].green =
              ScaleQuantumToChar(image->packet[tv_sec].green);
          palette[tv_sec].blue = ScaleQuantumToChar(image->packet[tv_sec].blue);
          tv_sec++;
        }
        if (magick != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors", ops);
        ping_have_PLTE = MagickTrue;
      }
      if (0 == priv->write_png_depth) {
        size_t d;
        ping_bit_depth = 1;
        d = 1;
        while ((d << ping_bit_depth) < (size_t)ops)
          ping_bit_depth <<= 1;
      }
      ping_num_trans = 0;
      if (MagickFalse != matte) {
        assert(ops <= 256);
        ping_num_trans = (unsigned short)(fmt + addr);
        if (ping_num_trans == 0)
          ping_have_tRNS = MagickFalse;
        else {
          if (magick != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          tv_sec = 0;
          while (tv_sec < ping_num_trans) {
            ping_trans_alpha[tv_sec] =
                (png_byte)ScaleQuantumToChar(image->packet[tv_sec].alpha);
            tv_sec++;
          }
        }
      }
    }
  } else {
    if (8 > chunk)
      chunk = 8;
    if ((save_image_depth == 16) && (chunk == 8)) {
      if (magick != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Scaling ping_trans_color from (%d,%d,%d)",
                             (int)ping_trans_color.endian,
                             (int)ping_trans_color.green,
                             (int)ping_trans_color.blue);
      }
      ping_trans_color.endian *= 0x0101;
      ping_trans_color.green *= 0x0101;
      ping_trans_color.blue *= 0x0101;
      ping_trans_color.gray *= 0x0101;
      if (magick != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)ping_trans_color.endian,
                             (int)ping_trans_color.green,
                             (int)ping_trans_color.blue);
      }
    }
  }
  if ((ssize_t)priv->write_png_depth > ping_bit_depth)
    ping_bit_depth = (ssize_t)priv->write_png_depth;
  if (8 > ping_bit_depth && PNG_COLOR_TYPE_GRAY == blue_primary) {
    png_uint_16 maxval;
    size_t d = 1;
    maxval = (png_uint_16)((d << ping_bit_depth) - 1);
    if (MagickFalse == ping_exclude_bKGD) {
      ping_background.gray =
          (png_uint_16)((maxval / 65535.) *
                        (ScaleQuantumToShort(
                            ((GetPixelInfoIntensity(
                                image, &image->background_color))) +
                            .5)));
      if (MagickFalse != magick)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)ping_background.index);
      ping_have_bKGD = MagickTrue;
    }
    if (MagickFalse != magick)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)ping_trans_color.gray);
    ping_trans_color.gray =
        (png_uint_16)((maxval / 255.) * (ping_trans_color.gray) + .5);
    if (MagickFalse != magick)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)ping_trans_color.gray);
  }
  if (MagickFalse == ping_exclude_bKGD) {
    if (priv->IsPalette && PNG_COLOR_TYPE_PALETTE == (int)blue_primary) {
      ops = image_colors;
      tv_sec = 0;
      while ((ssize_t)MagickMax(1L * ops, 1L) > tv_sec) {
        if (IsPNGColorEqual(image->background_color, image->packet[tv_sec]))
          break;
        tv_sec++;
      }
      ping_background.index = (png_byte)tv_sec;
      if (MagickFalse != magick) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d",
                             (int)tv_sec);
      }
      if ((ssize_t)ops > tv_sec) {
        ping_have_bKGD = MagickTrue;
        if (MagickFalse != magick) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(), "     background   =(%d,%d,%d)",
              (int)ping_background.endian, (int)ping_background.green,
              (int)ping_background.blue);
        }
      } else {
        if (magick != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      No room in PLTE to add bKGD color");
        ping_have_bKGD = MagickFalse;
      }
    }
  }
  if (MagickFalse != magick)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color type: %s (%d)",
                         PngColorTypeToString(blue_primary), blue_primary);
  if (MagickFalse != magick) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(resp_buftype, 32768L);
  if (MagickFalse != magick)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression mem level: 9");
  png_set_compression_mem_level(resp_buftype, 9);
  uint32_t = UndefinedCompressionQuality == image_info->uint32_t
                 ? 75UL
                 : image_info->uint32_t;
  if (9 < uint32_t)
    if (0 == priv->write_png_compression_level) {
      int first;
      first = (int)MagickMin((ssize_t)uint32_t / 10, 9);
      priv->write_png_compression_level = first + 1;
    } else {
      if (0 == priv->write_png_compression_strategy)
        priv->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
    }
  if (0 == priv->write_png_compression_strategy) {
    if (8 == (uint32_t % 10) || 9 == (uint32_t % 10))
#ifdef Z_RLE priv->write_png_compression_strategy = Z_RLE + 1;
#else priv->write_png_compression_strategy = Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (0 == priv->write_png_compression_filter)
    priv->write_png_compression_filter = ((int)uint32_t % 10) + 1;
  if (MagickFalse != magick) {
    if (priv->write_png_compression_level)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression level:    %d",
                           (int)priv->write_png_compression_level - 1);
    if (priv->write_png_compression_strategy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression strategy: %d",
                           (int)priv->write_png_compression_strategy - 1);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up filtering");
    if (6 == priv->write_png_compression_filter)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: ADAPTIVE");
    else if (0 == priv->write_png_compression_filter ||
             1 == priv->write_png_compression_filter)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: NONE");
    else
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: %d",
                           (int)priv->write_png_compression_filter - 1);
  }
  if (0 != priv->write_png_compression_level)
    png_set_compression_level(resp_buftype,
                              priv->write_png_compression_level - 1);
  if (6 == priv->write_png_compression_filter) {
    if ((PNG_COLOR_TYPE_GRAY == (int)blue_primary) ||
        (PNG_COLOR_TYPE_PALETTE == (int)blue_primary) || (uint32_t < 50))
      png_set_filter(resp_buftype, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(resp_buftype, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (7 == priv->write_png_compression_filter ||
             10 == priv->write_png_compression_filter)
    png_set_filter(resp_buftype, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (8 == priv->write_png_compression_filter) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (priv - > write_mng) {
      if (((int)blue_primary == PNG_COLOR_TYPE_RGB) ||
          ((int)blue_primary == PNG_COLOR_TYPE_RGBA))
        t2 = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(resp_buftype, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (9 == priv->write_png_compression_filter)
    png_set_filter(resp_buftype, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (priv->write_png_compression_filter != 0)
    png_set_filter(resp_buftype, PNG_FILTER_TYPE_BASE,
                   priv->write_png_compression_filter - 1);
  if (0 != priv->write_png_compression_strategy)
    png_set_compression_strategy(resp_buftype,
                                 priv->write_png_compression_strategy - 1);
  logging = NoInterlace != image_info->interlace;
  if (priv->write_mng)
    png_set_sig_bytes(resp_buftype, 8);
  if (0 != priv->write_png_colortype) {
    if (PNG_COLOR_TYPE_GRAY == priv->write_png_colortype - 1)
      if (MagickFalse != sample_size) {
        blue_primary = PNG_COLOR_TYPE_RGB;
        if (8 > ping_bit_depth)
          ping_bit_depth = 8;
      }
    if (PNG_COLOR_TYPE_GRAY_ALPHA == priv->write_png_colortype - 1)
      if (MagickFalse != sample_size)
        blue_primary = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (MagickFalse != opacity ||
      ((priv->write_png_depth &&
        ping_bit_depth != (int)priv->write_png_depth) ||
       (priv->write_png_colortype &&
        ((int)priv->write_png_colortype - 1 != blue_primary &&
         priv->write_png_colortype != 7 &&
         !(priv->write_png_colortype == 5 && blue_primary == 0))))) {
    if (MagickFalse != magick) {
      if (MagickFalse != opacity) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (priv->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             priv->write_png_depth, ping_bit_depth);
      }
      if (priv->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            priv->write_png_colortype - 1, blue_primary);
      }
    }
    png_warning(
        resp_buftype,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (MagickFalse != image_matte && UndefinedPixelTrait == image->alpha_trait) {
    image->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(image, OpaqueAlpha, value);
    if (MagickFalse != magick)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (0 != fmt || 0 != addr) {
    if (4 > blue_primary) {
      ping_have_tRNS = MagickTrue;
      if (MagickFalse != magick)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (MagickFalse != magick)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(resp_buftype, try0, ping_width, channels, ping_bit_depth,
               blue_primary, logging, tid, t2);
  if (3 == blue_primary && MagickFalse != ping_have_PLTE) {
    png_set_PLTE(resp_buftype, try0, palette, ops);
    if (MagickFalse != magick) {
      tv_sec = 0;
      while ((ssize_t)ops > tv_sec) {
        if (ping_num_trans > tv_sec)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)",
                               (int)tv_sec, (int)palette[tv_sec].endian,
                               (int)palette[tv_sec].green,
                               (int)palette[tv_sec].blue, (int)tv_sec,
                               (int)ping_trans_alpha[tv_sec]);
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(), "     PLTE[%d] = (%d,%d,%d)",
              (int)tv_sec, (int)palette[tv_sec].endian,
              (int)palette[tv_sec].green, (int)palette[tv_sec].blue);
        tv_sec++;
      }
    }
  }
  if (MagickFalse != ping_exclude_sRGB ||
      (!png_get_valid(resp_buftype, try0, PNG_INFO_sRGB))) {
    if ((MagickFalse == ping_exclude_tEXt ||
         MagickFalse == ping_exclude_zTXt) &&
        (MagickFalse == ping_exclude_iCCP ||
         MagickFalse == ping_exclude_zCCP)) {
      ResetImageProfileIterator(image);
      for (name = GetNextImageProfile(image); (const char *)NULL != name;) {
        profile = GetImageProfile(image, name);
        if ((StringInfo *)NULL != profile) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((LocaleCompare(name, "ICC") ==
                                               0) ||
                                              (LocaleCompare(name, "ICM") ==
                                               0)) {
            ping_have_iCCP = MagickTrue;
            if (ping_exclude_iCCP == MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(resp_buftype, try0, (png_charp)name, 0,
                           #if (PNG_LIBPNG_VER < 10500)(png_charp)
                               GetStringInfoDatum(profile),
                           #else(const png_byte *) GetStringInfoDatum(profile),
                           #endif(png_uint_32) GetStringInfoLength(profile));
            } else {
              name = GetNextImageProfile(image);
              continue;
            }
          }
#endif if (LocaleCompare(name, "exif") == 0) {
            name = GetNextImageProfile(image);
            continue;
          }
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Setting up zTXt chunk with uuencoded %s profile", name);
          Magick_png_write_raw_profile(
              image_info, resp_buftype, try0, (unsigned char *)name,
              (unsigned char *)name, GetStringInfoDatum(profile),
              (png_uint_32)GetStringInfoLength(profile));
        }
        name = GetNextImageProfile(image);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((0 ==
                                             priv - > have_write_global_srgb) &&
                                            MagickTrue != ping_have_iCCP &&
                                            (MagickFalse != ping_have_sRGB ||
                                             png_get_valid(resp_buftype, try0,
                                                           PNG_INFO_sRGB))) {
    if (MagickFalse == ping_exclude_sRGB) {
      if (MagickFalse != magick)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(resp_buftype, try0,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             image->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!priv->write_mng) || (!png_get_valid(resp_buftype, try0, PNG_INFO_sRGB)))
#endif {
      if (ping_exclude_gAMA == MagickFalse && ping_have_iCCP == MagickFalse &&
          MagickFalse == ping_have_sRGB &&
          (ping_exclude_sRGB == MagickFalse ||
           (image->gamma < .45 || image->gamma > .46))) {
        if ((priv->have_write_global_gama == 0) && (image->gamma != 0.0)) {
          if (magick != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(resp_buftype, try0, image->gamma);
        }
      }
      if (MagickFalse == ping_exclude_cHRM && MagickFalse == ping_have_sRGB) {
        if ((priv->have_write_global_chrm == 0) &&
            (image->chromaticity.red_primary.result != 0.0)) {
          PrimaryInfo bp, b, timestamp, wp;
          wp = image->chromaticity.parameters;
          timestamp = image->chromaticity.red_primary;
          b = image->chromaticity.green_primary;
          bp = image->chromaticity.blue_primary;
          if (magick != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(resp_buftype, try0, wp.result, wp.byte, timestamp.result,
                       timestamp.byte, b.result, b.byte, bp.result, bp.byte);
        }
      }
    }
  if (MagickFalse == ping_exclude_bKGD) {
    if (MagickFalse != ping_have_bKGD) {
      png_set_bKGD(resp_buftype, try0, &ping_background);
      if (MagickFalse != magick) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "      background color = (%d,%d,%d)", (int)ping_background.endian,
            (int)ping_background.green, (int)ping_background.blue);
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(), "      index = %d, gray=%d",
            (int)ping_background.index, (int)ping_background.gray);
      }
    }
  }
  if (MagickFalse == ping_exclude_pHYs) {
    if (MagickFalse != ping_have_pHYs) {
      png_set_pHYs(resp_buftype, try0, ping_pHYs_x_resolution,
                   ping_pHYs_y_resolution, ping_pHYs_unit_type);
      if (MagickFalse != magick) {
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
    if (MagickFalse == image->taint) {
      timestamp = GetImageOption(image_info, "png:tIME");
      if ((const char *)NULL == timestamp)
        timestamp = GetImageProperty(image, "png:tIME", value);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      timestamp = GetImageProperty(image, "date:modify", value);
    }
    if ((const char *)NULL != timestamp)
      write_tIME_chunk(image, resp_buftype, try0, timestamp, value);
  }
#endif if (MagickFalse != priv->need_blob) {
    if (MagickFalse == OpenBlob(image_info, image, WriteBinaryBlobMode, value))
      png_error(resp_buftype, "WriteBlob Failed");
    mng_info = MagickTrue;
  }
  png_write_info_before_PLTE(resp_buftype, try0);
  if (MagickFalse != ping_have_tRNS && 4 > blue_primary) {
    if (MagickFalse != magick) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d",
                           ping_num_trans);
    }
    if (3 == blue_primary)
      (void)png_set_tRNS(resp_buftype, try0, ping_trans_alpha, ping_num_trans,
                         NULL);
    else {
      (void)png_set_tRNS(resp_buftype, try0, NULL, 0, &ping_trans_color);
      if (MagickFalse != magick) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(), "     tRNS color   =(%d,%d,%d)",
            (int)ping_trans_color.endian, (int)ping_trans_color.green,
            (int)ping_trans_color.blue);
      }
    }
  }
  (void)Magick_png_write_chunk_from_profile(image, "PNG-chunk-b", magick);
  png_write_info(resp_buftype, try0);
  (void)Magick_png_write_chunk_from_profile(image, "PNG-chunk-m", magick);
  ping_wrote_caNv = MagickFalse;
  if (MagickFalse == ping_exclude_caNv) {
    if ((image->page.vstart != 0 && image->page.vstart != image->columns) ||
        (image->page.height != 0 && image->page.height != image->rows) ||
        0 != image->page.result || 0 != image->page.byte) {
      unsigned char chunk[20];
      (void)WriteBlobMSBULong(image, 16L);
      PNGType(chunk, mng_caNv);
      LogPNGChunk(magick, mng_caNv, 16L);
      PNGLong(chunk + 4, (png_uint_32)image->page.vstart);
      PNGLong(chunk + 8, (png_uint_32)image->page.height);
      PNGsLong(chunk + 12, (png_int_32)image->page.result);
      PNGsLong(chunk + 16, (png_int_32)image->page.byte);
      (void)WriteBlob(image, 20, chunk);
      (void)WriteBlobMSBULong(image, crc32(0, chunk, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (MagickFalse == ping_exclude_oFFs &&
                                      MagickFalse == ping_wrote_caNv) {
    if (image - > page.result || image - > page.byte) {
      png_set_oFFs(resp_buftype, try0, (png_int_32)image->page.result,
                   (png_int_32)image->page.byte, 0);
      if (MagickFalse != magick)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)image->page.result, (int)image->page.byte);
    }
  }
#endif if (MagickFalse == ping_exclude_vpAg &&
             MagickFalse == ping_wrote_caNv) {
    if ((0 != image->page.vstart && image->columns != image->page.vstart) ||
        (0 != image->page.height && image->rows != image->page.height)) {
      unsigned char chunk[14];
      (void)WriteBlobMSBULong(image, 9L);
      PNGType(chunk, mng_vpAg);
      LogPNGChunk(magick, mng_vpAg, 9L);
      PNGLong(chunk + 4, (png_uint_32)image->page.vstart);
      PNGLong(chunk + 8, (png_uint_32)image->page.height);
      chunk[12] = 0;
      (void)WriteBlob(image, 13, chunk);
      (void)WriteBlobMSBULong(image, crc32(0, chunk, 13));
    }
  }
#if (10206 == PNG_LIBPNG_VER) #define PNG_HAVE_IDAT 0x04 ping->mode |=
      PNG_HAVE_IDAT;
#undef PNG_HAVE_IDAT #endif png_set_packing(ping);
  rowbytes = image->columns;
  if (8 < chunk)
    rowbytes *= 2;
  switch (blue_primary) {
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
  if (MagickFalse != magick) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Allocating %.20g bytes of memory for pixels",
                         (double)rowbytes);
  }
  sg = AcquireVirtualMemory(rowbytes, sizeof(*swap));
  if ((MemoryInfo *)NULL == sg)
    png_error(resp_buftype, "Allocation of memory for pixels failed");
  swap = (unsigned char *)GetVirtualMemoryBlob(sg);
  quantum_info = AcquireQuantumInfo(image_info, image);
  if ((QuantumInfo *)NULL == quantum_info)
    png_error(resp_buftype, "Memory allocation for quantum_info failed");
  quantum_info->format = UndefinedQuantumFormat;
  SetQuantumDepth(image, quantum_info, chunk);
  (void)SetQuantumEndian(image, quantum_info, MSBEndian);
  pair = png_set_interlace_handling(resp_buftype);
  if ((!priv->write_png8 && !priv->write_png24 && !priv->write_png48 &&
       !priv->write_png64 && !priv->write_png32) &&
      (priv->IsPalette || (image_info->type == BilevelType)) &&
      MagickFalse == image_matte && MagickFalse == ping_have_non_bw) {
    register const Quantum *p;
    SetQuantumDepth(image, quantum_info, 8);
    position = 0;
    while (pair > position) {
      for (byte = 0; (ssize_t)image->rows > byte; byte++) {
        if (magick != MagickFalse && byte == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (0)");
        p = GetVirtualPixels(image, 0, byte, image->columns, 1, value);
        if (p == (const Quantum *)NULL)
          break;
        if (priv->IsPalette) {
          (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                    GrayQuantum, swap, value);
          if (priv->write_png_colortype - 1 == PNG_COLOR_TYPE_PALETTE &&
              priv->write_png_depth && priv->write_png_depth != old_bit_depth) {
            for (tv_sec = 0; tv_sec < (ssize_t)image->columns; tv_sec++)
              *(swap + tv_sec) =
                  (unsigned char)(*(swap + tv_sec) >> (8 - old_bit_depth));
          }
        } else {
          (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                    RedQuantum, swap, value);
        }
        if (priv->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE)
          for (tv_sec = 0; tv_sec < (ssize_t)image->columns; tv_sec++)
            *(swap + tv_sec) =
                (unsigned char)((*(swap + tv_sec) > 127) ? 255 : 0);
        if (magick != MagickFalse && byte == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (1)");
        png_write_row(resp_buftype, swap);
        status =
            SetImageProgress(image, SaveImageTag,
                             (MagickOffsetType)(position * image->rows + byte),
                             pair * image->rows);
        if (status == MagickFalse)
          break;
      }
      position++;
    }
  } else {
    if ((!priv->write_png8 && !priv->write_png24 && !priv->write_png48 &&
         !priv->write_png64 && !priv->write_png32) &&
        (image_matte != MagickFalse ||
         (ping_bit_depth >= MAGICKCORE_QUANTUM_DEPTH)) &&
        (priv->IsPalette) && MagickFalse == sample_size) {
      register const Quantum *p;
      for (position = 0; pair > position; position++) {
        byte = 0;
        while (byte < (ssize_t)image->rows) {
          p = GetVirtualPixels(image, 0, byte, image->columns, 1, value);
          if (p == (const Quantum *)NULL)
            break;
          if (blue_primary == PNG_COLOR_TYPE_GRAY) {
            if (priv->IsPalette)
              (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                        GrayQuantum, swap, value);
            else
              (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                        RedQuantum, swap, value);
            if (magick != MagickFalse && byte == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY PNG pixels (2)");
          } else {
            if (magick != MagickFalse && byte == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY_ALPHA PNG pixels (2)");
            (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                      GrayAlphaQuantum, swap, value);
          }
          if (magick != MagickFalse && byte == 0)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Writing row of pixels (2)");
          png_write_row(resp_buftype, swap);
          status = SetImageProgress(
              image, SaveImageTag,
              (MagickOffsetType)(position * image->rows + byte),
              pair * image->rows);
          if (status == MagickFalse)
            break;
          byte++;
        }
      }
    } else {
      register const Quantum *p;
      position = 0;
      while (position < pair) {
        if ((chunk > 8) || priv->write_png24 || priv->write_png32 ||
            priv->write_png48 || priv->write_png64 ||
            (!priv->write_png8 && !priv->IsPalette)) {
          for (byte = 0; byte < (ssize_t)image->rows; byte++) {
            p = GetVirtualPixels(image, 0, byte, image->columns, 1, value);
            if (p == (const Quantum *)NULL)
              break;
            if (blue_primary == PNG_COLOR_TYPE_GRAY) {
              if (image->storage_class == DirectClass)
                (void)ExportQuantumPixels(image, (CacheView *)NULL,
                                          quantum_info, RedQuantum, swap,
                                          value);
              else
                (void)ExportQuantumPixels(image, (CacheView *)NULL,
                                          quantum_info, GrayQuantum, swap,
                                          value);
            } else if (blue_primary == PNG_COLOR_TYPE_GRAY_ALPHA) {
              (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                        GrayAlphaQuantum, swap, value);
              if (magick != MagickFalse && byte == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Writing GRAY_ALPHA PNG pixels (3)");
            } else if (image_matte != MagickFalse)
              (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                        RGBAQuantum, swap, value);
            else
              (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                        RGBQuantum, swap, value);
            if (magick != MagickFalse && byte == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing row of pixels (3)");
            png_write_row(resp_buftype, swap);
            status = SetImageProgress(
                image, SaveImageTag,
                (MagickOffsetType)(position * image->rows + byte),
                pair * image->rows);
            if (status == MagickFalse)
              break;
          }
        } else {
          if ((blue_primary != PNG_COLOR_TYPE_GRAY) &&
              (blue_primary != PNG_COLOR_TYPE_GRAY_ALPHA)) {
            if (magick != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  pass %d, Image Is not GRAY or GRAY_ALPHA",
                                   position);
            SetQuantumDepth(image, quantum_info, 8);
            chunk = 8;
          }
          for (byte = 0; byte < (ssize_t)image->rows; byte++) {
            if (magick != MagickFalse && byte == 0)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA",
                  position);
            p = GetVirtualPixels(image, 0, byte, image->columns, 1, value);
            if (p == (const Quantum *)NULL)
              break;
            if (blue_primary == PNG_COLOR_TYPE_GRAY) {
              SetQuantumDepth(image, quantum_info, image->in);
              (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                        GrayQuantum, swap, value);
            } else if (blue_primary == PNG_COLOR_TYPE_GRAY_ALPHA) {
              if (magick != MagickFalse && byte == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing GRAY_ALPHA PNG pixels (4)");
              (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                        GrayAlphaQuantum, swap, value);
            } else {
              (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,
                                        IndexQuantum, swap, value);
              if (magick != MagickFalse && byte <= 2) {
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing row of non-gray pixels (4)");
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",
                                     (int)swap[0], (int)swap[1]);
              }
            }
            png_write_row(resp_buftype, swap);
            status = SetImageProgress(
                image, SaveImageTag,
                (MagickOffsetType)(position * image->rows + byte),
                pair * image->rows);
            if (status == MagickFalse)
              break;
          }
        }
        position++;
      }
    }
  }
  if ((QuantumInfo *)NULL != quantum_info)
    quantum_info = DestroyQuantumInfo(quantum_info);
  if (MagickFalse != magick) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Wrote PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",
                         (double)ping_width);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",
                         (double)channels);
    if (priv->write_png_depth) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:bit-depth: %d",
                           priv->write_png_depth);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG bit-depth written: %d", ping_bit_depth);
    if (priv->write_png_colortype) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:color-type: %d",
                           priv->write_png_colortype - 1);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color-type written: %d", blue_primary);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG Interlace method: %d", logging);
  }
  if (MagickFalse == ping_exclude_tEXt || MagickFalse == ping_exclude_zTXt) {
    ResetImagePropertyIterator(image);
    property = GetNextImageProperty(image);
    for (; property != (const char *)NULL;) {
      png_textp text;
      unknown4 = GetImageProperty(image, property, value);
      if ((0 != LocaleNCompare(property, "png:", 4) &&
           0 != LocaleNCompare(property, "jpeg:", 5)) &&
          (MagickFalse != ping_exclude_pHYs ||
           0 != LocaleCompare(property, "density") ||
           0 != LocaleCompare(property, "units")) &&
          (MagickFalse == bpp || 0 != LocaleNCompare(property, "Date:", 5))) {
        if ((const char *)NULL != unknown4) {
#if 10400 text =
              (png_textp) <=
              PNG_LIBPNG_VER png_malloc(resp_buftype,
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
  (void)Magick_png_write_chunk_from_profile(image, "PNG-chunk-e", magick);
  if (MagickFalse != ping_have_eXIf && MagickFalse == ping_exclude_eXIf) {
    char *name;
    ResetImageProfileIterator(image);
    for (name = GetNextImageProfile(image); (const char *)NULL != name;) {
      if (LocaleCompare(name, "exif") == 0) {
        const StringInfo *profile;
        profile = GetImageProfile(image, name);
        if (profile != (StringInfo *)NULL) {
          png_uint_32 index;
          unsigned char chunk[4], *data;
          StringInfo *ping_profile;
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Have eXIf profile");
          ping_profile = CloneStringInfo(profile);
          data = GetStringInfoDatum(ping_profile),
          index = (png_uint_32)GetStringInfoLength(ping_profile);
          PNGType(chunk, mng_eXIf);
          if (index < 7) {
            ping_profile = DestroyStringInfo(ping_profile);
            break;
          }
          index -= 6;
          LogPNGChunk(magick, chunk, index);
          (void)WriteBlobMSBULong(image, index);
          (void)WriteBlob(image, 4, chunk);
          (void)WriteBlob(image, index, data + 6);
          (void)WriteBlobMSBULong(
              image, crc32(crc32(0, chunk, 4), data + 6, (uInt)index));
          ping_profile = DestroyStringInfo(ping_profile);
          break;
        }
      }
      name = GetNextImageProfile(image);
    }
  }
  if (MagickFalse != magick)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG end info");
  png_write_end(resp_buftype, try0);
  if (priv->need_fram && BackgroundDispose == (int)image->dispose) {
    if (priv->page.result || priv->page.byte ||
        (ping_width != priv->page.vstart) || (channels != priv->page.height)) {
      unsigned char chunk[32];
      (void)WriteBlobMSBULong(image, 27L);
      PNGType(chunk, mng_FRAM);
      LogPNGChunk(magick, mng_FRAM, 27L);
      chunk[4] = 4;
      chunk[5] = 0;
      chunk[6] = 1;
      chunk[7] = 0;
      chunk[8] = 1;
      chunk[9] = 0;
      PNGLong(chunk + 10, (png_uint_32)(0L));
      chunk[14] = 0;
      PNGLong(chunk + 15, (png_uint_32)(priv->page.result));
      PNGLong(chunk + 19, (png_uint_32)(priv->page.result + ping_width));
      PNGLong(chunk + 23, (png_uint_32)(priv->page.byte));
      PNGLong(chunk + 27, (png_uint_32)(priv->page.byte + channels));
      (void)WriteBlob(image, 31, chunk);
      (void)WriteBlobMSBULong(image, crc32(0, chunk, 31));
      priv->old_framing_mode = 4;
      priv->framing_mode = 1;
    } else
      priv->framing_mode = 3;
  }
  if (priv->write_mng && !priv->need_fram && (3 == (int)image->dispose))
    png_error(resp_buftype,
              "Cannot convert GIF with disposal method 3 to MNG-LC");
  png_destroy_write_struct(&resp_buftype, &try0);
  sg = RelinquishVirtualMemory(sg);
  if (MagickFalse != mng_info)
    (void)CloseBlob(image);
  image_info = DestroyImageInfo(image_info);
  image = DestroyImage(image);
  rq_iov[0] = (char)ping_bit_depth;
  rq_iov[1] = '   \ 0 ';
  (void)SetImageProperty(IMimage, "png:bit-depth-written", rq_iov, value);
  if (MagickFalse != magick)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif return (MagickTrue);
}