static MagickBooleanType WriteOnePNGImage(MngInfo *p_cp,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage,
                                          ExceptionInfo *exception) {
  char im_vers[32], swap[32], libpng_vers[32], ref[32], zlib_vers[32];
  Image *y1;
  ImageInfo *avail_in;
  char u[2];
  const char *cp, *image, *shift;
  const StringInfo *one;
  int source, tc, ping_wrote_caNv;
  png_byte arg[256];
  png_color old[257];
  png_color_16 mod, found;
  png_info *rows;
  png_struct *stream;
  png_uint_32 tile_width, namelen;
  ssize_t repeat;
  MagickBooleanType len, byte, rest, m, n, alpha, pages, ping_have_PLTE,
      ping_have_bKGD, ping_have_eXIf, ping_have_iCCP, ping_have_pHYs,
      ping_have_sRGB, ping_have_tRNS, ping_exclude_bKGD, ping_exclude_cHRM,
      ping_exclude_date, /* ping_exclude_EXIF, */ ping_exclude_eXIf,
      ping_exclude_gAMA, ping_exclude_iCCP,
      /* ping_exclude_iTXt, */ ping_exclude_oFFs, ping_exclude_pHYs,
      ping_exclude_sRGB, ping_exclude_tEXt, ping_exclude_tIME,
      /* ping_exclude_tRNS, */ ping_exclude_vpAg, ping_exclude_caNv,
      ping_exclude_zCCP, /* hex-encoded iCCP */ ping_exclude_zTXt,
      ping_preserve_colormap, ping_preserve_iCCP, copy, length, success, field,
      min;
  MemoryInfo *volatile off;
  QuantumInfo *table_id;
  PNGErrorInfo start_class;
  register ssize_t white_point, __user;
  unsigned char *ping_pixels;
  volatile int endp, node, mng_info, ping_interlace_method,
      ping_compression_method, target, ch;
  volatile size_t offs, suffix_len;
  size_t needle, scale, seg;
  int x0, minlen, prchind, pmt, row, ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  byte = LogMagickEvent(CoderEvent, GetMagickModule(),
                        "  Enter WriteOnePNGImage()");
  y1 = CloneImage(IMimage, 0, 0, MagickFalse, exception);
  if (y1 == (Image *)NULL)
    return (MagickFalse);
  avail_in = (ImageInfo *)CloneImageInfo(IMimage_info);
  if (avail_in == (ImageInfo *)NULL)
    ThrowWriterException(
        ResourceLimitError,
        "MemoryAllocationFailed"); /* Define these outside of the following "if
                                    * logging()" block so they will show in
                                    * debuggers.
                                    */
  *im_vers = '\0';
  (void)ConcatenateMagickString(im_vers, MagickLibVersionText,
                                MagickPathExtent);
  (void)ConcatenateMagickString(im_vers, MagickLibAddendum, MagickPathExtent);
  *libpng_vers = '\0';
  (void)ConcatenateMagickString(libpng_vers, PNG_LIBPNG_VER_STRING, 32);
  *swap = '\0';
  (void)ConcatenateMagickString(swap, png_get_libpng_ver(NULL), 32);
  *zlib_vers = '\0';
  (void)ConcatenateMagickString(zlib_vers, ZLIB_VERSION, 32);
  *ref = '\0';
  (void)ConcatenateMagickString(ref, zlib_version, 32);
  if (byte != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", im_vers);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", libpng_vers);
    if (LocaleCompare(libpng_vers, swap) != 0) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", swap);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", zlib_vers);
    if (LocaleCompare(zlib_vers, ref) != 0) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", ref);
    }
  } /* Initialize some stuff */
  node = 0, mng_info = 0, ping_interlace_method = 0,
  ping_compression_method = 0, target = 0, ch = 0;
  mod.base = 0;
  mod.port = 0;
  mod.l_tcp = 0;
  mod.opt = 0;
  mod.rv = 0;
  found.base = 0;
  found.port = 0;
  found.l_tcp = 0;
  found.opt = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  m = MagickFalse;
  n = MagickFalse;
  alpha = MagickTrue;
  pages = MagickTrue;
  ping_have_PLTE = MagickFalse;
  ping_have_bKGD = MagickFalse;
  ping_have_eXIf = MagickTrue;
  ping_have_iCCP = MagickFalse;
  ping_have_pHYs = MagickFalse;
  ping_have_sRGB = MagickFalse;
  ping_have_tRNS = MagickFalse;
  ping_exclude_bKGD = p_cp->ping_exclude_bKGD;
  ping_exclude_caNv = p_cp->ping_exclude_caNv;
  ping_exclude_cHRM = p_cp->ping_exclude_cHRM;
  ping_exclude_date = p_cp->ping_exclude_date;
  ping_exclude_eXIf = p_cp->ping_exclude_eXIf;
  ping_exclude_gAMA = p_cp->ping_exclude_gAMA;
  ping_exclude_iCCP = p_cp->ping_exclude_iCCP; /* ping_exclude_iTXt=mng_info->ping_exclude_iTXt;
                                                */
  ping_exclude_oFFs = p_cp->ping_exclude_oFFs;
  ping_exclude_pHYs = p_cp->ping_exclude_pHYs;
  ping_exclude_sRGB = p_cp->ping_exclude_sRGB;
  ping_exclude_tEXt = p_cp->ping_exclude_tEXt;
  ping_exclude_tIME = p_cp->ping_exclude_tIME; /* ping_exclude_tRNS=mng_info->ping_exclude_tRNS;
                                                */
  ping_exclude_vpAg = p_cp->ping_exclude_vpAg;
  ping_exclude_zCCP = p_cp->ping_exclude_zCCP; /* hex-encoded iCCP in zTXt */
  ping_exclude_zTXt = p_cp->ping_exclude_zTXt;
  ping_preserve_colormap = p_cp->ping_preserve_colormap;
  ping_preserve_iCCP = p_cp->ping_preserve_iCCP;
  copy = MagickFalse; /* Recognize the ICC sRGB profile and convert it to the
                       * sRGB chunk, i.e., eliminate the ICC profile and set
                       * image->rendering_intent. Note that this will not
                       * involve any changes to the actual pixels but merely
                       * passes information to applications that read the
                       * resulting PNG image.
                       *
                       * To do: recognize other variants of the sRGB profile,
                       * using the CRC to verify all recognized variants
                       * including the 7 already known.
                       *
                       * Work around libpng16+ rejecting some "known invalid
                       * sRGB profiles".
                       *
                       * Use something other than image->rendering_intent to
                       * record the fact that the sRGB profile was found.
                       *
                       * Record the ICC version (currently v2 or v4) of the
                       * incoming sRGB ICC profile.  Record the Blackpoint
                       * Compensation, if any.
                       */
  if (ping_exclude_sRGB == MagickFalse && ping_preserve_iCCP == MagickFalse) {
    char *cp;
    const StringInfo *one;
    ResetImageProfileIterator(y1);
    for (cp = GetNextImageProfile(y1); cp != (const char *)NULL;) {
      one = GetImageProfile(y1, cp);
      if (one != (StringInfo *)NULL) {
        if ((LocaleCompare(cp, "ICC") == 0) ||
            (LocaleCompare(cp, "ICM") == 0)) {
          int argv, rowbytes = 0;
          png_uint_32 uc, code = 0;
          unsigned char *zalloc;
          uc = (png_uint_32)GetStringInfoLength(one);
          for (argv = 0; sRGB_info[argv].len > 0; argv++) {
            if (uc == sRGB_info[argv].len) {
              if (rowbytes == 0) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)uc);
                zalloc = GetStringInfoDatum(one);
                code = crc32(0, zalloc, uc);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x", (unsigned int)code);
                rowbytes++;
              }
              if (code == sRGB_info[argv].crc) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[argv].intent));
                if (y1->rendering_intent == UndefinedIntent) {
                  y1->rendering_intent =
                      Magick_RenderingIntent_from_PNG_RenderingIntent(
                          sRGB_info[argv].intent);
                }
                ping_exclude_iCCP = MagickTrue;
                ping_exclude_zCCP = MagickTrue;
                ping_have_sRGB = MagickTrue;
                break;
              }
            }
          }
          if (sRGB_info[argv].len == 0)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)uc);
        }
      }
      cp = GetNextImageProfile(y1);
    }
  }
  prchind = 0;
  pmt = 0;
  row = 0;
  if (byte != MagickFalse) {
    if (y1->storage_class == UndefinedClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=UndefinedClass");
    if (y1->storage_class == DirectClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=DirectClass");
    if (y1->storage_class == PseudoClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=PseudoClass");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         y1->taint ? "    image->taint=MagickTrue"
                                   : "    image->taint=MagickFalse");
  }
  if (y1->storage_class == PseudoClass &&
      (p_cp->write_png8 || p_cp->write_png24 || p_cp->write_png32 ||
       p_cp->write_png48 || p_cp->write_png64 ||
       (p_cp->write_png_colortype != 1 && p_cp->write_png_colortype != 5))) {
    (void)SyncImage(y1, exception);
    y1->storage_class = DirectClass;
  }
  if (ping_preserve_colormap == MagickFalse) {
    if (y1->storage_class != PseudoClass &&
        y1->bits_per_pixel !=
            NULL) { /* Free the bogus colormap; it can cause trouble later */
      if (byte != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(y1->bits_per_pixel);
      y1->bits_per_pixel = NULL;
    }
  }
  if (IssRGBCompatibleColorspace(y1->colorspace) == MagickFalse)
    (void)TransformImageColorspace(y1, sRGBColorspace, exception); /*
Sometimes we get PseudoClass images whose RGB values don't match
the colors in the colormap.  This code syncs the RGB values.
*/
  if (y1->depth <= 8 && y1->taint && y1->storage_class == PseudoClass)
    (void)SyncImage(y1, exception);
#if (MAGICKCORE_QUANTUM_DEPTH == 8) if (y1->depth > 8) {
    if (byte != MagickFalse)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    y1->depth = 8;
  }
#endif /* Respect the -depth option */ if (y1->depth < 4) {
    register Quantum *dev;
    if (y1->depth > 2) { /* Scale to 4-bit */
      LBR04PacketRGBO(y1->background_color);
      for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
        dev = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
        if (dev == (Quantum *)NULL)
          break;
        for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
          LBR04PixelRGBA(dev);
          dev += GetPixelChannels(y1);
        }
        if (SyncAuthenticPixels(y1, exception) == MagickFalse)
          break;
      }
      if (y1->storage_class == PseudoClass && y1->bits_per_pixel != NULL) {
        for (white_point = 0; white_point < (ssize_t)y1->colors;
             white_point++) {
          LBR04PacketRGBO(y1->bits_per_pixel[white_point]);
        }
      }
    } else if (y1->depth > 1) { /* Scale to 2-bit */
      LBR02PacketRGBO(y1->background_color);
      for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
        dev = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
        if (dev == (Quantum *)NULL)
          break;
        for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
          LBR02PixelRGBA(dev);
          dev += GetPixelChannels(y1);
        }
        if (SyncAuthenticPixels(y1, exception) == MagickFalse)
          break;
      }
      if (y1->storage_class == PseudoClass && y1->bits_per_pixel != NULL) {
        for (white_point = 0; white_point < (ssize_t)y1->colors;
             white_point++) {
          LBR02PacketRGBO(y1->bits_per_pixel[white_point]);
        }
      }
    } else { /* Scale to 1-bit */
      LBR01PacketRGBO(y1->background_color);
      for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
        dev = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
        if (dev == (Quantum *)NULL)
          break;
        for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
          LBR01PixelRGBA(dev);
          dev += GetPixelChannels(y1);
        }
        if (SyncAuthenticPixels(y1, exception) == MagickFalse)
          break;
      }
      if (y1->storage_class == PseudoClass && y1->bits_per_pixel != NULL) {
        for (white_point = 0; white_point < (ssize_t)y1->colors;
             white_point++) {
          LBR01PacketRGBO(y1->bits_per_pixel[white_point]);
        }
      }
    }
  } /* To do: set to next higher multiple of 8 */
  if (y1->depth < 8)
    y1->depth = 8;
#if (MAGICKCORE_QUANTUM_DEPTH > 16) /* PNG does not handle depths greater than
                                       * 16 so reduce it even if lossy
                                       */
      if (y1->depth > 8) y1->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH >
              8) if (y1->depth > 8) { /* To do: fill low byte properly */
    y1->depth = 16;
  }
  if (y1->depth == 16 && p_cp->write_png_depth != 16)
    if (p_cp->write_png8 || LosslessReduceDepthOK(y1, exception) != MagickFalse)
      y1->depth = 8;
#endif endp = (int)y1->colors;
  prchind = (int)y1->colors;
  row = 0;
  pmt = 0;
  if (p_cp->write_png_colortype &&
      (p_cp->write_png_colortype > 4 ||
       (p_cp->write_png_depth >= 8 && p_cp->write_png_colortype < 4 &&
        y1->alpha_trait ==
            UndefinedPixelTrait))) { /* Avoid the expensive BUILD_PALETTE
                                      * operation if we're sure that we are not
                                      * going to need the result.
                                      */
    if (p_cp->write_png_colortype == 1 || p_cp->write_png_colortype == 5)
      alpha = MagickFalse;
    if (y1->alpha_trait != UndefinedPixelTrait) {
      row = 2;
      pmt = 1;
    }
  }
  if (p_cp->write_png_colortype <
      7) { /* BUILD_PALETTE
            *
            * Normally we run this just once, but in the case of writing PNG8
            * we reduce the transparency to binary and run again, then if there
            * are still too many colors we reduce to a simple 4-4-4-1, then
            * 3-3-3-1 RGBA palette and run again, and then to a simple 3-3-2-1
            * RGBA palette.  Then (To do) we take care of a final reduction that
            * is only needed if there are still 256 colors present and one of
            * them has both transparent and opaque instances.
            */
    success = MagickFalse;
    field = MagickFalse;
    min = MagickFalse;
    for (x0 = 0; x0 < 6;
         x0++) { /*
                  * Sometimes we get DirectClass images that have 256 colors or
                  * fewer. This code will build a colormap.
                  *
                  * Also, sometimes we get PseudoClass images with an
                  * out-of-date colormap.  This code will replace the colormap
                  * with a new one. Sometimes we get PseudoClass images that
                  * have more than 256 colors. This code will delete the
                  * colormap and change the image to DirectClass.
                  *
                  * If image->alpha_trait is MagickFalse, we ignore the alpha
                  * channel even though it sometimes contains left-over
                  * non-opaque values.
                  *
                  * Also we gather some information (number of opaque,
                  * transparent, and semitransparent pixels, and whether the
                  * image has any non-gray pixels or only black-and-white
                  * pixels) that we might need later.
                  *
                  * Even if the user wants to force GrayAlpha or RGBA (colortype
                  * 4 or 6) we need to check for bogus non-opaque values, at
                  * least.
                  */
      int link_shdr;
      PixelInfo value[260], semitransparent[260], result[260];
      register const Quantum *u;
      register Quantum *pool, *dev;
      if (byte != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (byte != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g", (double)y1->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g", (double)y1->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)y1->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g", (double)y1->depth);
        if (y1->storage_class == PseudoClass && y1->bits_per_pixel != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          for (white_point = 0; white_point < 256; white_point++) {
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                (int)white_point, (int)y1->bits_per_pixel[white_point].base,
                (int)y1->bits_per_pixel[white_point].port,
                (int)y1->bits_per_pixel[white_point].l_tcp,
                (int)y1->bits_per_pixel[white_point].obj);
          }
          for (white_point = y1->colors - 10; white_point < (ssize_t)y1->colors;
               white_point++) {
            if (white_point > 255) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                  (int)white_point, (int)y1->bits_per_pixel[white_point].base,
                  (int)y1->bits_per_pixel[white_point].port,
                  (int)y1->bits_per_pixel[white_point].l_tcp,
                  (int)y1->bits_per_pixel[white_point].obj);
            }
          }
        }
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)y1->colors);
        if (y1->colors == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        (zero means unknown)");
        if (ping_preserve_colormap == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Regenerate the colormap");
      }
      endp = 0;
      prchind = 0;
      pmt = 0;
      row = 0;
      for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
        pool = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
        if (pool == (Quantum *)NULL)
          break;
        for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
          if (y1->alpha_trait == UndefinedPixelTrait ||
              GetPixelAlpha(y1, pool) == OpaqueAlpha) {
            if (prchind < 259) {
              if (prchind == 0) {
                GetPixelInfoPixel(y1, pool, value);
                value[0].obj = OpaqueAlpha;
                prchind = 1;
              }
              for (white_point = 0; white_point < (ssize_t)prchind;
                   white_point++) {
                if (Magick_png_color_equal(y1, pool, value + white_point))
                  break;
              }
              if (white_point == (ssize_t)prchind && prchind < 259) {
                prchind++;
                GetPixelInfoPixel(y1, pool, value + white_point);
                value[white_point].obj = OpaqueAlpha;
              }
            }
          } else if (GetPixelAlpha(y1, pool) == TransparentAlpha) {
            if (row < 259) {
              if (row == 0) {
                GetPixelInfoPixel(y1, pool, result);
                found.base = (unsigned short)GetPixelRed(y1, pool);
                found.port = (unsigned short)GetPixelGreen(y1, pool);
                found.l_tcp = (unsigned short)GetPixelBlue(y1, pool);
                found.opt = (unsigned short)GetPixelGray(y1, pool);
                row = 1;
              }
              for (white_point = 0; white_point < (ssize_t)row; white_point++) {
                if (Magick_png_color_equal(y1, pool, result + white_point))
                  break;
              }
              if (white_point == (ssize_t)row && row < 259) {
                row++;
                GetPixelInfoPixel(y1, pool, result + white_point);
              }
            }
          } else {
            if (pmt < 259) {
              if (pmt == 0) {
                GetPixelInfoPixel(y1, pool, semitransparent);
                pmt = 1;
              }
              for (white_point = 0; white_point < (ssize_t)pmt; white_point++) {
                if (Magick_png_color_equal(y1, pool,
                                           semitransparent + white_point) &&
                    GetPixelAlpha(y1, pool) == semitransparent[white_point].obj)
                  break;
              }
              if (white_point == (ssize_t)pmt && pmt < 259) {
                pmt++;
                GetPixelInfoPixel(y1, pool, semitransparent + white_point);
              }
            }
          }
          pool += GetPixelChannels(y1);
        }
      }
      if (p_cp->write_png8 == MagickFalse &&
          ping_exclude_bKGD ==
              MagickFalse) { /* Add the background color to the palette, if it
                              * isn't already there.
                              */
        if (byte != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)y1->background_color.base,
                               (int)y1->background_color.port,
                               (int)y1->background_color.l_tcp);
        }
        for (white_point = 0; white_point < prchind; white_point++) {
          if (value[white_point].base == y1->background_color.base &&
              value[white_point].port == y1->background_color.port &&
              value[white_point].l_tcp == y1->background_color.l_tcp)
            break;
        }
        if (prchind < 259 && white_point == prchind) {
          value[white_point] = y1->background_color;
          mod.rv = white_point;
          prchind++;
          if (byte != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d",
                                 (int)white_point);
          }
        } else if (byte != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      endp = prchind + row + pmt;
      if (byte != MagickFalse) {
        if (endp > 256)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", endp);
      }
      if (ping_preserve_colormap != MagickFalse)
        break;
      if (p_cp->write_png_colortype != 7) /* We won't need this info */ {
        alpha = MagickFalse;
        pages = MagickFalse;
        if (IssRGBCompatibleColorspace(y1->colorspace) == MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          alpha = MagickTrue;
          pages = MagickTrue;
        }
        if (endp > 256) {
          for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
            pool = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
            if (pool == (Quantum *)NULL)
              break;
            u = pool;
            for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
              if (GetPixelRed(y1, u) != GetPixelGreen(y1, u) ||
                  GetPixelRed(y1, u) != GetPixelBlue(y1, u)) {
                alpha = MagickTrue;
                pages = MagickTrue;
                break;
              }
              u += GetPixelChannels(y1);
            }
            if (alpha != MagickFalse)
              break; /* Worst case is black-and-white; we are looking at every
                      * pixel twice.
                      */
            if (pages == MagickFalse) {
              u = pool;
              for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
                if (GetPixelRed(y1, u) != 0 &&
                    GetPixelRed(y1, u) != QuantumRange) {
                  pages = MagickTrue;
                  break;
                }
                u += GetPixelChannels(y1);
              }
            }
          }
        }
      }
      if (endp < 257) {
        PixelInfo bits_per_pixel[260]; /*
                                        * Initialize image colormap.
                                        */
        if (byte != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      Sort the new colormap"); /* Sort palette, transparent first
                                               */
        ;
        link_shdr = 0;
        for (white_point = 0; white_point < row; white_point++)
          bits_per_pixel[link_shdr++] = result[white_point];
        for (white_point = 0; white_point < pmt; white_point++)
          bits_per_pixel[link_shdr++] = semitransparent[white_point];
        for (white_point = 0; white_point < prchind; white_point++)
          bits_per_pixel[link_shdr++] = value[white_point];
        mod.rv +=
            (row +
             pmt); /* image_colors < 257; search the colormap instead of the
                    * pixels to get ping_have_color and ping_have_non_bw
                    */
        for (white_point = 0; white_point < link_shdr; white_point++) {
          if (alpha == MagickFalse) {
            if (bits_per_pixel[white_point].base !=
                    bits_per_pixel[white_point].port ||
                bits_per_pixel[white_point].base !=
                    bits_per_pixel[white_point].l_tcp) {
              alpha = MagickTrue;
              pages = MagickTrue;
              break;
            }
          }
          if (pages == MagickFalse) {
            if (bits_per_pixel[white_point].base != 0 &&
                bits_per_pixel[white_point].base != QuantumRange)
              pages = MagickTrue;
          }
        }
        if ((p_cp->ping_exclude_tRNS == MagickFalse ||
             (row == 0 && pmt == 0)) &&
            (((p_cp->write_png_colortype - 1) == PNG_COLOR_TYPE_PALETTE) ||
             (p_cp->write_png_colortype == 0))) {
          if (byte != MagickFalse) {
            if (link_shdr != (ssize_t)endp)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match", endp,
                  link_shdr);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          y1->colors = endp;
          if (AcquireImageColormap(y1, endp, exception) == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (white_point = 0; white_point < (ssize_t)endp; white_point++)
            y1->bits_per_pixel[white_point] = bits_per_pixel[white_point];
          if (byte != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)", (int)y1->colors,
                                 endp);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          } /* Sync the pixel indices with the new colormap */
          for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
            pool = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
            if (pool == (Quantum *)NULL)
              break;
            for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
              for (white_point = 0; white_point < (ssize_t)endp;
                   white_point++) {
                if ((y1->alpha_trait == UndefinedPixelTrait ||
                     y1->bits_per_pixel[white_point].obj ==
                         GetPixelAlpha(y1, pool)) &&
                    y1->bits_per_pixel[white_point].base ==
                        GetPixelRed(y1, pool) &&
                    y1->bits_per_pixel[white_point].port ==
                        GetPixelGreen(y1, pool) &&
                    y1->bits_per_pixel[white_point].l_tcp ==
                        GetPixelBlue(y1, pool)) {
                  SetPixelIndex(y1, white_point, pool);
                  break;
                }
              }
              pool += GetPixelChannels(y1);
            }
            if (SyncAuthenticPixels(y1, exception) == MagickFalse)
              break;
          }
        }
      }
      if (byte != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)y1->colors);
        if (y1->bits_per_pixel != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (white_point = 0; white_point < (ssize_t)y1->colors;
               white_point++) {
            if (white_point < 300 || white_point >= (ssize_t)y1->colors - 10) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "       %d     (%d,%d,%d,%d)",
                  (int)white_point, (int)y1->bits_per_pixel[white_point].base,
                  (int)y1->bits_per_pixel[white_point].port,
                  (int)y1->bits_per_pixel[white_point].l_tcp,
                  (int)y1->bits_per_pixel[white_point].obj);
            }
          }
        }
        if (row < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     = %d", row);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     > 256");
        if (prchind < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d", prchind);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (pmt < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d", pmt);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (pages == MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (alpha == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      All pixels and the background are gray");
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      At least one pixel or the background is non-gray");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Exit BUILD_PALETTE:");
      }
      if (p_cp->write_png8 == MagickFalse)
        break; /* Make any reductions necessary for the PNG8 format */
      if (endp <= 256 && endp != 0 && y1->bits_per_pixel != NULL && pmt == 0 &&
          row <= 1)
        break; /* PNG8 can't have semitransparent colors so we threshold the
                * opacity to 0 or OpaqueOpacity, and PNG8 can only have one
                * transparent color so if more than one is transparent we merge
                * them into image->background_color.
                */
      if (pmt != 0 || row > 1) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
          dev = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
          if (dev == (Quantum *)NULL)
            break;
          for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
            if (GetPixelAlpha(y1, dev) < OpaqueAlpha / 2) {
              SetPixelViaPixelInfo(y1, &y1->background_color, dev);
              SetPixelAlpha(y1, TransparentAlpha, dev);
            } else
              SetPixelAlpha(y1, OpaqueAlpha, dev);
            dev += GetPixelChannels(y1);
          }
          if (SyncAuthenticPixels(y1, exception) == MagickFalse)
            break;
          if (endp != 0 && endp <= 256 && y1->bits_per_pixel != NULL)
            for (white_point = 0; white_point < endp; white_point++)
              y1->bits_per_pixel[white_point].obj =
                  (y1->bits_per_pixel[white_point].obj > TransparentAlpha / 2
                       ? TransparentAlpha
                       : OpaqueAlpha);
        }
        continue;
      } /* PNG8 can't have more than 256 colors so we quantize the pixels and
         * background color to the 4-4-4-1, 3-3-3-1 or 3-3-2-1 palette.  If the
         * image is mostly gray, the 4-4-4-1 palette is likely to end up with
         * 256 colors or less.
         */
      if (min == MagickFalse && (endp == 0 || endp > 256)) {
        if (byte != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        min = MagickTrue;
        LBR04PacketRGB(y1->background_color);
        if (byte != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (y1->bits_per_pixel == NULL) {
          for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
            dev = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
            if (dev == (Quantum *)NULL)
              break;
            for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
              if (GetPixelAlpha(y1, dev) == OpaqueAlpha)
                LBR04PixelRGB(dev);
              dev += GetPixelChannels(y1);
            }
            if (SyncAuthenticPixels(y1, exception) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (byte != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          for (white_point = 0; white_point < endp; white_point++) {
            LBR04PacketRGB(y1->bits_per_pixel[white_point]);
          }
        }
        continue;
      }
      if (field == MagickFalse && (endp == 0 || endp > 256)) {
        if (byte != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        field = MagickTrue;
        LBR03PacketRGB(y1->background_color);
        if (byte != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (y1->bits_per_pixel == NULL) {
          for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
            dev = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
            if (dev == (Quantum *)NULL)
              break;
            for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
              if (GetPixelAlpha(y1, dev) == OpaqueAlpha)
                LBR03RGB(dev);
              dev += GetPixelChannels(y1);
            }
            if (SyncAuthenticPixels(y1, exception) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (byte != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (white_point = 0; white_point < endp; white_point++) {
            LBR03PacketRGB(y1->bits_per_pixel[white_point]);
          }
        }
        continue;
      }
      if (success == MagickFalse && (endp == 0 || endp > 256)) {
        if (byte != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        success = MagickTrue; /* Red and green were already done so we only
                               * quantize the blue channel
                               */
        LBR02PacketBlue(y1->background_color);
        if (byte != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (y1->bits_per_pixel == NULL) {
          for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
            dev = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
            if (dev == (Quantum *)NULL)
              break;
            for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
              if (GetPixelAlpha(y1, dev) == OpaqueAlpha)
                LBR02PixelBlue(dev);
              dev += GetPixelChannels(y1);
            }
            if (SyncAuthenticPixels(y1, exception) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (byte != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          for (white_point = 0; white_point < endp; white_point++) {
            LBR02PacketBlue(y1->bits_per_pixel[white_point]);
          }
        }
        continue;
      }
      if (endp == 0 ||
          endp > 256) { /* Take care of special case with 256 opaque colors + 1
                         * transparent color.  We don't need to quantize to
                         * 2-3-2-1; we only need to eliminate one color, so
                         * we'll merge the two darkest red colors (0x49, 0, 0)
                         * -> (0x24, 0, 0).
                         */
        if (byte != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (ScaleQuantumToChar(y1->background_color.base) == 0x49 &&
            ScaleQuantumToChar(y1->background_color.port) == 0x00 &&
            ScaleQuantumToChar(y1->background_color.l_tcp) == 0x00) {
          y1->background_color.base = ScaleCharToQuantum(0x24);
        }
        if (byte != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (y1->bits_per_pixel == NULL) {
          for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
            dev = GetAuthenticPixels(y1, 0, repeat, y1->columns, 1, exception);
            if (dev == (Quantum *)NULL)
              break;
            for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
              if (ScaleQuantumToChar(GetPixelRed(y1, dev)) == 0x49 &&
                  ScaleQuantumToChar(GetPixelGreen(y1, dev)) == 0x00 &&
                  ScaleQuantumToChar(GetPixelBlue(y1, dev)) == 0x00 &&
                  GetPixelAlpha(y1, dev) == OpaqueAlpha) {
                SetPixelRed(y1, ScaleCharToQuantum(0x24), dev);
              }
              dev += GetPixelChannels(y1);
            }
            if (SyncAuthenticPixels(y1, exception) == MagickFalse)
              break;
          }
        } else {
          for (white_point = 0; white_point < endp; white_point++) {
            if (ScaleQuantumToChar(y1->bits_per_pixel[white_point].base) ==
                    0x49 &&
                ScaleQuantumToChar(y1->bits_per_pixel[white_point].port) ==
                    0x00 &&
                ScaleQuantumToChar(y1->bits_per_pixel[white_point].l_tcp) ==
                    0x00) {
              y1->bits_per_pixel[white_point].base = ScaleCharToQuantum(0x24);
            }
          }
        }
      }
    }
  } /* END OF BUILD_PALETTE */ /* If we are excluding the tRNS chunk and there
                                * is transparency, then we must write a
                                * Gray-Alpha (color-type 4) or RGBA (color-type
                                * 6) PNG.
                                */
  if (p_cp->ping_exclude_tRNS != MagickFalse && (row != 0 || pmt != 0)) {
    unsigned int read_property = p_cp->write_png_colortype;
    if (alpha == MagickFalse)
      p_cp->write_png_colortype = 5;
    else
      p_cp->write_png_colortype = 7;
    if (read_property != 0 && p_cp->write_png_colortype != read_property)
      copy = MagickTrue;
  } /* See if cheap transparency is possible.  It is only possible
     * when there is a single transparent color, no semitransparent
     * color, and no opaque color that has the same RGB components
     * as the transparent color.  We only need this information if
     * we are writing a PNG with colortype 0 or 2, and we have not
     * excluded the tRNS chunk.
     */
  if (row == 1 && p_cp->write_png_colortype < 4) {
    n = MagickTrue;
    if (pmt != 0)
      n = MagickFalse;
    else if (endp == 0 || endp > 256 || y1->bits_per_pixel == NULL) {
      register const Quantum *pool;
      for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
        pool = GetVirtualPixels(y1, 0, repeat, y1->columns, 1, exception);
        if (pool == (Quantum *)NULL)
          break;
        for (__user = 0; __user < (ssize_t)y1->columns; __user++) {
          if (GetPixelAlpha(y1, pool) != TransparentAlpha &&
              (unsigned short)GetPixelRed(y1, pool) == found.base &&
              (unsigned short)GetPixelGreen(y1, pool) == found.port &&
              (unsigned short)GetPixelBlue(y1, pool) == found.l_tcp) {
            n = MagickFalse;
            break;
          }
          pool += GetPixelChannels(y1);
        }
        if (n == MagickFalse)
          break;
      }
    } else { /* Assuming that image->colormap[0] is the one transparent color
              * and that all others are opaque.
              */
      if (endp > 1)
        for (white_point = 1; white_point < endp; white_point++)
          if (y1->bits_per_pixel[white_point].base ==
                  y1->bits_per_pixel[0].base &&
              y1->bits_per_pixel[white_point].port ==
                  y1->bits_per_pixel[0].port &&
              y1->bits_per_pixel[white_point].l_tcp ==
                  y1->bits_per_pixel[0].l_tcp) {
            n = MagickFalse;
            break;
          }
    }
    if (byte != MagickFalse) {
      if (n == MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    n = MagickFalse;
  offs = y1->depth;
  table_id = (QuantumInfo *)NULL;
  minlen = 0;
  endp = (int)y1->colors;
  len = y1->alpha_trait != UndefinedPixelTrait ? MagickTrue : MagickFalse;
  if (p_cp->write_png_colortype < 5)
    p_cp->IsPalette = y1->storage_class == PseudoClass && endp <= 256 &&
                      y1->bits_per_pixel != NULL;
  else
    p_cp->IsPalette = MagickFalse;
  if ((p_cp->write_png_colortype == 4 || p_cp->write_png8) &&
      (y1->colors == 0 || y1->bits_per_pixel == NULL)) {
    avail_in = DestroyImageInfo(avail_in);
    y1 = DestroyImage(y1);
    (void)ThrowMagickException(
        exception, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  } /*
Allocate the PNG structures
*/
#ifdef PNG_USER_MEM_SUPPORTED start_class.y1 = y1;
  start_class.exception = exception;
  stream = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &start_class, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else stream =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &start_class,
                              MagickPNGErrorHandler, MagickPNGWarningHandler);
#endif if (stream == (png_struct *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  rows = png_create_info_struct(stream);
  if (rows == (png_info *)NULL) {
    png_destroy_write_struct(&stream, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(stream, y1, png_put_data, png_flush_data);
  off = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(stream))) { /*
PNG write failed.
*/
#ifdef PNG_DEBUG if (avail_in->verbose)(void)
        printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&stream, &rows);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if (off != (MemoryInfo *)NULL) off = RelinquishVirtualMemory(off);
    if (table_id != (QuantumInfo *)NULL)
      table_id = DestroyQuantumInfo(table_id);
    if (m != MagickFalse)
      (void)CloseBlob(y1);
    avail_in = DestroyImageInfo(avail_in);
    y1 = DestroyImage(y1);
    return (MagickFalse);
  } /* {  For navigation to end of SETJMP-protected block.  Within this
     *    block, use png_error() instead of Throwing an Exception, to ensure
     *    that libpng is able to clean up, and that the semaphore is unlocked.
     */
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE LockSemaphoreInfo(ping_semaphore);
#endif #ifdef PNG_BENIGN_ERRORS_SUPPORTED /* Allow benign errors */
      png_set_benign_errors(stream, 1);
#endif #ifdef PNG_SET_USER_LIMITS_SUPPORTED /* Reject images with too many
                                                 rows or columns */
                                                  png_set_user_limits(
                                                      stream,
                                                      (png_uint_32)MagickMin(
                                                          0x7fffffffL,
                                                          GetMagickResourceLimit(
                                                              WidthResource)),
                                                      (png_uint_32)MagickMin(
                                                          0x7fffffffL,
                                                          GetMagickResourceLimit(
                                                              HeightResource)));
#endif /* PNG_SET_USER_LIMITS_SUPPORTED */ /*
Prepare PNG for writing.
*/ #if defined(PNG_MNG_FEATURES_SUPPORTED) if (p_cp->write_mng) {
    (void)png_permit_mng_features(stream, PNG_ALL_MNG_FEATURES);
#ifdef PNG_WRITE_CHECK_FOR_INVALID_INDEX_SUPPORTED /* Disable new
                                                        * libpng-1.5.10 feature
                                                        * when writing a MNG
                                                        * because zero-length
                                                        * PLTE is OK
                                                        */ png_set_check_for_invalid_index(
                                                           stream, 0);
#endif
  }
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (p_cp->write_mng)
      png_permit_empty_plte(stream, MagickTrue);
#endif #endif __user = 0;
  namelen = (png_uint_32)y1->columns;
  tile_width = (png_uint_32)y1->rows;
  if (p_cp->write_png8 || p_cp->write_png24 || p_cp->write_png32)
    offs = 8;
  if (p_cp->write_png48 || p_cp->write_png64)
    offs = 16;
  if (p_cp->write_png_depth != 0)
    offs = p_cp->write_png_depth; /* Adjust requested depth to next higher valid
                                     depth if necessary */
  if (offs > 8)
    offs = 16;
  if ((offs > 4) && (offs < 8))
    offs = 8;
  if (offs == 3)
    offs = 4;
  if (byte != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)namelen);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)tile_width);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)y1->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)y1->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g", (double)offs);
  }
  seg = offs;
  node = (png_byte)seg;
#if defined(PNG_pHYs_SUPPORTED) if (ping_exclude_pHYs == MagickFalse) {
    if ((y1->resolution.__user != 0) && (y1->resolution.repeat != 0) &&
        (!p_cp->write_mng || !p_cp->equal_physs)) {
      if (byte != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (y1->units == PixelsPerInchResolution) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * y1->resolution.__user + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * y1->resolution.repeat + 0.5) / 2.54);
      } else if (y1->units == PixelsPerCentimeterResolution) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)(100.0 * y1->resolution.__user + 0.5);
        ping_pHYs_y_resolution =
            (png_uint_32)(100.0 * y1->resolution.repeat + 0.5);
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)y1->resolution.__user;
        ping_pHYs_y_resolution = (png_uint_32)y1->resolution.repeat;
      }
      if (byte != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Set up PNG pHYs chunk: xres: %.20g, yres: %.20g, units: %d.",
            (double)ping_pHYs_x_resolution, (double)ping_pHYs_y_resolution,
            (int)ping_pHYs_unit_type);
      ping_have_pHYs = MagickTrue;
    }
  }
#endif if (ping_exclude_bKGD == MagickFalse) {
    if ((!p_cp->adjoin || !p_cp->equal_backgrounds)) {
      unsigned int data;
      data = 0xffff;
      if (node == 8)
        data = 0x00ff;
      if (node == 4)
        data = 0x000f;
      if (node == 2)
        data = 0x0003;
      if (node == 1)
        data = 0x0001;
      mod.base =
          (png_uint_16)(ScaleQuantumToShort(y1->background_color.base) & data);
      mod.port =
          (png_uint_16)(ScaleQuantumToShort(y1->background_color.port) & data);
      mod.l_tcp =
          (png_uint_16)(ScaleQuantumToShort(y1->background_color.l_tcp) & data);
      mod.opt = (png_uint_16)mod.port;
    }
    if (byte != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d", (int)mod.rv);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", node);
    }
    ping_have_bKGD = MagickTrue;
  } /*
Select the color type.
*/
  rest = len;
  suffix_len = 0;
  if (p_cp->IsPalette && p_cp->write_png8) { /* To do: make this a function
cause it's used twice, except for reducing the sample depth from 8. */
    minlen = endp;
    ping_have_tRNS = MagickFalse; /*
Set image palette.
*/
    mng_info = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (byte != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)",
                           minlen, endp);
    for (white_point = 0; white_point < (ssize_t)minlen; white_point++) {
      old[white_point].base =
          ScaleQuantumToChar(y1->bits_per_pixel[white_point].base);
      old[white_point].port =
          ScaleQuantumToChar(y1->bits_per_pixel[white_point].port);
      old[white_point].l_tcp =
          ScaleQuantumToChar(y1->bits_per_pixel[white_point].l_tcp);
      if (byte != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             #if MAGICKCORE_QUANTUM_DEPTH ==
                                 8 "    %3ld (%3d,%3d,%3d)",
                             #else "    %5ld (%5d,%5d,%5d)",
                             #endif(long) white_point, old[white_point].base,
                             old[white_point].port, old[white_point].l_tcp);
    }
    ping_have_PLTE = MagickTrue;
    offs = node;
    ch = 0;
    if (rest != MagickFalse) { /*
Identify which colormap entry is transparent.
*/
      assert(minlen <= 256);
      assert(y1->bits_per_pixel != NULL);
      for (white_point = 0; white_point < (ssize_t)row; white_point++)
        arg[white_point] = 0;
      ch = (unsigned short)(row + pmt);
      if (ch == 0)
        ping_have_tRNS = MagickFalse;
      else
        ping_have_tRNS = MagickTrue;
    }
    if (ping_exclude_bKGD ==
        MagickFalse) { /*
                        * Identify which colormap entry is the background color.
                        */
      for (white_point = 0;
           white_point < (ssize_t)MagickMax(1L * minlen - 1L, 1L);
           white_point++)
        if (IsPNGColorEqual(mod, y1->bits_per_pixel[white_point]))
          break;
      mod.rv = (png_byte)white_point;
      if (byte != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d", (int)mod.rv);
      }
    }
  } /* end of write_png8 */ else if (p_cp->write_png_colortype == 1) {
    len = MagickFalse;
    mng_info = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (p_cp->write_png24 || p_cp->write_png48 ||
             p_cp->write_png_colortype == 3) {
    len = MagickFalse;
    mng_info = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (p_cp->write_png32 || p_cp->write_png64 ||
             p_cp->write_png_colortype == 7) {
    len = MagickTrue;
    mng_info = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else /* mng_info->write_pngNN not specified */ {
    offs = node;
    if (p_cp->write_png_colortype != 0) {
      mng_info = (png_byte)p_cp->write_png_colortype - 1;
      if (mng_info == PNG_COLOR_TYPE_GRAY_ALPHA ||
          mng_info == PNG_COLOR_TYPE_RGB_ALPHA)
        len = MagickTrue;
      else
        len = MagickFalse;
      if (byte != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "   PNG colortype %d was specified:", (int)mng_info);
    } else /* write_png_colortype not specified */ {
      if (byte != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      mng_info = (png_byte)((rest != MagickFalse) ? PNG_COLOR_TYPE_RGB_ALPHA
                                                  : PNG_COLOR_TYPE_RGB);
      if (avail_in->type == TrueColorType) {
        mng_info = (png_byte)PNG_COLOR_TYPE_RGB;
        len = MagickFalse;
      }
      if (avail_in->type == TrueColorAlphaType) {
        mng_info = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        len = MagickTrue;
      }
      if (avail_in->type == PaletteType || avail_in->type == PaletteAlphaType)
        mng_info = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (p_cp->write_png_colortype == 0 && avail_in->type == UndefinedType) {
        if (alpha == MagickFalse) {
          if (len == MagickFalse) {
            mng_info = (png_byte)PNG_COLOR_TYPE_GRAY;
            len = MagickFalse;
          } else {
            mng_info = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            len = MagickTrue;
          }
        } else {
          if (len == MagickFalse) {
            mng_info = (png_byte)PNG_COLOR_TYPE_RGB;
            len = MagickFalse;
          } else {
            mng_info = (png_byte)PNG_COLOR_TYPE_RGBA;
            len = MagickTrue;
          }
        }
      }
    }
    if (byte != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", mng_info);
    if (node < 8) {
      if (mng_info == PNG_COLOR_TYPE_GRAY_ALPHA ||
          mng_info == PNG_COLOR_TYPE_RGB ||
          mng_info == PNG_COLOR_TYPE_RGB_ALPHA)
        node = 8;
    }
    suffix_len = node;
    if (mng_info == PNG_COLOR_TYPE_GRAY) {
      if (y1->alpha_trait == UndefinedPixelTrait && pages == MagickFalse)
        node = 1;
    }
    if (mng_info == PNG_COLOR_TYPE_PALETTE) {
      size_t sp = 1;
      node = 1;
      if (y1->colors == 0) { /* DO SOMETHING */
        png_error(stream, "image has 0 colors");
      }
      while ((int)(sp << node) < (ssize_t)endp)
        node <<= 1;
    }
    if (byte != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g", (double)endp);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", node);
    }
    if (node < (int)p_cp->write_png_depth)
      node = p_cp->write_png_depth;
  }
  offs = node;
  if (byte != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(mng_info), (double)mng_info);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g", (double)avail_in->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)offs);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)y1->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)node);
  }
  if (rest != MagickFalse) {
    if (p_cp->IsPalette) {
      if (p_cp->write_png_colortype == 0) {
        mng_info = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (alpha != MagickFalse)
          mng_info = PNG_COLOR_TYPE_RGBA;
      }                     /*
                             * Determine if there is any transparent color.
                             */
      if (row + pmt == 0) { /*
       No transparent pixels are present.  Change 4 or 6 to 0 or 2.
     */
        len = MagickFalse;
        if (p_cp->write_png_colortype == 0)
          mng_info &= 0x03;
      } else {
        unsigned int data;
        data = 0xffff;
        if (node == 8)
          data = 0x00ff;
        if (node == 4)
          data = 0x000f;
        if (node == 2)
          data = 0x0003;
        if (node == 1)
          data = 0x0001;
        found.base =
            (png_uint_16)(ScaleQuantumToShort(y1->bits_per_pixel[0].base) &
                          data);
        found.port =
            (png_uint_16)(ScaleQuantumToShort(y1->bits_per_pixel[0].port) &
                          data);
        found.l_tcp =
            (png_uint_16)(ScaleQuantumToShort(y1->bits_per_pixel[0].l_tcp) &
                          data);
        found.opt = (png_uint_16)(ScaleQuantumToShort(GetPixelInfoIntensity(
                                      y1, y1->bits_per_pixel)) &
                                  data);
        found.rv = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (ping_have_tRNS !=
          MagickFalse) { /*
                          * Determine if there is one and only one transparent
                          * color and if so if it is fully transparent.
                          */
        if (n == MagickFalse)
          ping_have_tRNS = MagickFalse;
      }
      if (ping_have_tRNS != MagickFalse) {
        if (p_cp->write_png_colortype == 0)
          mng_info &= 0x03; /* changes 4 or 6 to 0 or 2 */
        if (offs == 8) {
          found.base &= 0xff;
          found.port &= 0xff;
          found.l_tcp &= 0xff;
          found.opt &= 0xff;
        }
      }
    } else {
      if (offs == 8) {
        found.base &= 0xff;
        found.port &= 0xff;
        found.l_tcp &= 0xff;
        found.opt &= 0xff;
      }
    }
  }
  rest = len;
  if (ping_have_tRNS != MagickFalse)
    len = MagickFalse;
  if ((p_cp->IsPalette) &&
      p_cp->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE &&
      alpha == MagickFalse && (len == MagickFalse || offs >= 8)) {
    size_t sp = 1;
    if (len != MagickFalse)
      mng_info = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (p_cp->write_png_colortype - 1 != PNG_COLOR_TYPE_GRAY_ALPHA) {
      mng_info = PNG_COLOR_TYPE_GRAY;
      if (seg == 16 && offs == 8) {
        if (byte != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Scaling ping_trans_color (0)");
        }
        found.opt *= 0x0101;
      }
    }
    if (offs > MAGICKCORE_QUANTUM_DEPTH)
      offs = MAGICKCORE_QUANTUM_DEPTH;
    if ((endp == 0) || ((ssize_t)(endp - 1) > (ssize_t)MaxColormapSize))
      endp = (int)(sp << offs);
    if (offs > 8)
      node = 16;
    else {
      node = 8;
      if ((int)mng_info == PNG_COLOR_TYPE_PALETTE) {
        if (!p_cp->write_png_depth) {
          node = 1;
          while ((int)(sp << node) < (ssize_t)endp)
            node <<= 1;
        }
      } else if (mng_info == PNG_COLOR_TYPE_GRAY && endp < 17 &&
                 p_cp->IsPalette) { /* Check if grayscale is reducible */
        int depth_4_ok = MagickTrue, ptr = MagickTrue, csum = MagickTrue;
        for (white_point = 0; white_point < (ssize_t)endp; white_point++) {
          unsigned char ok;
          ok = ScaleQuantumToChar(y1->bits_per_pixel[white_point].base);
          if ((ok & 0x0f) != ((ok & 0xf0) >> 4))
            depth_4_ok = ptr = csum = MagickFalse;
          else if ((ok & 0x03) != ((ok & 0x0c) >> 2))
            ptr = csum = MagickFalse;
          else if ((ok & 0x01) != ((ok & 0x02) >> 1))
            csum = MagickFalse;
        }
        if (csum && p_cp->write_png_depth <= 1)
          node = 1;
        else if (ptr && p_cp->write_png_depth <= 2)
          node = 2;
        else if (depth_4_ok && p_cp->write_png_depth <= 4)
          node = 4;
      }
    }
    offs = node;
  } else if (p_cp->IsPalette) {
    minlen = endp;
    if (offs <= 8) { /*
Set image palette.
*/
      mng_info = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(p_cp->have_write_global_plte && rest == MagickFalse)) {
        for (white_point = 0; white_point < (ssize_t)minlen; white_point++) {
          old[white_point].base =
              ScaleQuantumToChar(y1->bits_per_pixel[white_point].base);
          old[white_point].port =
              ScaleQuantumToChar(y1->bits_per_pixel[white_point].port);
          old[white_point].l_tcp =
              ScaleQuantumToChar(y1->bits_per_pixel[white_point].l_tcp);
        }
        if (byte != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors",
                               minlen);
        ping_have_PLTE = MagickTrue;
      } /* color_type is PNG_COLOR_TYPE_PALETTE */
      if (p_cp->write_png_depth == 0) {
        size_t sp;
        node = 1;
        sp = 1;
        while ((sp << node) < (size_t)minlen)
          node <<= 1;
      }
      ch = 0;
      if (rest != MagickFalse) { /*
                                  * Set up trans_colors array.
                                  */
        assert(minlen <= 256);
        ch = (unsigned short)(row + pmt);
        if (ch == 0)
          ping_have_tRNS = MagickFalse;
        else {
          if (byte != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          for (white_point = 0; white_point < ch; white_point++) {
            arg[white_point] = (png_byte)ScaleQuantumToChar(
                y1->bits_per_pixel[white_point].obj);
          }
        }
      }
    }
  } else {
    if (offs < 8)
      offs = 8;
    if ((seg == 16) && (offs == 8)) {
      if (byte != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Scaling ping_trans_color from (%d,%d,%d)",
                             (int)found.base, (int)found.port,
                             (int)found.l_tcp);
      }
      found.base *= 0x0101;
      found.port *= 0x0101;
      found.l_tcp *= 0x0101;
      found.opt *= 0x0101;
      if (byte != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)found.base, (int)found.port,
                             (int)found.l_tcp);
      }
    }
  }
  if (node < (ssize_t)p_cp->write_png_depth)
    node = (ssize_t)p_cp->write_png_depth; /*
Adjust background and transparency samples in sub-8-bit grayscale files.
*/
  if (node < 8 && mng_info == PNG_COLOR_TYPE_GRAY) {
    png_uint_16 maxval;
    size_t sp = 1;
    maxval = (png_uint_16)((sp << node) - 1);
    if (ping_exclude_bKGD == MagickFalse) {
      mod.opt =
          (png_uint_16)((maxval / 65535.) *
                        (ScaleQuantumToShort(((GetPixelInfoIntensity(
                                                 y1, &y1->background_color))) +
                                             .5)));
      if (byte != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d", (int)mod.rv);
      ping_have_bKGD = MagickTrue;
    }
    if (byte != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)found.opt);
    found.opt = (png_uint_16)((maxval / 255.) * (found.opt) + .5);
    if (byte != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)found.opt);
  }
  if (ping_exclude_bKGD == MagickFalse) {
    if (p_cp->IsPalette && (int)mng_info == PNG_COLOR_TYPE_PALETTE) { /*
Identify which colormap entry is the background color.
*/
      minlen = endp;
      for (white_point = 0; white_point < (ssize_t)MagickMax(1L * minlen, 1L);
           white_point++)
        if (IsPNGColorEqual(y1->background_color,
                            y1->bits_per_pixel[white_point]))
          break;
      mod.rv = (png_byte)white_point;
      if (byte != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d",
                             (int)white_point);
      }
      if (white_point < (ssize_t)minlen) {
        ping_have_bKGD = MagickTrue;
        if (byte != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     background   =(%d,%d,%d)", (int)mod.base,
                               (int)mod.port, (int)mod.l_tcp);
        }
      } else /* Can't happen */ {
        if (byte != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      No room in PLTE to add bKGD color");
        ping_have_bKGD = MagickFalse;
      }
    }
  }
  if (byte != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color type: %s (%d)",
                         PngColorTypeToString(mng_info), mng_info); /*
Initialize compression level and filtering.
*/
  if (byte != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(stream, 32768L);
  if (byte != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression mem level: 9");
  png_set_compression_mem_level(stream, 9); /* Untangle the "-quality" setting:

Undefined is 0; the default is used.
Default is 75

10's digit:

0 or omitted: Use Z_HUFFMAN_ONLY strategy with the
zlib default compression level

1-9: the zlib compression level

1's digit:

0-4: the PNG filter method

5:   libpng adaptive filtering if compression level > 5
libpng filter type "none" if compression level <= 5
or if image is grayscale or palette

6:   libpng adaptive filtering

7:   "LOCO" filtering (intrapixel differing) if writing
a MNG, otherwise "none".  Did not work in IM-6.7.0-9
and earlier because of a missing "else".

8:   Z_RLE strategy (or Z_HUFFMAN_ONLY if quality < 10), adaptive
filtering. Unused prior to IM-6.7.0-10, was same as 6

9:   Z_RLE strategy (or Z_HUFFMAN_ONLY if quality < 10), no PNG filters
Unused prior to IM-6.7.0-10, was same as 6

Note that using the -quality option, not all combinations of
PNG filter type, zlib compression level, and zlib compression
strategy are possible.  This will be addressed soon in a
release that accomodates "-define png:compression-strategy", etc.

*/
  needle =
      avail_in->needle == UndefinedCompressionQuality ? 75UL : avail_in->needle;
  if (needle <= 9) {
    if (p_cp->write_png_compression_strategy == 0)
      p_cp->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
  } else if (p_cp->write_png_compression_level == 0) {
    int file_size;
    file_size = (int)MagickMin((ssize_t)needle / 10, 9);
    p_cp->write_png_compression_level = file_size + 1;
  }
  if (p_cp->write_png_compression_strategy == 0) {
    if ((needle % 10) == 8 || (needle % 10) == 9)
#ifdef Z_RLE /* Z_RLE was added to zlib-1.2.0 */ p_cp
          ->write_png_compression_strategy = Z_RLE + 1;
#else p_cp->write_png_compression_strategy = Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (p_cp->write_png_compression_filter == 0)
    p_cp->write_png_compression_filter = ((int)needle % 10) + 1;
  if (byte != MagickFalse) {
    if (p_cp->write_png_compression_level)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression level:    %d",
                           (int)p_cp->write_png_compression_level - 1);
    if (p_cp->write_png_compression_strategy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression strategy: %d",
                           (int)p_cp->write_png_compression_strategy - 1);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up filtering");
    if (p_cp->write_png_compression_filter == 6)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: ADAPTIVE");
    else if (p_cp->write_png_compression_filter == 0 ||
             p_cp->write_png_compression_filter == 1)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: NONE");
    else
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: %d",
                           (int)p_cp->write_png_compression_filter - 1);
  }
  if (p_cp->write_png_compression_level != 0)
    png_set_compression_level(stream, p_cp->write_png_compression_level - 1);
  if (p_cp->write_png_compression_filter == 6) {
    if (((int)mng_info == PNG_COLOR_TYPE_GRAY) ||
        ((int)mng_info == PNG_COLOR_TYPE_PALETTE) || (needle < 50))
      png_set_filter(stream, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(stream, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (p_cp->write_png_compression_filter == 7 ||
             p_cp->write_png_compression_filter == 10)
    png_set_filter(stream, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (p_cp->write_png_compression_filter == 8) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (p_cp->write_mng) {
      if (((int)mng_info == PNG_COLOR_TYPE_RGB) ||
          ((int)mng_info == PNG_COLOR_TYPE_RGBA))
        target = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(stream, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (p_cp->write_png_compression_filter == 9)
    png_set_filter(stream, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (p_cp->write_png_compression_filter != 0)
    png_set_filter(stream, PNG_FILTER_TYPE_BASE,
                   p_cp->write_png_compression_filter - 1);
  if (p_cp->write_png_compression_strategy != 0)
    png_set_compression_strategy(stream,
                                 p_cp->write_png_compression_strategy - 1);
  ping_interlace_method = avail_in->interlace != NoInterlace;
  if (p_cp->write_mng)
    png_set_sig_bytes(stream, 8); /* Bail out if cannot meet defined
                                     png:bit-depth or png:color-type */
  if (p_cp->write_png_colortype != 0) {
    if (p_cp->write_png_colortype - 1 == PNG_COLOR_TYPE_GRAY)
      if (alpha != MagickFalse) {
        mng_info = PNG_COLOR_TYPE_RGB;
        if (node < 8)
          node = 8;
      }
    if (p_cp->write_png_colortype - 1 == PNG_COLOR_TYPE_GRAY_ALPHA)
      if (alpha != MagickFalse)
        mng_info = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (copy != MagickFalse ||
      ((p_cp->write_png_depth && (int)p_cp->write_png_depth != node) ||
       (p_cp->write_png_colortype &&
        ((int)p_cp->write_png_colortype - 1 != mng_info &&
         p_cp->write_png_colortype != 7 &&
         !(p_cp->write_png_colortype == 5 && mng_info == 0))))) {
    if (byte != MagickFalse) {
      if (copy != MagickFalse) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (p_cp->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             p_cp->write_png_depth, node);
      }
      if (p_cp->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            p_cp->write_png_colortype - 1, mng_info);
      }
    }
    png_warning(
        stream,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (len != MagickFalse &&
      y1->alpha_trait ==
          UndefinedPixelTrait) { /* Add an opaque matte channel */
    y1->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(y1, OpaqueAlpha, exception);
    if (byte != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (row != 0 || pmt != 0) {
    if (mng_info < 4) {
      ping_have_tRNS = MagickTrue;
      if (byte != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (byte != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(stream, rows, namelen, tile_width, node, mng_info,
               ping_interlace_method, ping_compression_method, target);
  if (mng_info == 3 && ping_have_PLTE != MagickFalse) {
    png_set_PLTE(stream, rows, old, minlen);
    if (byte != MagickFalse) {
      for (white_point = 0; white_point < (ssize_t)minlen; white_point++) {
        if (white_point < ch)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)",
                               (int)white_point, (int)old[white_point].base,
                               (int)old[white_point].port,
                               (int)old[white_point].l_tcp, (int)white_point,
                               (int)arg[white_point]);
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(), "     PLTE[%d] = (%d,%d,%d)",
              (int)white_point, (int)old[white_point].base,
              (int)old[white_point].port, (int)old[white_point].l_tcp);
      }
    }
  } /* Only write the iCCP chunk if we are not writing the sRGB chunk. */
  if (ping_exclude_sRGB != MagickFalse ||
      (!png_get_valid(stream, rows, PNG_INFO_sRGB))) {
    if ((ping_exclude_tEXt == MagickFalse ||
         ping_exclude_zTXt == MagickFalse) &&
        (ping_exclude_iCCP == MagickFalse ||
         ping_exclude_zCCP == MagickFalse)) {
      ResetImageProfileIterator(y1);
      for (cp = GetNextImageProfile(y1); cp != (const char *)NULL;) {
        one = GetImageProfile(y1, cp);
        if (one != (StringInfo *)NULL) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((LocaleCompare(cp, "ICC") == 0) ||
                                              (LocaleCompare(cp, "ICM") == 0)) {
            ping_have_iCCP = MagickTrue;
            if (ping_exclude_iCCP == MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(stream, rows, (png_charp)cp, 0,
                           #if (PNG_LIBPNG_VER < 10500)(png_charp)
                               GetStringInfoDatum(one),
                           #else(const png_byte *) GetStringInfoDatum(one),
                           #endif(png_uint_32) GetStringInfoLength(one));
            } else { /* Do not write hex-encoded ICC chunk */
              cp = GetNextImageProfile(y1);
              continue;
            }
          }
#endif /* WRITE_iCCP */ if (LocaleCompare(cp, "exif") == 0) { /* Do
not write hex-encoded ICC chunk; we will write it later as an eXIf chunk */
            cp = GetNextImageProfile(y1);
            continue;
          }
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Setting up zTXt chunk with uuencoded %s profile", cp);
          Magick_png_write_raw_profile(
              avail_in, stream, rows, (unsigned char *)cp, (unsigned char *)cp,
              GetStringInfoDatum(one), (png_uint_32)GetStringInfoLength(one));
        }
        cp = GetNextImageProfile(y1);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((p_cp->have_write_global_srgb ==
                                             0) &&
                                            ping_have_iCCP != MagickTrue &&
                                            (ping_have_sRGB != MagickFalse ||
                                             png_get_valid(stream, rows,
                                                           PNG_INFO_sRGB))) {
    if (ping_exclude_sRGB == MagickFalse) { /*
Note image rendering intent.
*/
      if (byte != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(stream, rows,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             y1->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!p_cp->write_mng) || (!png_get_valid(stream, rows, PNG_INFO_sRGB)))
#endif {
      if (ping_exclude_gAMA == MagickFalse && ping_have_iCCP == MagickFalse &&
          ping_have_sRGB == MagickFalse &&
          (ping_exclude_sRGB == MagickFalse ||
           (y1->gamma < .45 || y1->gamma > .46))) {
        if ((p_cp->have_write_global_gama == 0) && (y1->gamma != 0.0)) { /*
Note image gamma.
To do: check for cHRM+gAMA == sRGB, and write sRGB instead.
*/
          if (byte != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(stream, rows, y1->gamma);
        }
      }
      if (ping_exclude_cHRM == MagickFalse && ping_have_sRGB == MagickFalse) {
        if ((p_cp->have_write_global_chrm == 0) &&
            (y1->chromaticity.inode.__user != 0.0)) { /*
Note image chromaticity.
Note: if cHRM+gAMA == sRGB write sRGB instead.
*/
          PrimaryInfo bp, gp, rpy, runes;
          runes = y1->chromaticity.white_point;
          rpy = y1->chromaticity.inode;
          gp = y1->chromaticity.compact_pixels;
          bp = y1->chromaticity.stats;
          if (byte != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(stream, rows, runes.__user, runes.repeat, rpy.__user,
                       rpy.repeat, gp.__user, gp.repeat, bp.__user, bp.repeat);
        }
      }
    }
  if (ping_exclude_bKGD == MagickFalse) {
    if (ping_have_bKGD != MagickFalse) {
      png_set_bKGD(stream, rows, &mod);
      if (byte != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background color = (%d,%d,%d)",
                             (int)mod.base, (int)mod.port, (int)mod.l_tcp);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      index = %d, gray=%d", (int)mod.rv,
                             (int)mod.opt);
      }
    }
  }
  if (ping_exclude_pHYs == MagickFalse) {
    if (ping_have_pHYs != MagickFalse) {
      png_set_pHYs(stream, rows, ping_pHYs_x_resolution, ping_pHYs_y_resolution,
                   ping_pHYs_unit_type);
      if (byte != MagickFalse) {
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
#if defined(PNG_tIME_SUPPORTED) if (ping_exclude_tIME == MagickFalse) {
    const char *out_len;
    if (y1->taint == MagickFalse) {
      out_len = GetImageOption(avail_in, "png:tIME");
      if (out_len == (const char *)NULL)
        out_len = GetImageProperty(y1, "png:tIME", exception);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      out_len = GetImageProperty(y1, "date:modify", exception);
    }
    if (out_len != (const char *)NULL)
      write_tIME_chunk(y1, stream, rows, out_len, exception);
  }
#endif if (p_cp->need_blob != MagickFalse) {
    if (OpenBlob(avail_in, y1, WriteBinaryBlobMode, exception) == MagickFalse)
      png_error(stream, "WriteBlob Failed");
    m = MagickTrue;
  }
  png_write_info_before_PLTE(stream, rows);
  if (ping_have_tRNS != MagickFalse && mng_info < 4) {
    if (byte != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d", ch);
    }
    if (mng_info == 3)
      (void)png_set_tRNS(stream, rows, arg, ch, NULL);
    else {
      (void)png_set_tRNS(stream, rows, NULL, 0, &found);
      if (byte != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "     tRNS color   =(%d,%d,%d)", (int)found.base,
                             (int)found.port, (int)found.l_tcp);
      }
    }
  } /* write any png-chunk-b profiles */
  (void)Magick_png_write_chunk_from_profile(y1, "PNG-chunk-b", byte);
  png_write_info(stream, rows); /* write any PNG-chunk-m profiles */
  (void)Magick_png_write_chunk_from_profile(y1, "PNG-chunk-m", byte);
  ping_wrote_caNv = MagickFalse; /* write caNv chunk */
  if (ping_exclude_caNv == MagickFalse) {
    if ((y1->page.client != 0 && y1->page.client != y1->columns) ||
        (y1->page.mrb != 0 && y1->page.mrb != y1->rows) ||
        y1->page.__user != 0 || y1->page.repeat != 0) {
      unsigned char mask[20];
      (void)WriteBlobMSBULong(y1, 16L); /* data length=8 */
      PNGType(mask, mng_caNv);
      LogPNGChunk(byte, mng_caNv, 16L);
      PNGLong(mask + 4, (png_uint_32)y1->page.client);
      PNGLong(mask + 8, (png_uint_32)y1->page.mrb);
      PNGsLong(mask + 12, (png_int_32)y1->page.__user);
      PNGsLong(mask + 16, (png_int_32)y1->page.repeat);
      (void)WriteBlob(y1, 20, mask);
      (void)WriteBlobMSBULong(y1, crc32(0, mask, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (ping_exclude_oFFs == MagickFalse &&
                                      ping_wrote_caNv == MagickFalse) {
    if (y1->page.__user || y1->page.repeat) {
      png_set_oFFs(stream, rows, (png_int_32)y1->page.__user,
                   (png_int_32)y1->page.repeat, 0);
      if (byte != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)y1->page.__user, (int)y1->page.repeat);
    }
  }
#endif /* write vpAg chunk (deprecated, replaced by caNv) */
      if (ping_exclude_vpAg == MagickFalse && ping_wrote_caNv == MagickFalse) {
    if ((y1->page.client != 0 && y1->page.client != y1->columns) ||
        (y1->page.mrb != 0 && y1->page.mrb != y1->rows)) {
      unsigned char mask[14];
      (void)WriteBlobMSBULong(y1, 9L); /* data length=8 */
      PNGType(mask, mng_vpAg);
      LogPNGChunk(byte, mng_vpAg, 9L);
      PNGLong(mask + 4, (png_uint_32)y1->page.client);
      PNGLong(mask + 8, (png_uint_32)y1->page.mrb);
      mask[12] = 0; /* unit = pixels */
      (void)WriteBlob(y1, 13, mask);
      (void)WriteBlobMSBULong(y1, crc32(0, mask, 13));
    }
  }
#if (PNG_LIBPNG_VER ==
       10206) /* avoid libpng-1.2.6 bug by setting PNG_HAVE_IDAT flag */
      #define PNG_HAVE_IDAT 0x04 stream->mode |= PNG_HAVE_IDAT;
#undef PNG_HAVE_IDAT #endif png_set_packing(stream); /*
Allocate memory.
*/
  scale = y1->columns;
  if (offs > 8)
    scale *= 2;
  switch (mng_info) {
  case PNG_COLOR_TYPE_RGB:
    scale *= 3;
    break;
  case PNG_COLOR_TYPE_GRAY_ALPHA:
    scale *= 2;
    break;
  case PNG_COLOR_TYPE_RGBA:
    scale *= 4;
    break;
  default:
    break;
  }
  if (byte != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Allocating %.20g bytes of memory for pixels",
                         (double)scale);
  }
  off = AcquireVirtualMemory(scale, sizeof(*ping_pixels));
  if (off == (MemoryInfo *)NULL)
    png_error(stream, "Allocation of memory for pixels failed");
  ping_pixels = (unsigned char *)GetVirtualMemoryBlob(off); /*
Initialize image scanlines.
*/
  table_id = AcquireQuantumInfo(avail_in, y1);
  if (table_id == (QuantumInfo *)NULL)
    png_error(stream, "Memory allocation for quantum_info failed");
  table_id->format = UndefinedQuantumFormat;
  SetQuantumDepth(y1, table_id, offs);
  (void)SetQuantumEndian(y1, table_id, MSBEndian);
  source = png_set_interlace_handling(stream);
  if ((!p_cp->write_png8 && !p_cp->write_png24 && !p_cp->write_png48 &&
       !p_cp->write_png64 && !p_cp->write_png32) &&
      (p_cp->IsPalette || (avail_in->type == BilevelType)) &&
      len == MagickFalse &&
      pages == MagickFalse) { /* Palette, Bilevel, or Opaque Monochrome */
    register const Quantum *properties;
    SetQuantumDepth(y1, table_id, 8);
    for (tc = 0; tc < source; tc++) { /*
Convert PseudoClass image to a PNG monochrome image.
*/
      for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
        if (byte != MagickFalse && repeat == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (0)");
        properties = GetVirtualPixels(y1, 0, repeat, y1->columns, 1, exception);
        if (properties == (const Quantum *)NULL)
          break;
        if (p_cp->IsPalette) {
          (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                    GrayQuantum, ping_pixels, exception);
          if (p_cp->write_png_colortype - 1 == PNG_COLOR_TYPE_PALETTE &&
              p_cp->write_png_depth &&
              p_cp->write_png_depth != suffix_len) { /* Undo pixel scaling */
            for (white_point = 0; white_point < (ssize_t)y1->columns;
                 white_point++)
              *(ping_pixels + white_point) =
                  (unsigned char)(*(ping_pixels + white_point) >>
                                  (8 - suffix_len));
          }
        } else {
          (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id, RedQuantum,
                                    ping_pixels, exception);
        }
        if (p_cp->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE)
          for (white_point = 0; white_point < (ssize_t)y1->columns;
               white_point++)
            *(ping_pixels + white_point) =
                (unsigned char)((*(ping_pixels + white_point) > 127) ? 255 : 0);
        if (byte != MagickFalse && repeat == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (1)");
        png_write_row(stream, ping_pixels);
        length = SetImageProgress(y1, SaveImageTag,
                                  (MagickOffsetType)(tc * y1->rows + repeat),
                                  source * y1->rows);
        if (length == MagickFalse)
          break;
      }
    }
  } else /* Not Palette, Bilevel, or Opaque Monochrome */ {
    if ((!p_cp->write_png8 && !p_cp->write_png24 && !p_cp->write_png48 &&
         !p_cp->write_png64 && !p_cp->write_png32) &&
        (len != MagickFalse || (node >= MAGICKCORE_QUANTUM_DEPTH)) &&
        (p_cp->IsPalette) && alpha == MagickFalse) {
      register const Quantum *properties;
      for (tc = 0; tc < source; tc++) {
        for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
          properties =
              GetVirtualPixels(y1, 0, repeat, y1->columns, 1, exception);
          if (properties == (const Quantum *)NULL)
            break;
          if (mng_info == PNG_COLOR_TYPE_GRAY) {
            if (p_cp->IsPalette)
              (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                        GrayQuantum, ping_pixels, exception);
            else
              (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                        RedQuantum, ping_pixels, exception);
            if (byte != MagickFalse && repeat == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY PNG pixels (2)");
          } else /* PNG_COLOR_TYPE_GRAY_ALPHA */ {
            if (byte != MagickFalse && repeat == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY_ALPHA PNG pixels (2)");
            (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                      GrayAlphaQuantum, ping_pixels, exception);
          }
          if (byte != MagickFalse && repeat == 0)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Writing row of pixels (2)");
          png_write_row(stream, ping_pixels);
          length = SetImageProgress(y1, SaveImageTag,
                                    (MagickOffsetType)(tc * y1->rows + repeat),
                                    source * y1->rows);
          if (length == MagickFalse)
            break;
        }
      }
    } else {
      register const Quantum *properties;
      for (tc = 0; tc < source; tc++) {
        if ((offs > 8) || p_cp->write_png24 || p_cp->write_png32 ||
            p_cp->write_png48 || p_cp->write_png64 ||
            (!p_cp->write_png8 && !p_cp->IsPalette)) {
          for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
            properties =
                GetVirtualPixels(y1, 0, repeat, y1->columns, 1, exception);
            if (properties == (const Quantum *)NULL)
              break;
            if (mng_info == PNG_COLOR_TYPE_GRAY) {
              if (y1->storage_class == DirectClass)
                (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                          RedQuantum, ping_pixels, exception);
              else
                (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                          GrayQuantum, ping_pixels, exception);
            } else if (mng_info == PNG_COLOR_TYPE_GRAY_ALPHA) {
              (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                        GrayAlphaQuantum, ping_pixels,
                                        exception);
              if (byte != MagickFalse && repeat == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Writing GRAY_ALPHA PNG pixels (3)");
            } else if (len != MagickFalse)
              (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                        RGBAQuantum, ping_pixels, exception);
            else
              (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                        RGBQuantum, ping_pixels, exception);
            if (byte != MagickFalse && repeat == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing row of pixels (3)");
            png_write_row(stream, ping_pixels);
            length = SetImageProgress(
                y1, SaveImageTag, (MagickOffsetType)(tc * y1->rows + repeat),
                source * y1->rows);
            if (length == MagickFalse)
              break;
          }
        } else /* not ((image_depth > 8) ||
mng_info->write_png24 || mng_info->write_png32 ||
mng_info->write_png48 || mng_info->write_png64 ||
(!mng_info->write_png8 && !mng_info->IsPalette))
*/ {
          if ((mng_info != PNG_COLOR_TYPE_GRAY) &&
              (mng_info != PNG_COLOR_TYPE_GRAY_ALPHA)) {
            if (byte != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  pass %d, Image Is not GRAY or GRAY_ALPHA",
                                   tc);
            SetQuantumDepth(y1, table_id, 8);
            offs = 8;
          }
          for (repeat = 0; repeat < (ssize_t)y1->rows; repeat++) {
            if (byte != MagickFalse && repeat == 0)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA", tc);
            properties =
                GetVirtualPixels(y1, 0, repeat, y1->columns, 1, exception);
            if (properties == (const Quantum *)NULL)
              break;
            if (mng_info == PNG_COLOR_TYPE_GRAY) {
              SetQuantumDepth(y1, table_id, y1->depth);
              (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                        GrayQuantum, ping_pixels, exception);
            } else if (mng_info == PNG_COLOR_TYPE_GRAY_ALPHA) {
              if (byte != MagickFalse && repeat == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing GRAY_ALPHA PNG pixels (4)");
              (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                        GrayAlphaQuantum, ping_pixels,
                                        exception);
            } else {
              (void)ExportQuantumPixels(y1, (CacheView *)NULL, table_id,
                                        IndexQuantum, ping_pixels, exception);
              if (byte != MagickFalse && repeat <= 2) {
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing row of non-gray pixels (4)");
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",
                                     (int)ping_pixels[0], (int)ping_pixels[1]);
              }
            }
            png_write_row(stream, ping_pixels);
            length = SetImageProgress(
                y1, SaveImageTag, (MagickOffsetType)(tc * y1->rows + repeat),
                source * y1->rows);
            if (length == MagickFalse)
              break;
          }
        }
      }
    }
  }
  if (table_id != (QuantumInfo *)NULL)
    table_id = DestroyQuantumInfo(table_id);
  if (byte != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Wrote PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",
                         (double)namelen);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",
                         (double)tile_width);
    if (p_cp->write_png_depth) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:bit-depth: %d",
                           p_cp->write_png_depth);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG bit-depth written: %d", node);
    if (p_cp->write_png_colortype) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:color-type: %d",
                           p_cp->write_png_colortype - 1);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color-type written: %d", mng_info);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG Interlace method: %d", ping_interlace_method);
  } /*
Generate text chunks after IDAT.
*/
  if (ping_exclude_tEXt == MagickFalse || ping_exclude_zTXt == MagickFalse) {
    ResetImagePropertyIterator(y1);
    image = GetNextImageProperty(y1);
    while (image != (const char *)NULL) {
      png_textp magic;
      shift = GetImageProperty(
          y1, image, exception); /* Don't write any "png:" or "jpeg:"
                                  * properties; those are just for "identify" or
                                  * for passing through to another JPEG
                                  */
      if ((LocaleNCompare(image, "png:", 4) != 0 &&
           LocaleNCompare(image, "jpeg:", 5) != 0) &&
          /* Suppress density and units if we wrote a pHYs chunk */
          (ping_exclude_pHYs != MagickFalse ||
           LocaleCompare(image, "density") != 0 ||
           LocaleCompare(image, "units") != 0) &&
          /* Suppress the IM-generated Date:create and Date:modify */
          (ping_exclude_date == MagickFalse ||
           LocaleNCompare(image, "Date:", 5) != 0)) {
        if (shift != (const char *)NULL) {
#if PNG_LIBPNG_VER >= 10400 magic =
              (png_textp)png_malloc(stream, (png_alloc_size_t)sizeof(png_text));
#else magic =
              (png_textp)png_malloc(stream, (png_size_t)sizeof(png_text));
#endif magic[0].key = (char *)image;
          magic[0].magic = (char *)shift;
          magic[0].cnt = strlen(shift);
          if (ping_exclude_tEXt != MagickFalse)
            magic[0].compression = PNG_TEXT_COMPRESSION_zTXt;
          else if (ping_exclude_zTXt != MagickFalse)
            magic[0].compression = PNG_TEXT_COMPRESSION_NONE;
          else {
            magic[0].compression =
                avail_in->compression == NoCompression ||
                        (avail_in->compression == UndefinedCompression &&
                         magic[0].cnt < 128)
                    ? PNG_TEXT_COMPRESSION_NONE
                    : PNG_TEXT_COMPRESSION_zTXt;
          }
          if (byte != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up text chunk");
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    keyword: '%s'", magic[0].key);
          }
          png_set_text(stream, rows, magic, 1);
          png_free(stream, magic);
        }
      }
      image = GetNextImageProperty(y1);
    }
  } /* write any PNG-chunk-e profiles */
  (void)Magick_png_write_chunk_from_profile(y1, "PNG-chunk-e",
                                            byte); /* write exIf profile */
  if (ping_have_eXIf != MagickFalse && ping_exclude_eXIf == MagickFalse) {
    char *cp;
    ResetImageProfileIterator(y1);
    for (cp = GetNextImageProfile(y1); cp != (const char *)NULL;) {
      if (LocaleCompare(cp, "exif") == 0) {
        const StringInfo *one;
        one = GetImageProfile(y1, cp);
        if (one != (StringInfo *)NULL) {
          png_uint_32 uc;
          unsigned char mask[4], *zalloc;
          StringInfo *entry;
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Have eXIf profile");
          entry = CloneStringInfo(one);
          zalloc = GetStringInfoDatum(entry),
          uc = (png_uint_32)GetStringInfoLength(entry);
          PNGType(mask, mng_eXIf);
          if (uc < 7) {
            entry = DestroyStringInfo(entry);
            break; /* otherwise crashes */
          }        /* skip the "Exif\0\0" JFIF Exif Header ID */
          uc -= 6;
          LogPNGChunk(byte, mask, uc);
          (void)WriteBlobMSBULong(y1, uc);
          (void)WriteBlob(y1, 4, mask);
          (void)WriteBlob(y1, uc, zalloc + 6);
          (void)WriteBlobMSBULong(
              y1, crc32(crc32(0, mask, 4), zalloc + 6, (uInt)uc));
          entry = DestroyStringInfo(entry);
          break;
        }
      }
      cp = GetNextImageProfile(y1);
    }
  }
  if (byte != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG end info");
  png_write_end(stream, rows);
  if (p_cp->need_fram && (int)y1->dispose == BackgroundDispose) {
    if (p_cp->page.__user || p_cp->page.repeat ||
        (namelen != p_cp->page.client) || (tile_width != p_cp->page.mrb)) {
      unsigned char mask[32];           /*
Write FRAM 4 with clipping boundaries followed by FRAM 1.
*/
      (void)WriteBlobMSBULong(y1, 27L); /* data length=27 */
      PNGType(mask, mng_FRAM);
      LogPNGChunk(byte, mng_FRAM, 27L);
      mask[4] = 4;
      mask[5] = 0; /* frame name separator (no name) */
      mask[6] = 1; /* flag for changing delay, for next frame only */
      mask[7] = 0; /* flag for changing frame timeout */
      mask[8] = 1; /* flag for changing frame clipping for next frame */
      mask[9] = 0; /* flag for changing frame sync_id */
      PNGLong(mask + 10, (png_uint_32)(0L)); /* temporary 0 delay */
      mask[14] = 0; /* clipping boundaries delta type */
      PNGLong(mask + 15, (png_uint_32)(p_cp->page.__user)); /* left cb */
      PNGLong(mask + 19, (png_uint_32)(p_cp->page.__user + namelen));
      PNGLong(mask + 23, (png_uint_32)(p_cp->page.repeat)); /* top cb */
      PNGLong(mask + 27, (png_uint_32)(p_cp->page.repeat + tile_width));
      (void)WriteBlob(y1, 31, mask);
      (void)WriteBlobMSBULong(y1, crc32(0, mask, 31));
      p_cp->old_framing_mode = 4;
      p_cp->framing_mode = 1;
    } else
      p_cp->framing_mode = 3;
  }
  if (p_cp->write_mng && !p_cp->need_fram && ((int)y1->dispose == 3))
    png_error(stream, "Cannot convert GIF with disposal method 3 to MNG-LC"); /*
Free PNG resources.
*/
  png_destroy_write_struct(&stream, &rows);
  off = RelinquishVirtualMemory(off);
  if (m != MagickFalse)
    (void)CloseBlob(y1);
  avail_in = DestroyImageInfo(avail_in);
  y1 = DestroyImage(y1); /* Store bit depth actually written */
  u[0] = (char)node;
  u[1] = '\0';
  (void)SetImageProperty(IMimage, "png:bit-depth-written", u, exception);
  if (byte != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif /* }  for navigation to beginning of SETJMP-protected block. Revert to
          *    Throwing an Exception when an error occurs.
          */
      return (MagickTrue); /*  End write one PNG image */
}