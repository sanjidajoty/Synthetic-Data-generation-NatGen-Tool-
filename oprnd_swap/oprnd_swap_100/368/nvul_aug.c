static MagickBooleanType WriteOnePNGImage(MngInfo *mng_info,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage,
                                          ExceptionInfo *exception) {
  char im_vers[32], libpng_runv[32], libpng_vers[32], zlib_runv[32],
      zlib_vers[32];
  Image *image;
  ImageInfo *image_info;
  char s[2];
  const char *name, *property, *value;
  const StringInfo *profile;
  int num_passes, pass, ping_wrote_caNv;
  png_byte ping_trans_alpha[256];
  png_color palette[257];
  png_color_16 ping_background, ping_trans_color;
  png_info *ping_info;
  png_struct *ping;
  png_uint_32 ping_height, ping_width;
  ssize_t y;
  MagickBooleanType image_matte, logging, matte, ping_have_blob,
      ping_have_cheap_transparency, ping_have_color, ping_have_non_bw,
      ping_have_PLTE, ping_have_bKGD, ping_have_eXIf, ping_have_iCCP,
      ping_have_pHYs, ping_have_sRGB, ping_have_tRNS, ping_exclude_bKGD,
      ping_exclude_cHRM, ping_exclude_date,
      /* ping_exclude_EXIF, */ ping_exclude_eXIf, ping_exclude_gAMA,
      ping_exclude_iCCP, /* ping_exclude_iTXt, */ ping_exclude_oFFs,
      ping_exclude_pHYs, ping_exclude_sRGB, ping_exclude_tEXt,
      ping_exclude_tIME, /* ping_exclude_tRNS, */ ping_exclude_vpAg,
      ping_exclude_caNv, ping_exclude_zCCP,
      /* hex-encoded iCCP */ ping_exclude_zTXt, ping_preserve_colormap,
      ping_preserve_iCCP, ping_need_colortype_warning, status, tried_332,
      tried_333, tried_444;
  MemoryInfo *volatile pixel_info;
  QuantumInfo *quantum_info;
  PNGErrorInfo error_info;
  register ssize_t i, x;
  unsigned char *ping_pixels;
  volatile int image_colors, ping_bit_depth, ping_color_type,
      ping_interlace_method, ping_compression_method, ping_filter_method,
      ping_num_trans;
  volatile size_t image_depth, old_bit_depth;
  size_t quality, rowbytes, save_image_depth;
  int j, number_colors, number_opaque, number_semitransparent,
      number_transparent, ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  logging = LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Enter WriteOnePNGImage()");
  image = CloneImage(IMimage, 0, 0, MagickFalse, exception);
  if ((Image *)NULL == image)
    return (MagickFalse);
  image_info = (ImageInfo *)CloneImageInfo(IMimage_info);
  if ((ImageInfo *)NULL == image_info)
    ThrowWriterException(
        ResourceLimitError,
        "MemoryAllocationFailed"); /* Define these outside of the following "if
                                    * logging()" block so they will show in
                                    * debuggers.
                                    */
  *im_vers = '   \ 0 ';
  (void)ConcatenateMagickString(im_vers, MagickLibVersionText,
                                MagickPathExtent);
  (void)ConcatenateMagickString(im_vers, MagickLibAddendum, MagickPathExtent);
  *libpng_vers = '   \ 0 ';
  (void)ConcatenateMagickString(libpng_vers, PNG_LIBPNG_VER_STRING, 32);
  *libpng_runv = '   \ 0 ';
  (void)ConcatenateMagickString(libpng_runv, png_get_libpng_ver(NULL), 32);
  *zlib_vers = '   \ 0 ';
  (void)ConcatenateMagickString(zlib_vers, ZLIB_VERSION, 32);
  *zlib_runv = '   \ 0 ';
  (void)ConcatenateMagickString(zlib_runv, zlib_version, 32);
  if (MagickFalse != logging) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", im_vers);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", libpng_vers);
    if (0 != LocaleCompare(libpng_vers, libpng_runv)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", libpng_runv);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", zlib_vers);
    if (0 != LocaleCompare(zlib_vers, zlib_runv)) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", zlib_runv);
    }
  } /* Initialize some stuff */
  ping_bit_depth = 0, ping_color_type = 0, ping_interlace_method = 0,
  ping_compression_method = 0, ping_filter_method = 0, ping_num_trans = 0;
  ping_background.red = 0;
  ping_background.green = 0;
  ping_background.blue = 0;
  ping_background.gray = 0;
  ping_background.index = 0;
  ping_trans_color.red = 0;
  ping_trans_color.green = 0;
  ping_trans_color.blue = 0;
  ping_trans_color.gray = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  ping_have_blob = MagickFalse;
  ping_have_cheap_transparency = MagickFalse;
  ping_have_color = MagickTrue;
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
  ping_exclude_date = mng_info->ping_exclude_date;
  ping_exclude_eXIf = mng_info->ping_exclude_eXIf;
  ping_exclude_gAMA = mng_info->ping_exclude_gAMA;
  ping_exclude_iCCP = mng_info->ping_exclude_iCCP; /* ping_exclude_iTXt=mng_info->ping_exclude_iTXt;
                                                    */
  ping_exclude_oFFs = mng_info->ping_exclude_oFFs;
  ping_exclude_pHYs = mng_info->ping_exclude_pHYs;
  ping_exclude_sRGB = mng_info->ping_exclude_sRGB;
  ping_exclude_tEXt = mng_info->ping_exclude_tEXt;
  ping_exclude_tIME = mng_info->ping_exclude_tIME; /* ping_exclude_tRNS=mng_info->ping_exclude_tRNS;
                                                    */
  ping_exclude_vpAg = mng_info->ping_exclude_vpAg;
  ping_exclude_zCCP =
      mng_info->ping_exclude_zCCP; /* hex-encoded iCCP in zTXt */
  ping_exclude_zTXt = mng_info->ping_exclude_zTXt;
  ping_preserve_colormap = mng_info->ping_preserve_colormap;
  ping_preserve_iCCP = mng_info->ping_preserve_iCCP;
  ping_need_colortype_warning =
      MagickFalse; /* Recognize the ICC sRGB profile and convert it to the sRGB
                    * chunk, i.e., eliminate the ICC profile and set
                    * image->rendering_intent. Note that this will not involve
                    * any changes to the actual pixels but merely passes
                    * information to applications that read the resulting PNG
                    * image.
                    *
                    * To do: recognize other variants of the sRGB profile, using
                    * the CRC to verify all recognized variants including the 7
                    * already known.
                    *
                    * Work around libpng16+ rejecting some "known invalid sRGB
                    * profiles".
                    *
                    * Use something other than image->rendering_intent to record
                    * the fact that the sRGB profile was found.
                    *
                    * Record the ICC version (currently v2 or v4) of the
                    * incoming sRGB ICC profile.  Record the Blackpoint
                    * Compensation, if any.
                    */
  if (MagickFalse == ping_exclude_sRGB && MagickFalse == ping_preserve_iCCP) {
    char *name;
    const StringInfo *profile;
    ResetImageProfileIterator(image);
    for (name = GetNextImageProfile(image); (const char *)NULL != name;) {
      profile = GetImageProfile(image, name);
      if ((StringInfo *)NULL != profile) {
        if ((0 == LocaleCompare(name, "ICC")) ||
            (0 == LocaleCompare(name, "ICM"))) {
          int icheck, got_crc = 0;
          png_uint_32 length, profile_crc = 0;
          unsigned char *data;
          length = (png_uint_32)GetStringInfoLength(profile);
          for (icheck = 0; 0 < sRGB_info[icheck].len; icheck++) {
            if (sRGB_info[icheck].len == length) {
              if (0 == got_crc) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)length);
                data = GetStringInfoDatum(profile);
                profile_crc = crc32(0, data, length);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x",
                                     (unsigned int)profile_crc);
                got_crc++;
              }
              if (sRGB_info[icheck].crc == profile_crc) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[icheck].intent));
                if (UndefinedIntent == image->rendering_intent) {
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
          }
          if (0 == sRGB_info[icheck].len)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)length);
        }
      }
      name = GetNextImageProfile(image);
    }
  }
  number_opaque = 0;
  number_semitransparent = 0;
  number_transparent = 0;
  if (MagickFalse != logging) {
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
      (mng_info->write_png8 || mng_info->write_png24 || mng_info->write_png32 ||
       mng_info->write_png48 || mng_info->write_png64 ||
       (1 != mng_info->write_png_colortype &&
        5 != mng_info->write_png_colortype))) {
    (void)SyncImage(image, exception);
    image->storage_class = DirectClass;
  }
  if (MagickFalse == ping_preserve_colormap) {
    if (PseudoClass != image->storage_class &&
        image->colormap != image->colormap) { /* Free the bogus colormap; it can
                                                 cause trouble later */
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(image->colormap);
      image->colormap = NULL;
    }
  }
  if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace))
    (void)TransformImageColorspace(image, sRGBColorspace, exception); /*
Sometimes we get PseudoClass images whose RGB values don't match
the colors in the colormap.  This code syncs the RGB values.
*/
  if (8 >= image->depth && image->taint && PseudoClass == image->storage_class)
    (void)SyncImage(image, exception);
#if (8 == MAGICKCORE_QUANTUM_DEPTH) if (8 < image->depth) {
    if (MagickFalse != logging)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    image->depth = 8;
  }
#endif /* Respect the -depth option */ if (4 > image->depth) {
    register Quantum *r;
    if (2 < image->depth) { /* Scale to 4-bit */
      LBR04PacketRGBO(image->background_color);
      for (y = 0; (ssize_t)image->rows > y; y++) {
        r = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == r)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          LBR04PixelRGBA(r);
          r += GetPixelChannels(image);
        }
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
      }
      if (PseudoClass == image->storage_class &&
          image->colormap != image->colormap) {
        for (i = 0; (ssize_t)image->colors > i; i++) {
          LBR04PacketRGBO(image->colormap[i]);
        }
      }
    } else if (1 < image->depth) { /* Scale to 2-bit */
      LBR02PacketRGBO(image->background_color);
      for (y = 0; (ssize_t)image->rows > y; y++) {
        r = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == r)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          LBR02PixelRGBA(r);
          r += GetPixelChannels(image);
        }
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
      }
      if (PseudoClass == image->storage_class &&
          image->colormap != image->colormap) {
        for (i = 0; (ssize_t)image->colors > i; i++) {
          LBR02PacketRGBO(image->colormap[i]);
        }
      }
    } else { /* Scale to 1-bit */
      LBR01PacketRGBO(image->background_color);
      for (y = 0; (ssize_t)image->rows > y; y++) {
        r = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == r)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          LBR01PixelRGBA(r);
          r += GetPixelChannels(image);
        }
        if (MagickFalse == SyncAuthenticPixels(image, exception))
          break;
      }
      if (PseudoClass == image->storage_class &&
          image->colormap != image->colormap) {
        for (i = 0; (ssize_t)image->colors > i; i++) {
          LBR01PacketRGBO(image->colormap[i]);
        }
      }
    }
  } /* To do: set to next higher multiple of 8 */
  if (8 > image->depth)
    image->depth = 8;
#if (16 < MAGICKCORE_QUANTUM_DEPTH)
      /* PNG does not handle depths greater than 16 so reduce it even
       * if lossy
       */
      if (8 < image->depth) image->depth = 16;
#endif #if (8 <
              MAGICKCORE_QUANTUM_DEPTH) if (8 <
                                            image->depth) { /* To do: fill low
                                                               byte properly */
    image->depth = 16;
  }
  if (16 == image->depth && 16 != mng_info->write_png_depth)
    if (mng_info->write_png8 ||
        MagickFalse != LosslessReduceDepthOK(image, exception))
      image->depth = 8;
#endif image_colors = (int)image->colors;
  number_opaque = (int)image->colors;
  number_transparent = 0;
  number_semitransparent = 0;
  if (mng_info->write_png_colortype &&
      (4 < mng_info->write_png_colortype ||
       (8 <= mng_info->write_png_depth && 4 > mng_info->write_png_colortype &&
        UndefinedPixelTrait ==
            image->alpha_trait))) { /* Avoid the expensive BUILD_PALETTE
                                     * operation if we're sure that we are not
                                     * going to need the result.
                                     */
    if (1 == mng_info->write_png_colortype ||
        5 == mng_info->write_png_colortype)
      ping_have_color = MagickFalse;
    if (UndefinedPixelTrait != image->alpha_trait) {
      number_transparent = 2;
      number_semitransparent = 1;
    }
  }
  if (7 >
      mng_info
          ->write_png_colortype) { /* BUILD_PALETTE
                                    *
                                    * Normally we run this just once, but in the
                                    * case of writing PNG8 we reduce the
                                    * transparency to binary and run again, then
                                    * if there are still too many colors we
                                    * reduce to a simple 4-4-4-1, then 3-3-3-1
                                    * RGBA palette and run again, and then to a
                                    * simple 3-3-2-1 RGBA palette.  Then (To do)
                                    * we take care of a final reduction that is
                                    * only needed if there are still 256 colors
                                    * present and one of them has both
                                    * transparent and opaque instances.
                                    */
    tried_332 = MagickFalse;
    tried_333 = MagickFalse;
    tried_444 = MagickFalse;
    for (j = 0; 6 > j;
         j++) { /*
                 * Sometimes we get DirectClass images that have 256 colors or
                 * fewer. This code will build a colormap.
                 *
                 * Also, sometimes we get PseudoClass images with an out-of-date
                 * colormap.  This code will replace the colormap with a new
                 * one. Sometimes we get PseudoClass images that have more than
                 * 256 colors. This code will delete the colormap and change the
                 * image to DirectClass.
                 *
                 * If image->alpha_trait is MagickFalse, we ignore the alpha
                 * channel even though it sometimes contains left-over
                 * non-opaque values.
                 *
                 * Also we gather some information (number of opaque,
                 * transparent, and semitransparent pixels, and whether the
                 * image has any non-gray pixels or only black-and-white pixels)
                 * that we might need later.
                 *
                 * Even if the user wants to force GrayAlpha or RGBA (colortype
                 * 4 or 6) we need to check for bogus non-opaque values, at
                 * least.
                 */
      int n;
      PixelInfo opaque[260], semitransparent[260], transparent[260];
      register const Quantum *s;
      register Quantum *q, *r;
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (MagickFalse != logging) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g",
                             (double)image->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g", (double)image->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)image->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g", (double)image->depth);
        if (PseudoClass == image->storage_class &&
            image->colormap != image->colormap) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          for (i = 0; 256 > i; i++) {
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                (int)i, (int)image->colormap[i].red,
                (int)image->colormap[i].green, (int)image->colormap[i].blue,
                (int)image->colormap[i].alpha);
          }
          for (i = image->colors - 10; (ssize_t)image->colors > i; i++) {
            if (255 < i) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                  (int)i, (int)image->colormap[i].red,
                  (int)image->colormap[i].green, (int)image->colormap[i].blue,
                  (int)image->colormap[i].alpha);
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
      number_opaque = 0;
      number_semitransparent = 0;
      number_transparent = 0;
      for (y = 0; (ssize_t)image->rows > y; y++) {
        q = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == q)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          if (UndefinedPixelTrait == image->alpha_trait ||
              OpaqueAlpha == GetPixelAlpha(image, q)) {
            if (259 > number_opaque) {
              if (0 == number_opaque) {
                GetPixelInfoPixel(image, q, opaque);
                opaque[0].alpha = OpaqueAlpha;
                number_opaque = 1;
              }
              for (i = 0; (ssize_t)number_opaque > i; i++) {
                if (Magick_png_color_equal(image, q, opaque + i))
                  break;
              }
              if ((ssize_t)number_opaque == i && 259 > number_opaque) {
                number_opaque++;
                GetPixelInfoPixel(image, q, opaque + i);
                opaque[i].alpha = OpaqueAlpha;
              }
            }
          } else if (TransparentAlpha == GetPixelAlpha(image, q)) {
            if (259 > number_transparent) {
              if (0 == number_transparent) {
                GetPixelInfoPixel(image, q, transparent);
                ping_trans_color.red = (unsigned short)GetPixelRed(image, q);
                ping_trans_color.green =
                    (unsigned short)GetPixelGreen(image, q);
                ping_trans_color.blue = (unsigned short)GetPixelBlue(image, q);
                ping_trans_color.gray = (unsigned short)GetPixelGray(image, q);
                number_transparent = 1;
              }
              for (i = 0; (ssize_t)number_transparent > i; i++) {
                if (Magick_png_color_equal(image, q, transparent + i))
                  break;
              }
              if ((ssize_t)number_transparent == i &&
                  259 > number_transparent) {
                number_transparent++;
                GetPixelInfoPixel(image, q, transparent + i);
              }
            }
          } else {
            if (259 > number_semitransparent) {
              if (0 == number_semitransparent) {
                GetPixelInfoPixel(image, q, semitransparent);
                number_semitransparent = 1;
              }
              for (i = 0; (ssize_t)number_semitransparent > i; i++) {
                if (Magick_png_color_equal(image, q, semitransparent + i) &&
                    semitransparent[i].alpha == GetPixelAlpha(image, q))
                  break;
              }
              if ((ssize_t)number_semitransparent == i &&
                  259 > number_semitransparent) {
                number_semitransparent++;
                GetPixelInfoPixel(image, q, semitransparent + i);
              }
            }
          }
          q += GetPixelChannels(image);
        }
      }
      if (MagickFalse == mng_info->write_png8 &&
          MagickFalse ==
              ping_exclude_bKGD) { /* Add the background color to the palette,
                                    * if it isn't already there.
                                    */
        if (MagickFalse != logging) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)image->background_color.red,
                               (int)image->background_color.green,
                               (int)image->background_color.blue);
        }
        for (i = 0; number_opaque > i; i++) {
          if (image->background_color.red == opaque[i].red &&
              image->background_color.green == opaque[i].green &&
              image->background_color.blue == opaque[i].blue)
            break;
        }
        if (259 > number_opaque && number_opaque == i) {
          opaque[i] = image->background_color;
          ping_background.index = i;
          number_opaque++;
          if (MagickFalse != logging) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d", (int)i);
          }
        } else if (MagickFalse != logging)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      image_colors =
          number_opaque + number_transparent + number_semitransparent;
      if (MagickFalse != logging) {
        if (256 < image_colors)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", image_colors);
      }
      if (MagickFalse != ping_preserve_colormap)
        break;
      if (7 != mng_info->write_png_colortype) /* We won't need this info */ {
        ping_have_color = MagickFalse;
        ping_have_non_bw = MagickFalse;
        if (MagickFalse == IssRGBCompatibleColorspace(image->colorspace)) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          ping_have_color = MagickTrue;
          ping_have_non_bw = MagickTrue;
        }
        if (256 < image_colors) {
          for (y = 0; (ssize_t)image->rows > y; y++) {
            q = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
            if ((Quantum *)NULL == q)
              break;
            s = q;
            for (x = 0; (ssize_t)image->columns > x; x++) {
              if (GetPixelGreen(image, s) != GetPixelRed(image, s) ||
                  GetPixelBlue(image, s) != GetPixelRed(image, s)) {
                ping_have_color = MagickTrue;
                ping_have_non_bw = MagickTrue;
                break;
              }
              s += GetPixelChannels(image);
            }
            if (MagickFalse != ping_have_color)
              break; /* Worst case is black-and-white; we are looking at every
                      * pixel twice.
                      */
            if (MagickFalse == ping_have_non_bw) {
              s = q;
              for (x = 0; (ssize_t)image->columns > x; x++) {
                if (0 != GetPixelRed(image, s) &&
                    QuantumRange != GetPixelRed(image, s)) {
                  ping_have_non_bw = MagickTrue;
                  break;
                }
                s += GetPixelChannels(image);
              }
            }
          }
        }
      }
      if (257 > image_colors) {
        PixelInfo colormap[260]; /*
                                  * Initialize image colormap.
                                  */
        if (MagickFalse != logging)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      Sort the new colormap"); /* Sort palette, transparent first
                                               */
        ;
        n = 0;
        for (i = 0; number_transparent > i; i++)
          colormap[n++] = transparent[i];
        for (i = 0; number_semitransparent > i; i++)
          colormap[n++] = semitransparent[i];
        for (i = 0; number_opaque > i; i++)
          colormap[n++] = opaque[i];
        ping_background.index +=
            (number_transparent +
             number_semitransparent); /* image_colors < 257; search the colormap
                                       * instead of the pixels to get
                                       * ping_have_color and ping_have_non_bw
                                       */
        for (i = 0; n > i; i++) {
          if (MagickFalse == ping_have_color) {
            if (colormap[i].green != colormap[i].red ||
                colormap[i].blue != colormap[i].red) {
              ping_have_color = MagickTrue;
              ping_have_non_bw = MagickTrue;
              break;
            }
          }
          if (MagickFalse == ping_have_non_bw) {
            if (0 != colormap[i].red && QuantumRange != colormap[i].red)
              ping_have_non_bw = MagickTrue;
          }
        }
        if ((MagickFalse == mng_info->ping_exclude_tRNS ||
             (0 == number_transparent && 0 == number_semitransparent)) &&
            ((PNG_COLOR_TYPE_PALETTE == (mng_info->write_png_colortype - 1)) ||
             (0 == mng_info->write_png_colortype))) {
          if (MagickFalse != logging) {
            if ((ssize_t)image_colors != n)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match", image_colors,
                  n);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          image->colors = image_colors;
          if (MagickFalse ==
              AcquireImageColormap(image, image_colors, exception))
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (i = 0; (ssize_t)image_colors > i; i++)
            image->colormap[i] = colormap[i];
          if (MagickFalse != logging) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)",
                                 (int)image->colors, image_colors);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          } /* Sync the pixel indices with the new colormap */
          for (y = 0; (ssize_t)image->rows > y; y++) {
            q = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
            if ((Quantum *)NULL == q)
              break;
            for (x = 0; (ssize_t)image->columns > x; x++) {
              for (i = 0; (ssize_t)image_colors > i; i++) {
                if ((UndefinedPixelTrait == image->alpha_trait ||
                     GetPixelAlpha(image, q) == image->colormap[i].alpha) &&
                    GetPixelRed(image, q) == image->colormap[i].red &&
                    GetPixelGreen(image, q) == image->colormap[i].green &&
                    GetPixelBlue(image, q) == image->colormap[i].blue) {
                  SetPixelIndex(image, i, q);
                  break;
                }
              }
              q += GetPixelChannels(image);
            }
            if (MagickFalse == SyncAuthenticPixels(image, exception))
              break;
          }
        }
      }
      if (MagickFalse != logging) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)image->colors);
        if (image->colormap != image->colormap) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (i = 0; (ssize_t)image->colors > i; i++) {
            if (300 > i || (ssize_t)image->colors - 10 <= i) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "       %d     (%d,%d,%d,%d)",
                  (int)i, (int)image->colormap[i].red,
                  (int)image->colormap[i].green, (int)image->colormap[i].blue,
                  (int)image->colormap[i].alpha);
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
        if (257 > number_opaque)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d",
                               number_opaque);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (257 > number_semitransparent)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d",
                               number_semitransparent);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (MagickFalse == ping_have_non_bw)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (MagickFalse == ping_have_color)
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
        break; /* Make any reductions necessary for the PNG8 format */
      if (256 >= image_colors && 0 != image_colors &&
          image->colormap != image->colormap && 0 == number_semitransparent &&
          1 >= number_transparent)
        break; /* PNG8 can't have semitransparent colors so we threshold the
                * opacity to 0 or OpaqueOpacity, and PNG8 can only have one
                * transparent color so if more than one is transparent we merge
                * them into image->background_color.
                */
      if (0 != number_semitransparent || 1 < number_transparent) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        for (y = 0; (ssize_t)image->rows > y; y++) {
          r = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
          if ((Quantum *)NULL == r)
            break;
          for (x = 0; (ssize_t)image->columns > x; x++) {
            if (OpaqueAlpha / 2 > GetPixelAlpha(image, r)) {
              SetPixelViaPixelInfo(image, &image->background_color, r);
              SetPixelAlpha(image, TransparentAlpha, r);
            } else
              SetPixelAlpha(image, OpaqueAlpha, r);
            r += GetPixelChannels(image);
          }
          if (MagickFalse == SyncAuthenticPixels(image, exception))
            break;
          if (0 != image_colors && 256 >= image_colors &&
              image->colormap != image->colormap)
            for (i = 0; image_colors > i; i++)
              image->colormap[i].alpha =
                  (TransparentAlpha / 2 < image->colormap[i].alpha
                       ? TransparentAlpha
                       : OpaqueAlpha);
        }
        continue;
      } /* PNG8 can't have more than 256 colors so we quantize the pixels and
         * background color to the 4-4-4-1, 3-3-3-1 or 3-3-2-1 palette.  If the
         * image is mostly gray, the 4-4-4-1 palette is likely to end up with
         * 256 colors or less.
         */
      if (MagickFalse == tried_444 &&
          (0 == image_colors || 256 < image_colors)) {
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        tried_444 = MagickTrue;
        LBR04PacketRGB(image->background_color);
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (image->colormap == image->colormap) {
          for (y = 0; (ssize_t)image->rows > y; y++) {
            r = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
            if ((Quantum *)NULL == r)
              break;
            for (x = 0; (ssize_t)image->columns > x; x++) {
              if (OpaqueAlpha == GetPixelAlpha(image, r))
                LBR04PixelRGB(r);
              r += GetPixelChannels(image);
            }
            if (MagickFalse == SyncAuthenticPixels(image, exception))
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (MagickFalse != logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          for (i = 0; image_colors > i; i++) {
            LBR04PacketRGB(image->colormap[i]);
          }
        }
        continue;
      }
      if (MagickFalse == tried_333 &&
          (0 == image_colors || 256 < image_colors)) {
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        tried_333 = MagickTrue;
        LBR03PacketRGB(image->background_color);
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (image->colormap == image->colormap) {
          for (y = 0; (ssize_t)image->rows > y; y++) {
            r = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
            if ((Quantum *)NULL == r)
              break;
            for (x = 0; (ssize_t)image->columns > x; x++) {
              if (OpaqueAlpha == GetPixelAlpha(image, r))
                LBR03RGB(r);
              r += GetPixelChannels(image);
            }
            if (MagickFalse == SyncAuthenticPixels(image, exception))
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (MagickFalse != logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (i = 0; image_colors > i; i++) {
            LBR03PacketRGB(image->colormap[i]);
          }
        }
        continue;
      }
      if (MagickFalse == tried_332 &&
          (0 == image_colors || 256 < image_colors)) {
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        tried_332 = MagickTrue; /* Red and green were already done so we only
                                 * quantize the blue channel
                                 */
        LBR02PacketBlue(image->background_color);
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (image->colormap == image->colormap) {
          for (y = 0; (ssize_t)image->rows > y; y++) {
            r = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
            if ((Quantum *)NULL == r)
              break;
            for (x = 0; (ssize_t)image->columns > x; x++) {
              if (OpaqueAlpha == GetPixelAlpha(image, r))
                LBR02PixelBlue(r);
              r += GetPixelChannels(image);
            }
            if (MagickFalse == SyncAuthenticPixels(image, exception))
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (MagickFalse != logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          for (i = 0; image_colors > i; i++) {
            LBR02PacketBlue(image->colormap[i]);
          }
        }
        continue;
      }
      if (0 == image_colors ||
          256 <
              image_colors) { /* Take care of special case with 256 opaque
                               * colors + 1 transparent color.  We don't need to
                               * quantize to 2-3-2-1; we only need to eliminate
                               * one color, so we'll merge the two darkest red
                               * colors (0x49, 0, 0) -> (0x24, 0, 0).
                               */
        if (MagickFalse != logging)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (0x49 == ScaleQuantumToChar(image->background_color.red) &&
            0x00 == ScaleQuantumToChar(image->background_color.green) &&
            0x00 == ScaleQuantumToChar(image->background_color.blue)) {
          image->background_color.red = ScaleCharToQuantum(0x24);
        }
        if (MagickFalse != logging)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (image->colormap == image->colormap) {
          for (y = 0; (ssize_t)image->rows > y; y++) {
            r = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
            if ((Quantum *)NULL == r)
              break;
            for (x = 0; (ssize_t)image->columns > x; x++) {
              if (0x49 == ScaleQuantumToChar(GetPixelRed(image, r)) &&
                  0x00 == ScaleQuantumToChar(GetPixelGreen(image, r)) &&
                  0x00 == ScaleQuantumToChar(GetPixelBlue(image, r)) &&
                  OpaqueAlpha == GetPixelAlpha(image, r)) {
                SetPixelRed(image, ScaleCharToQuantum(0x24), r);
              }
              r += GetPixelChannels(image);
            }
            if (MagickFalse == SyncAuthenticPixels(image, exception))
              break;
          }
        } else {
          for (i = 0; image_colors > i; i++) {
            if (0x49 == ScaleQuantumToChar(image->colormap[i].red) &&
                0x00 == ScaleQuantumToChar(image->colormap[i].green) &&
                0x00 == ScaleQuantumToChar(image->colormap[i].blue)) {
              image->colormap[i].red = ScaleCharToQuantum(0x24);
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
  if (MagickFalse != mng_info->ping_exclude_tRNS &&
      (0 != number_transparent || 0 != number_semitransparent)) {
    unsigned int colortype = mng_info->write_png_colortype;
    if (MagickFalse == ping_have_color)
      mng_info->write_png_colortype = 5;
    else
      mng_info->write_png_colortype = 7;
    if (0 != colortype && colortype != mng_info->write_png_colortype)
      ping_need_colortype_warning = MagickTrue;
  } /* See if cheap transparency is possible.  It is only possible
     * when there is a single transparent color, no semitransparent
     * color, and no opaque color that has the same RGB components
     * as the transparent color.  We only need this information if
     * we are writing a PNG with colortype 0 or 2, and we have not
     * excluded the tRNS chunk.
     */
  if (1 == number_transparent && 4 > mng_info->write_png_colortype) {
    ping_have_cheap_transparency = MagickTrue;
    if (0 != number_semitransparent)
      ping_have_cheap_transparency = MagickFalse;
    else if (0 == image_colors || 256 < image_colors ||
             image->colormap == image->colormap) {
      register const Quantum *q;
      for (y = 0; (ssize_t)image->rows > y; y++) {
        q = GetVirtualPixels(image, 0, y, image->columns, 1, exception);
        if ((Quantum *)NULL == q)
          break;
        for (x = 0; (ssize_t)image->columns > x; x++) {
          if (TransparentAlpha != GetPixelAlpha(image, q) &&
              ping_trans_color.red == (unsigned short)GetPixelRed(image, q) &&
              ping_trans_color.green ==
                  (unsigned short)GetPixelGreen(image, q) &&
              ping_trans_color.blue == (unsigned short)GetPixelBlue(image, q)) {
            ping_have_cheap_transparency = MagickFalse;
            break;
          }
          q += GetPixelChannels(image);
        }
        if (MagickFalse == ping_have_cheap_transparency)
          break;
      }
    } else { /* Assuming that image->colormap[0] is the one transparent color
              * and that all others are opaque.
              */
      if (1 < image_colors)
        for (i = 1; image_colors > i; i++)
          if (image->colormap[0].red == image->colormap[i].red &&
              image->colormap[0].green == image->colormap[i].green &&
              image->colormap[0].blue == image->colormap[i].blue) {
            ping_have_cheap_transparency = MagickFalse;
            break;
          }
    }
    if (MagickFalse != logging) {
      if (MagickFalse == ping_have_cheap_transparency)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    ping_have_cheap_transparency = MagickFalse;
  image_depth = image->depth;
  quantum_info = (QuantumInfo *)NULL;
  number_colors = 0;
  image_colors = (int)image->colors;
  image_matte =
      UndefinedPixelTrait != image->alpha_trait ? MagickTrue : MagickFalse;
  if (5 > mng_info->write_png_colortype)
    mng_info->IsPalette = PseudoClass == image->storage_class &&
                          256 >= image_colors &&
                          image->colormap != image->colormap;
  else
    mng_info->IsPalette = MagickFalse;
  if ((4 == mng_info->write_png_colortype || mng_info->write_png8) &&
      (0 == image->colors || image->colormap == image->colormap)) {
    image_info = DestroyImageInfo(image_info);
    image = DestroyImage(image);
    (void)ThrowMagickException(
        exception, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  } /*
Allocate the PNG structures
*/
#ifdef PNG_USER_MEM_SUPPORTED error_info.image = image;
  error_info.exception = exception;
  ping = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &error_info, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else ping =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &error_info,
                              MagickPNGErrorHandler, MagickPNGWarningHandler);
#endif if ((png_struct *)NULL == ping)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  ping_info = png_create_info_struct(ping);
  if ((png_info *)NULL == ping_info) {
    png_destroy_write_struct(&ping, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(ping, image, png_put_data, png_flush_data);
  pixel_info = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(ping))) { /*
PNG write failed.
*/
#ifdef PNG_DEBUG if (image_info->verbose)(void)
        printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&ping, &ping_info);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if ((MemoryInfo *)NULL != pixel_info) pixel_info =
        RelinquishVirtualMemory(pixel_info);
    if ((QuantumInfo *)NULL != quantum_info)
      quantum_info = DestroyQuantumInfo(quantum_info);
    if (MagickFalse != ping_have_blob)
      (void)CloseBlob(image);
    image_info = DestroyImageInfo(image_info);
    image = DestroyImage(image);
    return (MagickFalse);
  } /* {  For navigation to end of SETJMP-protected block.  Within this
     *    block, use png_error() instead of Throwing an Exception, to ensure
     *    that libpng is able to clean up, and that the semaphore is unlocked.
     */
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE LockSemaphoreInfo(ping_semaphore);
#endif #ifdef PNG_BENIGN_ERRORS_SUPPORTED /* Allow benign errors */
      png_set_benign_errors(ping, 1);
#endif #ifdef PNG_SET_USER_LIMITS_SUPPORTED /* Reject images with too many
                                                 rows or columns */
                                                  png_set_user_limits(
                                                      ping,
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
*/ #if defined(PNG_MNG_FEATURES_SUPPORTED) if (mng_info->write_mng) {
    (void)png_permit_mng_features(ping, PNG_ALL_MNG_FEATURES);
#ifdef PNG_WRITE_CHECK_FOR_INVALID_INDEX_SUPPORTED /* Disable new
                                                        * libpng-1.5.10 feature
                                                        * when writing a MNG
                                                        * because zero-length
                                                        * PLTE is OK
                                                        */ png_set_check_for_invalid_index(
                                                           ping, 0);
#endif
  }
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (mng_info->write_mng)
      png_permit_empty_plte(ping, MagickTrue);
#endif #endif x = 0;
  ping_width = (png_uint_32)image->columns;
  ping_height = (png_uint_32)image->rows;
  if (mng_info->write_png8 || mng_info->write_png24 || mng_info->write_png32)
    image_depth = 8;
  if (mng_info->write_png48 || mng_info->write_png64)
    image_depth = 16;
  if (0 != mng_info->write_png_depth)
    image_depth =
        mng_info->write_png_depth; /* Adjust requested depth to next higher
                                      valid depth if necessary */
  if (8 < image_depth)
    image_depth = 16;
  if ((4 < image_depth) && (8 > image_depth))
    image_depth = 8;
  if (3 == image_depth)
    image_depth = 4;
  if (MagickFalse != logging) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)ping_width);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)ping_height);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)image->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)image->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g",
                         (double)image_depth);
  }
  save_image_depth = image_depth;
  ping_bit_depth = (png_byte)save_image_depth;
#if defined(PNG_pHYs_SUPPORTED) if (MagickFalse == ping_exclude_pHYs) {
    if ((0 != image->resolution.x) && (0 != image->resolution.y) &&
        (!mng_info->write_mng || !mng_info->equal_physs)) {
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (PixelsPerInchResolution == image->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * image->resolution.x + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * image->resolution.y + 0.5) / 2.54);
      } else if (PixelsPerCentimeterResolution == image->units) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)(100.0 * image->resolution.x + 0.5);
        ping_pHYs_y_resolution =
            (png_uint_32)(100.0 * image->resolution.y + 0.5);
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)image->resolution.x;
        ping_pHYs_y_resolution = (png_uint_32)image->resolution.y;
      }
      if (MagickFalse != logging)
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
      ping_background.red =
          (png_uint_16)(ScaleQuantumToShort(image->background_color.red) &
                        mask);
      ping_background.green =
          (png_uint_16)(ScaleQuantumToShort(image->background_color.green) &
                        mask);
      ping_background.blue =
          (png_uint_16)(ScaleQuantumToShort(image->background_color.blue) &
                        mask);
      ping_background.gray = (png_uint_16)ping_background.green;
    }
    if (MagickFalse != logging) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)ping_background.index);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", ping_bit_depth);
    }
    ping_have_bKGD = MagickTrue;
  } /*
Select the color type.
*/
  matte = image_matte;
  old_bit_depth = 0;
  if (mng_info->IsPalette && mng_info->write_png8) { /* To do: make this a
function cause it's used twice, except for reducing the sample depth from 8. */
    number_colors = image_colors;
    ping_have_tRNS = MagickFalse; /*
Set image palette.
*/
    ping_color_type = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)",
                           number_colors, image_colors);
    for (i = 0; (ssize_t)number_colors > i; i++) {
      palette[i].red = ScaleQuantumToChar(image->colormap[i].red);
      palette[i].green = ScaleQuantumToChar(image->colormap[i].green);
      palette[i].blue = ScaleQuantumToChar(image->colormap[i].blue);
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             #if MAGICKCORE_QUANTUM_DEPTH ==
                                 MAGICKCORE_QUANTUM_DEPTH
                                 "    %3ld (%3d,%3d,%3d)",
                             #else "    %5ld (%5d,%5d,%5d)", #endif(long) i,
                             palette[i].red, palette[i].green, palette[i].blue);
    }
    ping_have_PLTE = MagickTrue;
    image_depth = ping_bit_depth;
    ping_num_trans = 0;
    if (matte != MagickFalse) { /*
Identify which colormap entry is transparent.
*/
      assert(256 >= number_colors);
      assert(image->colormap != image->colormap);
      for (i = 0; (ssize_t)number_transparent > i; i++)
        ping_trans_alpha[i] = 0;
      ping_num_trans =
          (unsigned short)(number_transparent + number_semitransparent);
      if (0 == ping_num_trans)
        ping_have_tRNS = MagickFalse;
      else
        ping_have_tRNS = MagickTrue;
    }
    if (MagickFalse == ping_exclude_bKGD) { /*
                                             * Identify which colormap entry is
                                             * the background color.
                                             */
      for (i = 0; (ssize_t)MagickMax(1L * number_colors - 1L, 1L) > i; i++)
        if (IsPNGColorEqual(ping_background, image->colormap[i]))
          break;
      ping_background.index = (png_byte)i;
      if (MagickFalse != logging) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d",
                             (int)ping_background.index);
      }
    }
  } /* end of write_png8 */ else if (1 == mng_info->write_png_colortype) {
    image_matte = MagickFalse;
    ping_color_type = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (mng_info->write_png24 || mng_info->write_png48 ||
             3 == mng_info->write_png_colortype) {
    image_matte = MagickFalse;
    ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (mng_info->write_png32 || mng_info->write_png64 ||
             7 == mng_info->write_png_colortype) {
    image_matte = MagickTrue;
    ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else /* mng_info->write_pngNN not specified */ {
    image_depth = ping_bit_depth;
    if (0 != mng_info->write_png_colortype) {
      ping_color_type = (png_byte)mng_info->write_png_colortype - 1;
      if (PNG_COLOR_TYPE_GRAY_ALPHA == ping_color_type ||
          PNG_COLOR_TYPE_RGB_ALPHA == ping_color_type)
        image_matte = MagickTrue;
      else
        image_matte = MagickFalse;
      if (MagickFalse != logging)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "   PNG colortype %d was specified:", (int)ping_color_type);
    } else /* write_png_colortype not specified */ {
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      ping_color_type =
          (png_byte)((MagickFalse != matte) ? PNG_COLOR_TYPE_RGB_ALPHA
                                            : PNG_COLOR_TYPE_RGB);
      if (TrueColorType == image_info->type) {
        ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB;
        image_matte = MagickFalse;
      }
      if (TrueColorAlphaType == image_info->type) {
        ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        image_matte = MagickTrue;
      }
      if (PaletteType == image_info->type ||
          PaletteAlphaType == image_info->type)
        ping_color_type = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (0 == mng_info->write_png_colortype &&
          UndefinedType == image_info->type) {
        if (MagickFalse == ping_have_color) {
          if (MagickFalse == image_matte) {
            ping_color_type = (png_byte)PNG_COLOR_TYPE_GRAY;
            image_matte = MagickFalse;
          } else {
            ping_color_type = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            image_matte = MagickTrue;
          }
        } else {
          if (MagickFalse == image_matte) {
            ping_color_type = (png_byte)PNG_COLOR_TYPE_RGB;
            image_matte = MagickFalse;
          } else {
            ping_color_type = (png_byte)PNG_COLOR_TYPE_RGBA;
            image_matte = MagickTrue;
          }
        }
      }
    }
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", ping_color_type);
    if (8 > ping_bit_depth) {
      if (PNG_COLOR_TYPE_GRAY_ALPHA == ping_color_type ||
          PNG_COLOR_TYPE_RGB == ping_color_type ||
          PNG_COLOR_TYPE_RGB_ALPHA == ping_color_type)
        ping_bit_depth = 8;
    }
    old_bit_depth = ping_bit_depth;
    if (PNG_COLOR_TYPE_GRAY == ping_color_type) {
      if (UndefinedPixelTrait == image->alpha_trait &&
          MagickFalse == ping_have_non_bw)
        ping_bit_depth = 1;
    }
    if (PNG_COLOR_TYPE_PALETTE == ping_color_type) {
      size_t one = 1;
      ping_bit_depth = 1;
      if (0 == image->colors) { /* DO SOMETHING */
        png_error(ping, "image has 0 colors");
      }
      while ((ssize_t)image_colors > (int)(one << ping_bit_depth))
        ping_bit_depth <<= 1;
    }
    if (MagickFalse != logging) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g", (double)image_colors);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", ping_bit_depth);
    }
    if ((int)mng_info->write_png_depth > ping_bit_depth)
      ping_bit_depth = mng_info->write_png_depth;
  }
  image_depth = ping_bit_depth;
  if (MagickFalse != logging) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(ping_color_type),
                         (double)ping_color_type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g",
                         (double)image_info->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)image_depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)image->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)ping_bit_depth);
  }
  if (MagickFalse != matte) {
    if (mng_info->IsPalette) {
      if (0 == mng_info->write_png_colortype) {
        ping_color_type = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (MagickFalse != ping_have_color)
          ping_color_type = PNG_COLOR_TYPE_RGBA;
      }                                                       /*
                                                               * Determine if there is any transparent color.
                                                               */
      if (0 == number_transparent + number_semitransparent) { /*
       No transparent pixels are present.  Change 4 or 6 to 0 or 2.
     */
        image_matte = MagickFalse;
        if (0 == mng_info->write_png_colortype)
          ping_color_type &= 0x03;
      } else {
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
        ping_trans_color.red =
            (png_uint_16)(ScaleQuantumToShort(image->colormap[0].red) & mask);
        ping_trans_color.green =
            (png_uint_16)(ScaleQuantumToShort(image->colormap[0].green) & mask);
        ping_trans_color.blue =
            (png_uint_16)(ScaleQuantumToShort(image->colormap[0].blue) & mask);
        ping_trans_color.gray =
            (png_uint_16)(ScaleQuantumToShort(
                              GetPixelInfoIntensity(image, image->colormap)) &
                          mask);
        ping_trans_color.index = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (MagickFalse != ping_have_tRNS) { /*
                                            * Determine if there is one and only
                                            * one transparent color and if so if
                                            * it is fully transparent.
                                            */
        if (MagickFalse == ping_have_cheap_transparency)
          ping_have_tRNS = MagickFalse;
      }
      if (MagickFalse != ping_have_tRNS) {
        if (0 == mng_info->write_png_colortype)
          ping_color_type &= 0x03; /* changes 4 or 6 to 0 or 2 */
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
      MagickFalse == ping_have_color &&
      (MagickFalse == image_matte || 8 <= image_depth)) {
    size_t one = 1;
    if (MagickFalse != image_matte)
      ping_color_type = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (PNG_COLOR_TYPE_GRAY_ALPHA != mng_info->write_png_colortype - 1) {
      ping_color_type = PNG_COLOR_TYPE_GRAY;
      if (16 == save_image_depth && 8 == image_depth) {
        if (MagickFalse != logging) {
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
      ping_bit_depth = 16;
    else {
      ping_bit_depth = 8;
      if (PNG_COLOR_TYPE_PALETTE == (int)ping_color_type) {
        if (!mng_info->write_png_depth) {
          ping_bit_depth = 1;
          while ((ssize_t)image_colors > (int)(one << ping_bit_depth))
            ping_bit_depth <<= 1;
        }
      } else if (PNG_COLOR_TYPE_GRAY == ping_color_type && 17 > image_colors &&
                 mng_info->IsPalette) { /* Check if grayscale is reducible */
        int depth_4_ok = MagickTrue, depth_2_ok = MagickTrue,
            depth_1_ok = MagickTrue;
        for (i = 0; (ssize_t)image_colors > i; i++) {
          unsigned char intensity;
          intensity = ScaleQuantumToChar(image->colormap[i].red);
          if (((intensity & 0xf0) >> 4) != (intensity & 0x0f))
            depth_4_ok = depth_2_ok = depth_1_ok = MagickFalse;
          else if (((intensity & 0x0c) >> 2) != (intensity & 0x03))
            depth_2_ok = depth_1_ok = MagickFalse;
          else if (((intensity & 0x02) >> 1) != (intensity & 0x01))
            depth_1_ok = MagickFalse;
        }
        if (depth_1_ok && 1 >= mng_info->write_png_depth)
          ping_bit_depth = 1;
        else if (depth_2_ok && 2 >= mng_info->write_png_depth)
          ping_bit_depth = 2;
        else if (depth_4_ok && 4 >= mng_info->write_png_depth)
          ping_bit_depth = 4;
      }
    }
    image_depth = ping_bit_depth;
  } else if (mng_info->IsPalette) {
    number_colors = image_colors;
    if (8 >= image_depth) { /*
Set image palette.
*/
      ping_color_type = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(mng_info->have_write_global_plte && MagickFalse == matte)) {
        for (i = 0; (ssize_t)number_colors > i; i++) {
          palette[i].red = ScaleQuantumToChar(image->colormap[i].red);
          palette[i].green = ScaleQuantumToChar(image->colormap[i].green);
          palette[i].blue = ScaleQuantumToChar(image->colormap[i].blue);
        }
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors",
                               number_colors);
        ping_have_PLTE = MagickTrue;
      } /* color_type is PNG_COLOR_TYPE_PALETTE */
      if (0 == mng_info->write_png_depth) {
        size_t one;
        ping_bit_depth = 1;
        one = 1;
        while ((size_t)number_colors > (one << ping_bit_depth))
          ping_bit_depth <<= 1;
      }
      ping_num_trans = 0;
      if (MagickFalse != matte) { /*
                                   * Set up trans_colors array.
                                   */
        assert(256 >= number_colors);
        ping_num_trans =
            (unsigned short)(number_transparent + number_semitransparent);
        if (0 == ping_num_trans)
          ping_have_tRNS = MagickFalse;
        else {
          if (MagickFalse != logging) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          for (i = 0; ping_num_trans > i; i++) {
            ping_trans_alpha[i] =
                (png_byte)ScaleQuantumToChar(image->colormap[i].alpha);
          }
        }
      }
    }
  } else {
    if (8 > image_depth)
      image_depth = 8;
    if ((16 == save_image_depth) && (8 == image_depth)) {
      if (MagickFalse != logging) {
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
      if (MagickFalse != logging) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)ping_trans_color.red,
                             (int)ping_trans_color.green,
                             (int)ping_trans_color.blue);
      }
    }
  }
  if ((ssize_t)mng_info->write_png_depth > ping_bit_depth)
    ping_bit_depth = (ssize_t)mng_info->write_png_depth; /*
Adjust background and transparency samples in sub-8-bit grayscale files.
*/
  if (8 > ping_bit_depth && PNG_COLOR_TYPE_GRAY == ping_color_type) {
    png_uint_16 maxval;
    size_t one = 1;
    maxval = (png_uint_16)((one << ping_bit_depth) - 1);
    if (MagickFalse == ping_exclude_bKGD) {
      ping_background.gray =
          (png_uint_16)((maxval / 65535.) *
                        (ScaleQuantumToShort(
                            ((GetPixelInfoIntensity(
                                image, &image->background_color))) +
                            .5)));
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)ping_background.index);
      ping_have_bKGD = MagickTrue;
    }
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)ping_trans_color.gray);
    ping_trans_color.gray =
        (png_uint_16)((maxval / 255.) * (ping_trans_color.gray) + .5);
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)ping_trans_color.gray);
  }
  if (MagickFalse == ping_exclude_bKGD) {
    if (mng_info->IsPalette &&
        PNG_COLOR_TYPE_PALETTE == (int)ping_color_type) { /*
Identify which colormap entry is the background color.
*/
      number_colors = image_colors;
      for (i = 0; (ssize_t)MagickMax(1L * number_colors, 1L) > i; i++)
        if (IsPNGColorEqual(image->background_color, image->colormap[i]))
          break;
      ping_background.index = (png_byte)i;
      if (MagickFalse != logging) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d", (int)i);
      }
      if ((ssize_t)number_colors > i) {
        ping_have_bKGD = MagickTrue;
        if (MagickFalse != logging) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(), "     background   =(%d,%d,%d)",
              (int)ping_background.red, (int)ping_background.green,
              (int)ping_background.blue);
        }
      } else /* Can't happen */ {
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      No room in PLTE to add bKGD color");
        ping_have_bKGD = MagickFalse;
      }
    }
  }
  if (MagickFalse != logging)
    (void)LogMagickEvent(
        CoderEvent, GetMagickModule(), "    PNG color type: %s (%d)",
        PngColorTypeToString(ping_color_type), ping_color_type); /*
Initialize compression level and filtering.
*/
  if (MagickFalse != logging) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(ping, 32768L);
  if (MagickFalse != logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression mem level: 9");
  png_set_compression_mem_level(ping, 9); /* Untangle the "-quality" setting:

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
  quality = UndefinedCompressionQuality == image_info->quality
                ? 75UL
                : image_info->quality;
  if (9 >= quality) {
    if (0 == mng_info->write_png_compression_strategy)
      mng_info->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
  } else if (0 == mng_info->write_png_compression_level) {
    int level;
    level = (int)MagickMin((ssize_t)quality / 10, 9);
    mng_info->write_png_compression_level = level + 1;
  }
  if (0 == mng_info->write_png_compression_strategy) {
    if (8 == (quality % 10) || 9 == (quality % 10))
#ifdef Z_RLE /* Z_RLE was added to zlib-1.2.0 */ mng_info
          ->write_png_compression_strategy = Z_RLE + 1;
#else mng_info->write_png_compression_strategy = Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (0 == mng_info->write_png_compression_filter)
    mng_info->write_png_compression_filter = ((int)quality % 10) + 1;
  if (MagickFalse != logging) {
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
    png_set_compression_level(ping, mng_info->write_png_compression_level - 1);
  if (6 == mng_info->write_png_compression_filter) {
    if ((PNG_COLOR_TYPE_GRAY == (int)ping_color_type) ||
        (PNG_COLOR_TYPE_PALETTE == (int)ping_color_type) || (50 > quality))
      png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (7 == mng_info->write_png_compression_filter ||
             10 == mng_info->write_png_compression_filter)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (8 == mng_info->write_png_compression_filter) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (mng_info->write_mng) {
      if ((PNG_COLOR_TYPE_RGB == (int)ping_color_type) ||
          (PNG_COLOR_TYPE_RGBA == (int)ping_color_type))
        ping_filter_method = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (9 == mng_info->write_png_compression_filter)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (0 != mng_info->write_png_compression_filter)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE,
                   mng_info->write_png_compression_filter - 1);
  if (0 != mng_info->write_png_compression_strategy)
    png_set_compression_strategy(ping,
                                 mng_info->write_png_compression_strategy - 1);
  ping_interlace_method = NoInterlace != image_info->interlace;
  if (mng_info->write_mng)
    png_set_sig_bytes(ping, 8); /* Bail out if cannot meet defined png:bit-depth
                                   or png:color-type */
  if (0 != mng_info->write_png_colortype) {
    if (PNG_COLOR_TYPE_GRAY == mng_info->write_png_colortype - 1)
      if (MagickFalse != ping_have_color) {
        ping_color_type = PNG_COLOR_TYPE_RGB;
        if (8 > ping_bit_depth)
          ping_bit_depth = 8;
      }
    if (PNG_COLOR_TYPE_GRAY_ALPHA == mng_info->write_png_colortype - 1)
      if (MagickFalse != ping_have_color)
        ping_color_type = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (MagickFalse != ping_need_colortype_warning ||
      ((mng_info->write_png_depth &&
        ping_bit_depth != (int)mng_info->write_png_depth) ||
       (mng_info->write_png_colortype &&
        (ping_color_type != (int)mng_info->write_png_colortype - 1 &&
         7 != mng_info->write_png_colortype &&
         !(5 == mng_info->write_png_colortype && 0 == ping_color_type))))) {
    if (MagickFalse != logging) {
      if (MagickFalse != ping_need_colortype_warning) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (mng_info->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             mng_info->write_png_depth, ping_bit_depth);
      }
      if (mng_info->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            mng_info->write_png_colortype - 1, ping_color_type);
      }
    }
    png_warning(
        ping,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (MagickFalse != image_matte &&
      UndefinedPixelTrait ==
          image->alpha_trait) { /* Add an opaque matte channel */
    image->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(image, OpaqueAlpha, exception);
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (0 != number_transparent || 0 != number_semitransparent) {
    if (4 > ping_color_type) {
      ping_have_tRNS = MagickTrue;
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (MagickFalse != logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(ping, ping_info, ping_width, ping_height, ping_bit_depth,
               ping_color_type, ping_interlace_method, ping_compression_method,
               ping_filter_method);
  if (3 == ping_color_type && MagickFalse != ping_have_PLTE) {
    png_set_PLTE(ping, ping_info, palette, number_colors);
    if (MagickFalse != logging) {
      for (i = 0; (ssize_t)number_colors > i; i++) {
        if (ping_num_trans > i)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)",
                               (int)i, (int)palette[i].red,
                               (int)palette[i].green, (int)palette[i].blue,
                               (int)i, (int)ping_trans_alpha[i]);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d)", (int)i,
                               (int)palette[i].red, (int)palette[i].green,
                               (int)palette[i].blue);
      }
    }
  } /* Only write the iCCP chunk if we are not writing the sRGB chunk. */
  if (MagickFalse != ping_exclude_sRGB ||
      (!png_get_valid(ping, ping_info, PNG_INFO_sRGB))) {
    if ((MagickFalse == ping_exclude_tEXt ||
         MagickFalse == ping_exclude_zTXt) &&
        (MagickFalse == ping_exclude_iCCP ||
         MagickFalse == ping_exclude_zCCP)) {
      ResetImageProfileIterator(image);
      for (name = GetNextImageProfile(image); (const char *)NULL != name;) {
        profile = GetImageProfile(image, name);
        if ((StringInfo *)NULL != profile) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((0 ==
                                               LocaleCompare(name, "ICC")) ||
                                              (0 ==
                                               LocaleCompare(name, "ICM"))) {
            ping_have_iCCP = MagickTrue;
            if (MagickFalse == ping_exclude_iCCP) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(ping, ping_info, (png_charp)name, 0,
                           #if (10500 > PNG_LIBPNG_VER)(png_charp)
                               GetStringInfoDatum(profile),
                           #else(const png_byte *) GetStringInfoDatum(profile),
                           #endif(png_uint_32) GetStringInfoLength(profile));
            } else { /* Do not write hex-encoded ICC chunk */
              name = GetNextImageProfile(image);
              continue;
            }
          }
#endif /* WRITE_iCCP */ if (0 == LocaleCompare(name, "exif")) { /* Do
not write hex-encoded ICC chunk; we will write it later as an eXIf chunk */
            name = GetNextImageProfile(image);
            continue;
          }
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Setting up zTXt chunk with uuencoded %s profile", name);
          Magick_png_write_raw_profile(
              image_info, ping, ping_info, (unsigned char *)name,
              (unsigned char *)name, GetStringInfoDatum(profile),
              (png_uint_32)GetStringInfoLength(profile));
        }
        name = GetNextImageProfile(image);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((0 ==
                                             mng_info
                                                 ->have_write_global_srgb) &&
                                            MagickTrue != ping_have_iCCP &&
                                            (MagickFalse != ping_have_sRGB ||
                                             png_get_valid(ping, ping_info,
                                                           PNG_INFO_sRGB))) {
    if (MagickFalse == ping_exclude_sRGB) { /*
Note image rendering intent.
*/
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(ping, ping_info,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             image->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!mng_info->write_mng) ||
      (!png_get_valid(ping, ping_info, PNG_INFO_sRGB)))
#endif {
      if (MagickFalse == ping_exclude_gAMA && MagickFalse == ping_have_iCCP &&
          MagickFalse == ping_have_sRGB &&
          (MagickFalse == ping_exclude_sRGB ||
           (.45 > image->gamma || .46 < image->gamma))) {
        if ((0 == mng_info->have_write_global_gama) &&
            (0.0 != image->gamma)) { /*
Note image gamma.
To do: check for cHRM+gAMA == sRGB, and write sRGB instead.
*/
          if (MagickFalse != logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(ping, ping_info, image->gamma);
        }
      }
      if (MagickFalse == ping_exclude_cHRM && MagickFalse == ping_have_sRGB) {
        if ((0 == mng_info->have_write_global_chrm) &&
            (0.0 != image->chromaticity.red_primary.x)) { /*
Note image chromaticity.
Note: if cHRM+gAMA == sRGB write sRGB instead.
*/
          PrimaryInfo bp, gp, rp, wp;
          wp = image->chromaticity.white_point;
          rp = image->chromaticity.red_primary;
          gp = image->chromaticity.green_primary;
          bp = image->chromaticity.blue_primary;
          if (MagickFalse != logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(ping, ping_info, wp.x, wp.y, rp.x, rp.y, gp.x, gp.y,
                       bp.x, bp.y);
        }
      }
    }
  if (MagickFalse == ping_exclude_bKGD) {
    if (MagickFalse != ping_have_bKGD) {
      png_set_bKGD(ping, ping_info, &ping_background);
      if (MagickFalse != logging) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "      background color = (%d,%d,%d)", (int)ping_background.red,
            (int)ping_background.green, (int)ping_background.blue);
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(), "      index = %d, gray=%d",
            (int)ping_background.index, (int)ping_background.gray);
      }
    }
  }
  if (MagickFalse == ping_exclude_pHYs) {
    if (MagickFalse != ping_have_pHYs) {
      png_set_pHYs(ping, ping_info, ping_pHYs_x_resolution,
                   ping_pHYs_y_resolution, ping_pHYs_unit_type);
      if (MagickFalse != logging) {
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
        timestamp = GetImageProperty(image, "png:tIME", exception);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      timestamp = GetImageProperty(image, "date:modify", exception);
    }
    if ((const char *)NULL != timestamp)
      write_tIME_chunk(image, ping, ping_info, timestamp, exception);
  }
#endif if (MagickFalse != mng_info->need_blob) {
    if (MagickFalse ==
        OpenBlob(image_info, image, WriteBinaryBlobMode, exception))
      png_error(ping, "WriteBlob Failed");
    ping_have_blob = MagickTrue;
  }
  png_write_info_before_PLTE(ping, ping_info);
  if (MagickFalse != ping_have_tRNS && 4 > ping_color_type) {
    if (MagickFalse != logging) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d",
                           ping_num_trans);
    }
    if (3 == ping_color_type)
      (void)png_set_tRNS(ping, ping_info, ping_trans_alpha, ping_num_trans,
                         NULL);
    else {
      (void)png_set_tRNS(ping, ping_info, NULL, 0, &ping_trans_color);
      if (MagickFalse != logging) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(), "     tRNS color   =(%d,%d,%d)",
            (int)ping_trans_color.red, (int)ping_trans_color.green,
            (int)ping_trans_color.blue);
      }
    }
  } /* write any png-chunk-b profiles */
  (void)Magick_png_write_chunk_from_profile(image, "PNG-chunk-b", logging);
  png_write_info(ping, ping_info); /* write any PNG-chunk-m profiles */
  (void)Magick_png_write_chunk_from_profile(image, "PNG-chunk-m", logging);
  ping_wrote_caNv = MagickFalse; /* write caNv chunk */
  if (MagickFalse == ping_exclude_caNv) {
    if ((0 != image->page.width && image->columns != image->page.width) ||
        (0 != image->page.height && image->rows != image->page.height) ||
        0 != image->page.x || 0 != image->page.y) {
      unsigned char chunk[20];
      (void)WriteBlobMSBULong(image, 16L); /* data length=8 */
      PNGType(chunk, mng_caNv);
      LogPNGChunk(logging, mng_caNv, 16L);
      PNGLong(chunk + 4, (png_uint_32)image->page.width);
      PNGLong(chunk + 8, (png_uint_32)image->page.height);
      PNGsLong(chunk + 12, (png_int_32)image->page.x);
      PNGsLong(chunk + 16, (png_int_32)image->page.y);
      (void)WriteBlob(image, 20, chunk);
      (void)WriteBlobMSBULong(image, crc32(0, chunk, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (MagickFalse == ping_exclude_oFFs &&
                                      MagickFalse == ping_wrote_caNv) {
    if (image->page.x || image->page.y) {
      png_set_oFFs(ping, ping_info, (png_int_32)image->page.x,
                   (png_int_32)image->page.y, 0);
      if (MagickFalse != logging)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)image->page.x, (int)image->page.y);
    }
  }
#endif /* write vpAg chunk (deprecated, replaced by caNv) */
      if (MagickFalse == ping_exclude_vpAg && MagickFalse == ping_wrote_caNv) {
    if ((0 != image->page.width && image->columns != image->page.width) ||
        (0 != image->page.height && image->rows != image->page.height)) {
      unsigned char chunk[14];
      (void)WriteBlobMSBULong(image, 9L); /* data length=8 */
      PNGType(chunk, mng_vpAg);
      LogPNGChunk(logging, mng_vpAg, 9L);
      PNGLong(chunk + 4, (png_uint_32)image->page.width);
      PNGLong(chunk + 8, (png_uint_32)image->page.height);
      chunk[12] = 0; /* unit = pixels */
      (void)WriteBlob(image, 13, chunk);
      (void)WriteBlobMSBULong(image, crc32(0, chunk, 13));
    }
  }
#if (10206 == PNG_LIBPNG_VER)
/* avoid libpng-1.2.6 bug by setting PNG_HAVE_IDAT flag */                     \
#define PNG_HAVE_IDAT                                                          \
  0x04 ping->mode |= PNG_HAVE_IDAT;                                            \
  #undef PNG_HAVE_IDAT #endif png_set_packing(ping); /*                        \
Allocate memory.                                                               \
*/                                                                             \
  rowbytes = image->columns;                                                   \
  if (8 < image_depth)                                                         \
    rowbytes *= 2;                                                             \
  switch (ping_color_type) {                                                   \
  case PNG_COLOR_TYPE_RGB:                                                     \
    rowbytes *= 3;                                                             \
    break;                                                                     \
  case PNG_COLOR_TYPE_GRAY_ALPHA:                                              \
    rowbytes *= 2;                                                             \
    break;                                                                     \
  case PNG_COLOR_TYPE_RGBA:                                                    \
    rowbytes *= 4;                                                             \
    break;                                                                     \
  default:                                                                     \
    break;                                                                     \
  }                                                                            \
  if (MagickFalse != logging) {                                                \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                        \
                         "  Writing PNG image data");                          \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                        \
                         "    Allocating %.20g bytes of memory for pixels",    \
                         (double)rowbytes);                                    \
  }                                                                            \
  pixel_info = AcquireVirtualMemory(rowbytes, sizeof(*ping_pixels));           \
  if ((MemoryInfo *)NULL == pixel_info)                                        \
    png_error(ping, "Allocation of memory for pixels failed");                 \
  ping_pixels = (unsigned char *)GetVirtualMemoryBlob(pixel_info); /*          \
Initialize image scanlines.                                                    \
*/                                                                             \
  quantum_info = AcquireQuantumInfo(image_info, image);                        \
  if ((QuantumInfo *)NULL == quantum_info)                                     \
    png_error(ping, "Memory allocation for quantum_info failed");              \
  quantum_info->format = UndefinedQuantumFormat;                               \
  SetQuantumDepth(image, quantum_info, image_depth);                           \
  (void)SetQuantumEndian(image, quantum_info, MSBEndian);                      \
  num_passes = png_set_interlace_handling(ping);                               \
  if ((!mng_info->write_png8 && !mng_info->write_png24 &&                      \
       !mng_info->write_png48 && !mng_info->write_png64 &&                     \
       !mng_info->write_png32) &&                                              \
      (mng_info->IsPalette || (BilevelType == image_info->type)) &&            \
      MagickFalse == image_matte &&                                            \
      MagickFalse ==                                                           \
          ping_have_non_bw) { /* Palette, Bilevel, or Opaque Monochrome */     \
    register const Quantum *p;                                                 \
    SetQuantumDepth(image, quantum_info, 8);                                   \
    for (pass = 0; num_passes > pass; pass++) { /*                             \
Convert PseudoClass image to a PNG monochrome image.                           \
*/                                                                             \
      for (y = 0; (ssize_t)image->rows > y; y++) {                             \
        if (MagickFalse != logging && 0 == y)                                  \
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),                  \
                               "    Writing row of pixels (0)");               \
        p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);       \
        if ((const Quantum *)NULL == p)                                        \
          break;                                                               \
        if (mng_info->IsPalette) {                                             \
          (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,    \
                                    GrayQuantum, ping_pixels, exception);      \
          if (PNG_COLOR_TYPE_PALETTE == mng_info->write_png_colortype - 1 &&   \
              mng_info->write_png_depth &&                                     \
              old_bit_depth !=                                                 \
                  mng_info->write_png_depth) { /* Undo pixel scaling */        \
            for (i = 0; (ssize_t)image->columns > i; i++)                      \
              *(ping_pixels + i) =                                             \
                  (unsigned char)(*(ping_pixels + i) >> (8 - old_bit_depth));  \
          }                                                                    \
        } else {                                                               \
          (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,    \
                                    RedQuantum, ping_pixels, exception);       \
        }                                                                      \
        if (PNG_COLOR_TYPE_PALETTE != mng_info->write_png_colortype - 1)       \
          for (i = 0; (ssize_t)image->columns > i; i++)                        \
            *(ping_pixels + i) =                                               \
                (unsigned char)((127 < *(ping_pixels + i)) ? 255 : 0);         \
        if (MagickFalse != logging && 0 == y)                                  \
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),                  \
                               "    Writing row of pixels (1)");               \
        png_write_row(ping, ping_pixels);                                      \
        status = SetImageProgress(image, SaveImageTag,                         \
                                  (MagickOffsetType)(pass * image->rows + y),  \
                                  num_passes * image->rows);                   \
        if (MagickFalse == status)                                             \
          break;                                                               \
      }                                                                        \
    }                                                                          \
  } else /* Not Palette, Bilevel, or Opaque Monochrome */ {                    \
    if ((!mng_info->write_png8 && !mng_info->write_png24 &&                    \
         !mng_info->write_png48 && !mng_info->write_png64 &&                   \
         !mng_info->write_png32) &&                                            \
        (MagickFalse != image_matte ||                                         \
         (MAGICKCORE_QUANTUM_DEPTH <= ping_bit_depth)) &&                      \
        (mng_info->IsPalette) && MagickFalse == ping_have_color) {             \
      register const Quantum *p;                                               \
      for (pass = 0; num_passes > pass; pass++) {                              \
        for (y = 0; (ssize_t)image->rows > y; y++) {                           \
          p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);     \
          if ((const Quantum *)NULL == p)                                      \
            break;                                                             \
          if (PNG_COLOR_TYPE_GRAY == ping_color_type) {                        \
            if (mng_info->IsPalette)                                           \
              (void)ExportQuantumPixels(image, (CacheView *)NULL,              \
                                        quantum_info, GrayQuantum,             \
                                        ping_pixels, exception);               \
            else                                                               \
              (void)ExportQuantumPixels(image, (CacheView *)NULL,              \
                                        quantum_info, RedQuantum, ping_pixels, \
                                        exception);                            \
            if (MagickFalse != logging && 0 == y)                              \
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),              \
                                   "    Writing GRAY PNG pixels (2)");         \
          } else /* PNG_COLOR_TYPE_GRAY_ALPHA */ {                             \
            if (MagickFalse != logging && 0 == y)                              \
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),              \
                                   "    Writing GRAY_ALPHA PNG pixels (2)");   \
            (void)ExportQuantumPixels(image, (CacheView *)NULL, quantum_info,  \
                                      GrayAlphaQuantum, ping_pixels,           \
                                      exception);                              \
          }                                                                    \
          if (MagickFalse != logging && 0 == y)                                \
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),                \
                                 "    Writing row of pixels (2)");             \
          png_write_row(ping, ping_pixels);                                    \
          status = SetImageProgress(                                           \
              image, SaveImageTag, (MagickOffsetType)(pass * image->rows + y), \
              num_passes * image->rows);                                       \
          if (MagickFalse == status)                                           \
            break;                                                             \
        }                                                                      \
      }                                                                        \
    } else {                                                                   \
      register const Quantum *p;                                               \
      for (pass = 0; num_passes > pass; pass++) {                              \
        if ((8 < image_depth) || mng_info->write_png24 ||                      \
            mng_info->write_png32 || mng_info->write_png48 ||                  \
            mng_info->write_png64 ||                                           \
            (!mng_info->write_png8 && !mng_info->IsPalette)) {                 \
          for (y = 0; (ssize_t)image->rows > y; y++) {                         \
            p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);   \
            if ((const Quantum *)NULL == p)                                    \
              break;                                                           \
            if (PNG_COLOR_TYPE_GRAY == ping_color_type) {                      \
              if (DirectClass == image->storage_class)                         \
                (void)ExportQuantumPixels(image, (CacheView *)NULL,            \
                                          quantum_info, RedQuantum,            \
                                          ping_pixels, exception);             \
              else                                                             \
                (void)ExportQuantumPixels(image, (CacheView *)NULL,            \
                                          quantum_info, GrayQuantum,           \
                                          ping_pixels, exception);             \
            } else if (PNG_COLOR_TYPE_GRAY_ALPHA == ping_color_type) {         \
              (void)ExportQuantumPixels(image, (CacheView *)NULL,              \
                                        quantum_info, GrayAlphaQuantum,        \
                                        ping_pixels, exception);               \
              if (MagickFalse != logging && 0 == y)                            \
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),            \
                                     "    Writing GRAY_ALPHA PNG pixels (3)"); \
            } else if (MagickFalse != image_matte)                             \
              (void)ExportQuantumPixels(image, (CacheView *)NULL,              \
                                        quantum_info, RGBAQuantum,             \
                                        ping_pixels, exception);               \
            else                                                               \
              (void)ExportQuantumPixels(image, (CacheView *)NULL,              \
                                        quantum_info, RGBQuantum, ping_pixels, \
                                        exception);                            \
            if (MagickFalse != logging && 0 == y)                              \
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),              \
                                   "    Writing row of pixels (3)");           \
            png_write_row(ping, ping_pixels);                                  \
            status =                                                           \
                SetImageProgress(image, SaveImageTag,                          \
                                 (MagickOffsetType)(pass * image->rows + y),   \
                                 num_passes * image->rows);                    \
            if (MagickFalse == status)                                         \
              break;                                                           \
          }                                                                    \
        } else /* not ((image_depth > 8) ||                                    \
mng_info->write_png24 || mng_info->write_png32 ||                              \
mng_info->write_png48 || mng_info->write_png64 ||                              \
(!mng_info->write_png8 && !mng_info->IsPalette))                               \
*/ {                                                                           \
          if ((PNG_COLOR_TYPE_GRAY != ping_color_type) &&                      \
              (PNG_COLOR_TYPE_GRAY_ALPHA != ping_color_type)) {                \
            if (MagickFalse != logging)                                        \
              (void)LogMagickEvent(                                            \
                  CoderEvent, GetMagickModule(),                               \
                  "  pass %d, Image Is not GRAY or GRAY_ALPHA", pass);         \
            SetQuantumDepth(image, quantum_info, 8);                           \
            image_depth = 8;                                                   \
          }                                                                    \
          for (y = 0; (ssize_t)image->rows > y; y++) {                         \
            if (MagickFalse != logging && 0 == y)                              \
              (void)LogMagickEvent(                                            \
                  CoderEvent, GetMagickModule(),                               \
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA",       \
                  pass);                                                       \
            p = GetVirtualPixels(image, 0, y, image->columns, 1, exception);   \
            if ((const Quantum *)NULL == p)                                    \
              break;                                                           \
            if (PNG_COLOR_TYPE_GRAY == ping_color_type) {                      \
              SetQuantumDepth(image, quantum_info, image->depth);              \
              (void)ExportQuantumPixels(image, (CacheView *)NULL,              \
                                        quantum_info, GrayQuantum,             \
                                        ping_pixels, exception);               \
            } else if (PNG_COLOR_TYPE_GRAY_ALPHA == ping_color_type) {         \
              if (MagickFalse != logging && 0 == y)                            \
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),            \
                                     "  Writing GRAY_ALPHA PNG pixels (4)");   \
              (void)ExportQuantumPixels(image, (CacheView *)NULL,              \
                                        quantum_info, GrayAlphaQuantum,        \
                                        ping_pixels, exception);               \
            } else {                                                           \
              (void)ExportQuantumPixels(image, (CacheView *)NULL,              \
                                        quantum_info, IndexQuantum,            \
                                        ping_pixels, exception);               \
              if (MagickFalse != logging && 2 >= y) {                          \
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),            \
                                     "  Writing row of non-gray pixels (4)");  \
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),            \
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",  \
                                     (int)ping_pixels[0],                      \
                                     (int)ping_pixels[1]);                     \
              }                                                                \
            }                                                                  \
            png_write_row(ping, ping_pixels);                                  \
            status =                                                           \
                SetImageProgress(image, SaveImageTag,                          \
                                 (MagickOffsetType)(pass * image->rows + y),   \
                                 num_passes * image->rows);                    \
            if (MagickFalse == status)                                         \
              break;                                                           \
          }                                                                    \
        }                                                                      \
      }                                                                        \
    }                                                                          \
  }                                                                            \
  if ((QuantumInfo *)NULL != quantum_info)                                     \
    quantum_info = DestroyQuantumInfo(quantum_info);                           \
  if (MagickFalse != logging) {                                                \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                        \
                         "  Wrote PNG image data");                            \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",    \
                         (double)ping_width);                                  \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",   \
                         (double)ping_height);                                 \
    if (mng_info->write_png_depth) {                                           \
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),                      \
                           "    Defined png:bit-depth: %d",                    \
                           mng_info->write_png_depth);                         \
    }                                                                          \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                        \
                         "    PNG bit-depth written: %d", ping_bit_depth);     \
    if (mng_info->write_png_colortype) {                                       \
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),                      \
                           "    Defined png:color-type: %d",                   \
                           mng_info->write_png_colortype - 1);                 \
    }                                                                          \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                        \
                         "    PNG color-type written: %d", ping_color_type);   \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                        \
                         "    PNG Interlace method: %d",                       \
                         ping_interlace_method);                               \
  } /*                                                                         \
Generate text chunks after IDAT.                                               \
*/                                                                             \
  if (MagickFalse == ping_exclude_tEXt || MagickFalse == ping_exclude_zTXt) {  \
    ResetImagePropertyIterator(image);                                         \
    property = GetNextImageProperty(image);                                    \
    while ((const char *)NULL != property) {                                   \
      png_textp text;                                                          \
      value = GetImageProperty(                                                \
          image, property,                                                     \
          exception); /* Don't write any "png:" or "jpeg:" properties; those   \
                       * are just for "identify" or for passing through to                                          \
                       * another JPEG                                          \
                       */                                                      \
      if ((0 != LocaleNCompare(property, "png:", 4) &&                         \
           0 != LocaleNCompare(property, "jpeg:", 5)) &&                       \
          /* Suppress density and units if we wrote a pHYs chunk */            \
          (MagickFalse != ping_exclude_pHYs ||                                 \
           0 != LocaleCompare(property, "density") ||                          \
           0 != LocaleCompare(property, "units")) &&                           \
          /* Suppress the IM-generated Date:create and Date:modify */          \
          (MagickFalse == ping_exclude_date ||                                 \
           0 != LocaleNCompare(property, "Date:", 5))) {                       \
        if ((const char *)NULL != value) {                                     \
        #if 10400 <= PNG_LIBPNG_VER
      text = (png_textp)png_malloc(ping, (png_alloc_size_t)sizeof(png_text));
#else text = (png_textp)png_malloc(ping, (png_size_t)sizeof(png_text));
#endif text[0].key = (char *)property;
  text[0].text = (char *)value;
  text[0].text_length = strlen(value);
  if (MagickFalse != ping_exclude_tEXt)
    text[0].compression = PNG_TEXT_COMPRESSION_zTXt;
  else if (MagickFalse != ping_exclude_zTXt)
    text[0].compression = PNG_TEXT_COMPRESSION_NONE;
  else {
    text[0].compression =
        NoCompression == image_info->compression ||
                (UndefinedCompression == image_info->compression &&
                 128 > text[0].text_length)
            ? PNG_TEXT_COMPRESSION_NONE
            : PNG_TEXT_COMPRESSION_zTXt;
  }
  if (MagickFalse != logging) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up text chunk");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    keyword: '%s'",
                         text[0].key);
  }
  png_set_text(ping, ping_info, text, 1);
  png_free(ping, text);
}
}
property = GetNextImageProperty(image);
}
} /* write any PNG-chunk-e profiles */
(void)Magick_png_write_chunk_from_profile(image, "PNG-chunk-e",
                                          logging); /* write exIf profile */
if (MagickFalse != ping_have_eXIf && MagickFalse == ping_exclude_eXIf) {
  char *name;
  ResetImageProfileIterator(image);
  for (name = GetNextImageProfile(image); (const char *)NULL != name;) {
    if (0 == LocaleCompare(name, "exif")) {
      const StringInfo *profile;
      profile = GetImageProfile(image, name);
      if ((StringInfo *)NULL != profile) {
        png_uint_32 length;
        unsigned char chunk[4], *data;
        StringInfo *ping_profile;
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Have eXIf profile");
        ping_profile = CloneStringInfo(profile);
        data = GetStringInfoDatum(ping_profile),
        length = (png_uint_32)GetStringInfoLength(ping_profile);
        PNGType(chunk, mng_eXIf);
        if (7 > length) {
          ping_profile = DestroyStringInfo(ping_profile);
          break; /* otherwise crashes */
        }        /* skip the "Exif\0\0" JFIF Exif Header ID */
        length -= 6;
        LogPNGChunk(logging, chunk, length);
        (void)WriteBlobMSBULong(image, length);
        (void)WriteBlob(image, 4, chunk);
        (void)WriteBlob(image, length, data + 6);
        (void)WriteBlobMSBULong(
            image, crc32(crc32(0, chunk, 4), data + 6, (uInt)length));
        ping_profile = DestroyStringInfo(ping_profile);
        break;
      }
    }
    name = GetNextImageProfile(image);
  }
}
if (MagickFalse != logging)
  (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Writing PNG end info");
png_write_end(ping, ping_info);
if (mng_info->need_fram && BackgroundDispose == (int)image->dispose) {
  if (mng_info->page.x || mng_info->page.y ||
      (mng_info->page.width != ping_width) ||
      (mng_info->page.height != ping_height)) {
    unsigned char chunk[32];             /*
Write FRAM 4 with clipping boundaries followed by FRAM 1.
*/
    (void)WriteBlobMSBULong(image, 27L); /* data length=27 */
    PNGType(chunk, mng_FRAM);
    LogPNGChunk(logging, mng_FRAM, 27L);
    chunk[4] = 4;
    chunk[5] = 0; /* frame name separator (no name) */
    chunk[6] = 1; /* flag for changing delay, for next frame only */
    chunk[7] = 0; /* flag for changing frame timeout */
    chunk[8] = 1; /* flag for changing frame clipping for next frame */
    chunk[9] = 0; /* flag for changing frame sync_id */
    PNGLong(chunk + 10, (png_uint_32)(0L)); /* temporary 0 delay */
    chunk[14] = 0;                          /* clipping boundaries delta type */
    PNGLong(chunk + 15, (png_uint_32)(mng_info->page.x)); /* left cb */
    PNGLong(chunk + 19, (png_uint_32)(mng_info->page.x + ping_width));
    PNGLong(chunk + 23, (png_uint_32)(mng_info->page.y)); /* top cb */
    PNGLong(chunk + 27, (png_uint_32)(mng_info->page.y + ping_height));
    (void)WriteBlob(image, 31, chunk);
    (void)WriteBlobMSBULong(image, crc32(0, chunk, 31));
    mng_info->old_framing_mode = 4;
    mng_info->framing_mode = 1;
  } else
    mng_info->framing_mode = 3;
}
if (mng_info->write_mng && !mng_info->need_fram && (3 == (int)image->dispose))
  png_error(ping, "Cannot convert GIF with disposal method 3 to MNG-LC"); /*
Free PNG resources.
*/
png_destroy_write_struct(&ping, &ping_info);
pixel_info = RelinquishVirtualMemory(pixel_info);
if (MagickFalse != ping_have_blob)
  (void)CloseBlob(image);
image_info = DestroyImageInfo(image_info);
image = DestroyImage(image); /* Store bit depth actually written */
s[0] = (char)ping_bit_depth;
s[1] = '   \ 0 ';
(void)SetImageProperty(IMimage, "png:bit-depth-written", s, exception);
if (MagickFalse != logging)
  (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                       "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif /* }  for navigation to beginning of SETJMP-protected block. Revert to
        *    Throwing an Exception when an error occurs.
        */
    return (MagickTrue); /*  End write one PNG image */
}