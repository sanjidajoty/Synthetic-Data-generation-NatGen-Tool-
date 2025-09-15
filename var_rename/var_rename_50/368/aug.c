static MagickBooleanType WriteOnePNGImage(MngInfo *tile_width,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage, ExceptionInfo *std) {
  char im_vers[32], libpng_runv[32], avail_out[32], zlib_runv[32],
      zlib_vers[32];
  Image *p_manager;
  ImageInfo *image_info;
  char s[2];
  const char *info, *intf, *value;
  const StringInfo *profile;
  int photometric, pass, ping_wrote_caNv;
  png_byte np[256];
  png_color palette[257];
  png_color_16 proceed, ping_trans_color;
  png_info *output_len;
  png_struct *start_class;
  png_uint_32 sym, ping_width;
  ssize_t sockfd;
  MagickBooleanType image_matte, logging, bits_per_pixel, ping_have_blob,
      packets, ping_have_color, ping_have_non_bw, ping_have_PLTE,
      ping_have_bKGD, ping_have_eXIf, ping_have_iCCP, ping_have_pHYs,
      ping_have_sRGB, ping_have_tRNS, ping_exclude_bKGD, ping_exclude_cHRM,
      last, /* ping_exclude_EXIF, */ ping_exclude_eXIf, ping_exclude_gAMA,
      ping_exclude_iCCP, /* ping_exclude_iTXt, */ ping_exclude_oFFs,
      ping_exclude_pHYs, ping_exclude_sRGB, ping_exclude_tEXt,
      ping_exclude_tIME, /* ping_exclude_tRNS, */ ping_exclude_vpAg,
      ping_exclude_caNv, ping_exclude_zCCP,
      /* hex-encoded iCCP */ ping_exclude_zTXt, ping_preserve_colormap,
      ping_preserve_iCCP, ping_need_colortype_warning, status, stack, pp,
      tried_444;
  MemoryInfo *volatile handle;
  QuantumInfo *quantum_info;
  PNGErrorInfo block;
  register ssize_t i, x;
  unsigned char *rec;
  volatile int image_colors, sa, green_primary, temp, tile, ping_filter_method,
      cid;
  volatile size_t rsp, old_bit_depth;
  size_t quality, rowbytes, save_image_depth;
  int j, user_data, property, csum, number_transparent, ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  logging = LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Enter WriteOnePNGImage()");
  p_manager = CloneImage(IMimage, 0, 0, MagickFalse, std);
  image_info = (ImageInfo *)CloneImageInfo(IMimage_info);
  if (image_info == (ImageInfo *)NULL)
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
  *avail_out = '\0';
  (void)ConcatenateMagickString(avail_out, PNG_LIBPNG_VER_STRING, 32);
  *libpng_runv = '\0';
  (void)ConcatenateMagickString(libpng_runv, png_get_libpng_ver(NULL), 32);
  *zlib_vers = '\0';
  (void)ConcatenateMagickString(zlib_vers, ZLIB_VERSION, 32);
  *zlib_runv = '\0';
  (void)ConcatenateMagickString(zlib_runv, zlib_version, 32);
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", im_vers);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", avail_out);
    if (LocaleCompare(avail_out, libpng_runv) != 0) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", libpng_runv);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", zlib_vers);
    if (LocaleCompare(zlib_vers, zlib_runv) != 0) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", zlib_runv);
    }
  } /* Initialize some stuff */
  sa = 0, green_primary = 0, temp = 0, tile = 0, ping_filter_method = 0,
  cid = 0;
  proceed.red = 0;
  proceed.fmt = 0;
  proceed.prefix = 0;
  proceed.found = 0;
  proceed.index = 0;
  ping_trans_color.red = 0;
  ping_trans_color.fmt = 0;
  ping_trans_color.prefix = 0;
  ping_trans_color.found = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  ping_have_blob = MagickFalse;
  packets = MagickFalse;
  ping_have_color = MagickTrue;
  ping_have_non_bw = MagickTrue;
  ping_have_PLTE = MagickFalse;
  ping_have_bKGD = MagickFalse;
  ping_have_eXIf = MagickTrue;
  ping_have_iCCP = MagickFalse;
  ping_have_pHYs = MagickFalse;
  ping_have_sRGB = MagickFalse;
  ping_have_tRNS = MagickFalse;
  ping_exclude_bKGD = tile_width->ping_exclude_bKGD;
  ping_exclude_caNv = tile_width->ping_exclude_caNv;
  ping_exclude_cHRM = tile_width->ping_exclude_cHRM;
  last = tile_width->last;
  ping_exclude_eXIf = tile_width->ping_exclude_eXIf;
  ping_exclude_gAMA = tile_width->ping_exclude_gAMA;
  ping_exclude_iCCP = tile_width->ping_exclude_iCCP; /* ping_exclude_iTXt=mng_info->ping_exclude_iTXt;
                                                      */
  ping_exclude_oFFs = tile_width->ping_exclude_oFFs;
  ping_exclude_pHYs = tile_width->ping_exclude_pHYs;
  ping_exclude_sRGB = tile_width->ping_exclude_sRGB;
  ping_exclude_tEXt = tile_width->ping_exclude_tEXt;
  ping_exclude_tIME = tile_width->ping_exclude_tIME; /* ping_exclude_tRNS=mng_info->ping_exclude_tRNS;
                                                      */
  ping_exclude_vpAg = tile_width->ping_exclude_vpAg;
  ping_exclude_zCCP =
      tile_width->ping_exclude_zCCP; /* hex-encoded iCCP in zTXt */
  ping_exclude_zTXt = tile_width->ping_exclude_zTXt;
  ping_preserve_colormap = tile_width->ping_preserve_colormap;
  ping_preserve_iCCP = tile_width->ping_preserve_iCCP;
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
  if (ping_exclude_sRGB == MagickFalse && ping_preserve_iCCP == MagickFalse) {
    char *info;
    const StringInfo *profile;
    ResetImageProfileIterator(p_manager);
    for (info = GetNextImageProfile(p_manager); info != (const char *)NULL;) {
      profile = GetImageProfile(p_manager, info);
      if (profile != (StringInfo *)NULL) {
        if ((LocaleCompare(info, "ICC") == 0) ||
            (LocaleCompare(info, "ICM") == 0)) {
          int icheck, got_crc = 0;
          png_uint_32 length, profile_crc = 0;
          unsigned char *env;
          length = (png_uint_32)GetStringInfoLength(profile);
          for (icheck = 0; sRGB_info[icheck].dev > 0; icheck++) {
            if (length == sRGB_info[icheck].dev) {
              if (got_crc == 0) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)length);
                env = GetStringInfoDatum(profile);
                profile_crc = crc32(0, env, length);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x",
                                     (unsigned int)profile_crc);
                got_crc++;
              }
              if (profile_crc == sRGB_info[icheck].crc) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[icheck].intent));
                if (p_manager->rendering_intent == UndefinedIntent) {
                  p_manager->rendering_intent =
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
          if (sRGB_info[icheck].dev == 0)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)length);
        }
      }
      info = GetNextImageProfile(p_manager);
    }
  }
  property = 0;
  csum = 0;
  number_transparent = 0;
  if (logging != MagickFalse) {
    if (p_manager->storage_class == UndefinedClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=UndefinedClass");
    if (p_manager->storage_class == DirectClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=DirectClass");
    if (p_manager->storage_class == PseudoClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=PseudoClass");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         p_manager->taint ? "    image->taint=MagickTrue"
                                          : "    image->taint=MagickFalse");
  }
  if (p_manager->storage_class == PseudoClass &&
      (tile_width->write_png8 || tile_width->write_png24 ||
       tile_width->write_png32 || tile_width->write_png48 ||
       tile_width->write_png64 ||
       (tile_width->write_png_colortype != 1 &&
        tile_width->write_png_colortype != 5))) {
    (void)SyncImage(p_manager, std);
    p_manager->storage_class = DirectClass;
  }
  if (ping_preserve_colormap == MagickFalse) {
    if (p_manager->storage_class != PseudoClass &&
        p_manager->colormap !=
            NULL) { /* Free the bogus colormap; it can cause trouble later */
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(p_manager->colormap);
      p_manager->colormap = NULL;
    }
  }
  if (IssRGBCompatibleColorspace(p_manager->colorspace) == MagickFalse)
    (void)TransformImageColorspace(p_manager, sRGBColorspace, std); /*
Sometimes we get PseudoClass images whose RGB values don't match
the colors in the colormap.  This code syncs the RGB values.
*/
  if (p_manager->depth <= 8 && p_manager->taint &&
      p_manager->storage_class == PseudoClass)
    (void)SyncImage(p_manager, std);
#if (MAGICKCORE_QUANTUM_DEPTH == 8) if (p_manager->depth > 8) {
    if (logging != MagickFalse)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    p_manager->depth = 8;
  }
#endif /* Respect the -depth option */ if (p_manager->depth < 4) {
    register Quantum *pdev;
    if (p_manager->depth > 2) { /* Scale to 4-bit */
      LBR04PacketRGBO(p_manager->background_color);
      for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
        pdev = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                  std);
        if (pdev == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)p_manager->columns; x++) {
          LBR04PixelRGBA(pdev);
          pdev += GetPixelChannels(p_manager);
        }
        if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
          break;
      }
      if (p_manager->storage_class == PseudoClass &&
          p_manager->colormap != NULL) {
        for (i = 0; i < (ssize_t)p_manager->colors; i++) {
          LBR04PacketRGBO(p_manager->colormap[i]);
        }
      }
    } else if (p_manager->depth > 1) { /* Scale to 2-bit */
      LBR02PacketRGBO(p_manager->background_color);
      for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
        pdev = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                  std);
        if (pdev == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)p_manager->columns; x++) {
          LBR02PixelRGBA(pdev);
          pdev += GetPixelChannels(p_manager);
        }
        if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
          break;
      }
      if (p_manager->storage_class == PseudoClass &&
          p_manager->colormap != NULL) {
        for (i = 0; i < (ssize_t)p_manager->colors; i++) {
          LBR02PacketRGBO(p_manager->colormap[i]);
        }
      }
    } else { /* Scale to 1-bit */
      LBR01PacketRGBO(p_manager->background_color);
      for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
        pdev = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                  std);
        if (pdev == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)p_manager->columns; x++) {
          LBR01PixelRGBA(pdev);
          pdev += GetPixelChannels(p_manager);
        }
        if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
          break;
      }
      if (p_manager->storage_class == PseudoClass &&
          p_manager->colormap != NULL) {
        for (i = 0; i < (ssize_t)p_manager->colors; i++) {
          LBR01PacketRGBO(p_manager->colormap[i]);
        }
      }
    }
  } /* To do: set to next higher multiple of 8 */
  if (p_manager->depth < 8)
    p_manager->depth = 8;
#if (MAGICKCORE_QUANTUM_DEPTH > 16) /* PNG does not handle depths greater than
                                       * 16 so reduce it even if lossy
                                       */
      if (p_manager->depth > 8) p_manager->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH >
              8) if (p_manager->depth > 8) { /* To do: fill low byte properly */
    p_manager->depth = 16;
  }
  if (p_manager->depth == 16 && tile_width->write_png_depth != 16)
    if (tile_width->write_png8 ||
        LosslessReduceDepthOK(p_manager, std) != MagickFalse)
      p_manager->depth = 8;
#endif image_colors = (int)p_manager->colors;
  property = (int)p_manager->colors;
  number_transparent = 0;
  csum = 0;
  if (tile_width->write_png_colortype &&
      (tile_width->write_png_colortype > 4 ||
       (tile_width->write_png_depth >= 8 &&
        tile_width->write_png_colortype < 4 &&
        p_manager->alpha_trait ==
            UndefinedPixelTrait))) { /* Avoid the expensive BUILD_PALETTE
                                      * operation if we're sure that we are not
                                      * going to need the result.
                                      */
    if (tile_width->write_png_colortype == 1 ||
        tile_width->write_png_colortype == 5)
      ping_have_color = MagickFalse;
    if (p_manager->alpha_trait != UndefinedPixelTrait) {
      number_transparent = 2;
      csum = 1;
    }
  }
  if (tile_width->write_png_colortype <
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
    stack = MagickFalse;
    pp = MagickFalse;
    tried_444 = MagickFalse;
    for (j = 0; j < 6;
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
      PixelInfo name_len[260], user[260], transparent[260];
      register const Quantum *s;
      register Quantum *q, *pdev;
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g",
                             (double)p_manager->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g",
                             (double)p_manager->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)p_manager->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g",
                             (double)p_manager->depth);
        if (p_manager->storage_class == PseudoClass &&
            p_manager->colormap != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          for (i = 0; i < 256; i++) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "        %d    (%d,%d,%d,%d)", (int)i,
                                 (int)p_manager->colormap[i].red,
                                 (int)p_manager->colormap[i].fmt,
                                 (int)p_manager->colormap[i].prefix,
                                 (int)p_manager->colormap[i].sin_port);
          }
          for (i = p_manager->colors - 10; i < (ssize_t)p_manager->colors;
               i++) {
            if (i > 255) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "        %d    (%d,%d,%d,%d)", (int)i,
                                   (int)p_manager->colormap[i].red,
                                   (int)p_manager->colormap[i].fmt,
                                   (int)p_manager->colormap[i].prefix,
                                   (int)p_manager->colormap[i].sin_port);
            }
          }
        }
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)p_manager->colors);
        if (p_manager->colors == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        (zero means unknown)");
        if (ping_preserve_colormap == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Regenerate the colormap");
      }
      image_colors = 0;
      property = 0;
      csum = 0;
      number_transparent = 0;
      for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
        q = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                               std);
        if (q == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)p_manager->columns; x++) {
          if (p_manager->alpha_trait == UndefinedPixelTrait ||
              GetPixelAlpha(p_manager, q) == OpaqueAlpha) {
            if (property < 259) {
              if (property == 0) {
                GetPixelInfoPixel(p_manager, q, name_len);
                name_len[0].sin_port = OpaqueAlpha;
                property = 1;
              }
              for (i = 0; i < (ssize_t)property; i++) {
                if (Magick_png_color_equal(p_manager, q, name_len + i))
                  break;
              }
              if (i == (ssize_t)property && property < 259) {
                property++;
                GetPixelInfoPixel(p_manager, q, name_len + i);
                name_len[i].sin_port = OpaqueAlpha;
              }
            }
          } else if (GetPixelAlpha(p_manager, q) == TransparentAlpha) {
            if (number_transparent < 259) {
              if (number_transparent == 0) {
                GetPixelInfoPixel(p_manager, q, transparent);
                ping_trans_color.red =
                    (unsigned short)GetPixelRed(p_manager, q);
                ping_trans_color.fmt =
                    (unsigned short)GetPixelGreen(p_manager, q);
                ping_trans_color.prefix =
                    (unsigned short)GetPixelBlue(p_manager, q);
                ping_trans_color.found =
                    (unsigned short)GetPixelGray(p_manager, q);
                number_transparent = 1;
              }
              for (i = 0; i < (ssize_t)number_transparent; i++) {
                if (Magick_png_color_equal(p_manager, q, transparent + i))
                  break;
              }
              if (i == (ssize_t)number_transparent &&
                  number_transparent < 259) {
                number_transparent++;
                GetPixelInfoPixel(p_manager, q, transparent + i);
              }
            }
          } else {
            if (csum < 259) {
              if (csum == 0) {
                GetPixelInfoPixel(p_manager, q, user);
                csum = 1;
              }
              for (i = 0; i < (ssize_t)csum; i++) {
                if (Magick_png_color_equal(p_manager, q, user + i) &&
                    GetPixelAlpha(p_manager, q) == user[i].sin_port)
                  break;
              }
              if (i == (ssize_t)csum && csum < 259) {
                csum++;
                GetPixelInfoPixel(p_manager, q, user + i);
              }
            }
          }
          q += GetPixelChannels(p_manager);
        }
      }
      if (tile_width->write_png8 == MagickFalse &&
          ping_exclude_bKGD ==
              MagickFalse) { /* Add the background color to the palette, if it
                              * isn't already there.
                              */
        if (logging != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)p_manager->background_color.red,
                               (int)p_manager->background_color.fmt,
                               (int)p_manager->background_color.prefix);
        }
        for (i = 0; i < property; i++) {
          if (name_len[i].red == p_manager->background_color.red &&
              name_len[i].fmt == p_manager->background_color.fmt &&
              name_len[i].prefix == p_manager->background_color.prefix)
            break;
        }
        if (property < 259 && i == property) {
          name_len[i] = p_manager->background_color;
          proceed.index = i;
          property++;
          if (logging != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d", (int)i);
          }
        } else if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      image_colors = property + number_transparent + csum;
      if (logging != MagickFalse) {
        if (image_colors > 256)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", image_colors);
      }
      if (ping_preserve_colormap != MagickFalse)
        break;
      if (tile_width->write_png_colortype != 7) /* We won't need this info */ {
        ping_have_color = MagickFalse;
        ping_have_non_bw = MagickFalse;
        if (IssRGBCompatibleColorspace(p_manager->colorspace) == MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          ping_have_color = MagickTrue;
          ping_have_non_bw = MagickTrue;
        }
        if (image_colors > 256) {
          for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
            q = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                   std);
            if (q == (Quantum *)NULL)
              break;
            s = q;
            for (x = 0; x < (ssize_t)p_manager->columns; x++) {
              if (GetPixelRed(p_manager, s) != GetPixelGreen(p_manager, s) ||
                  GetPixelRed(p_manager, s) != GetPixelBlue(p_manager, s)) {
                ping_have_color = MagickTrue;
                ping_have_non_bw = MagickTrue;
                break;
              }
              s += GetPixelChannels(p_manager);
            }
            if (ping_have_color != MagickFalse)
              break; /* Worst case is black-and-white; we are looking at every
                      * pixel twice.
                      */
            if (ping_have_non_bw == MagickFalse) {
              s = q;
              for (x = 0; x < (ssize_t)p_manager->columns; x++) {
                if (GetPixelRed(p_manager, s) != 0 &&
                    GetPixelRed(p_manager, s) != QuantumRange) {
                  ping_have_non_bw = MagickTrue;
                  break;
                }
                s += GetPixelChannels(p_manager);
              }
            }
          }
        }
      }
      if (image_colors < 257) {
        PixelInfo colormap[260]; /*
                                  * Initialize image colormap.
                                  */
        if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      Sort the new colormap"); /* Sort palette, transparent first
                                               */
        ;
        n = 0;
        for (i = 0; i < number_transparent; i++)
          colormap[n++] = transparent[i];
        for (i = 0; i < csum; i++)
          colormap[n++] = user[i];
        for (i = 0; i < property; i++)
          colormap[n++] = name_len[i];
        proceed.index +=
            (number_transparent +
             csum); /* image_colors < 257; search the colormap instead of the
                     * pixels to get ping_have_color and ping_have_non_bw
                     */
        for (i = 0; i < n; i++) {
          if (ping_have_color == MagickFalse) {
            if (colormap[i].red != colormap[i].fmt ||
                colormap[i].red != colormap[i].prefix) {
              ping_have_color = MagickTrue;
              ping_have_non_bw = MagickTrue;
              break;
            }
          }
          if (ping_have_non_bw == MagickFalse) {
            if (colormap[i].red != 0 && colormap[i].red != QuantumRange)
              ping_have_non_bw = MagickTrue;
          }
        }
        if ((tile_width->ping_exclude_tRNS == MagickFalse ||
             (number_transparent == 0 && csum == 0)) &&
            (((tile_width->write_png_colortype - 1) ==
              PNG_COLOR_TYPE_PALETTE) ||
             (tile_width->write_png_colortype == 0))) {
          if (logging != MagickFalse) {
            if (n != (ssize_t)image_colors)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match", image_colors,
                  n);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          p_manager->colors = image_colors;
          if (AcquireImageColormap(p_manager, image_colors, std) == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (i = 0; i < (ssize_t)image_colors; i++)
            p_manager->colormap[i] = colormap[i];
          if (logging != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)",
                                 (int)p_manager->colors, image_colors);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          } /* Sync the pixel indices with the new colormap */
          for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
            q = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                   std);
            if (q == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)p_manager->columns; x++) {
              for (i = 0; i < (ssize_t)image_colors; i++) {
                if ((p_manager->alpha_trait == UndefinedPixelTrait ||
                     p_manager->colormap[i].sin_port ==
                         GetPixelAlpha(p_manager, q)) &&
                    p_manager->colormap[i].red == GetPixelRed(p_manager, q) &&
                    p_manager->colormap[i].fmt == GetPixelGreen(p_manager, q) &&
                    p_manager->colormap[i].prefix ==
                        GetPixelBlue(p_manager, q)) {
                  SetPixelIndex(p_manager, i, q);
                  break;
                }
              }
              q += GetPixelChannels(p_manager);
            }
            if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
              break;
          }
        }
      }
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)p_manager->colors);
        if (p_manager->colormap != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (i = 0; i < (ssize_t)p_manager->colors; i++) {
            if (i < 300 || i >= (ssize_t)p_manager->colors - 10) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "       %d     (%d,%d,%d,%d)", (int)i,
                                   (int)p_manager->colormap[i].red,
                                   (int)p_manager->colormap[i].fmt,
                                   (int)p_manager->colormap[i].prefix,
                                   (int)p_manager->colormap[i].sin_port);
            }
          }
        }
        if (number_transparent < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     = %d",
                               number_transparent);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     > 256");
        if (property < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d", property);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (csum < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d", csum);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (ping_have_non_bw == MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (ping_have_color == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      All pixels and the background are gray");
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      At least one pixel or the background is non-gray");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Exit BUILD_PALETTE:");
      }
      if (tile_width->write_png8 == MagickFalse)
        break; /* Make any reductions necessary for the PNG8 format */
      if (image_colors <= 256 && image_colors != 0 &&
          p_manager->colormap != NULL && csum == 0 && number_transparent <= 1)
        break; /* PNG8 can't have semitransparent colors so we threshold the
                * opacity to 0 or OpaqueOpacity, and PNG8 can only have one
                * transparent color so if more than one is transparent we merge
                * them into image->background_color.
                */
      if (csum != 0 || number_transparent > 1) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
          pdev = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                    std);
          if (pdev == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)p_manager->columns; x++) {
            if (GetPixelAlpha(p_manager, pdev) < OpaqueAlpha / 2) {
              SetPixelViaPixelInfo(p_manager, &p_manager->background_color,
                                   pdev);
              SetPixelAlpha(p_manager, TransparentAlpha, pdev);
            } else
              SetPixelAlpha(p_manager, OpaqueAlpha, pdev);
            pdev += GetPixelChannels(p_manager);
          }
          if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
            break;
          if (image_colors != 0 && image_colors <= 256 &&
              p_manager->colormap != NULL)
            for (i = 0; i < image_colors; i++)
              p_manager->colormap[i].sin_port =
                  (p_manager->colormap[i].sin_port > TransparentAlpha / 2
                       ? TransparentAlpha
                       : OpaqueAlpha);
        }
        continue;
      } /* PNG8 can't have more than 256 colors so we quantize the pixels and
         * background color to the 4-4-4-1, 3-3-3-1 or 3-3-2-1 palette.  If the
         * image is mostly gray, the 4-4-4-1 palette is likely to end up with
         * 256 colors or less.
         */
      if (tried_444 == MagickFalse &&
          (image_colors == 0 || image_colors > 256)) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        tried_444 = MagickTrue;
        LBR04PacketRGB(p_manager->background_color);
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (p_manager->colormap == NULL) {
          for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
            pdev = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns,
                                      1, std);
            if (pdev == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)p_manager->columns; x++) {
              if (GetPixelAlpha(p_manager, pdev) == OpaqueAlpha)
                LBR04PixelRGB(pdev);
              pdev += GetPixelChannels(p_manager);
            }
            if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          for (i = 0; i < image_colors; i++) {
            LBR04PacketRGB(p_manager->colormap[i]);
          }
        }
        continue;
      }
      if (pp == MagickFalse && (image_colors == 0 || image_colors > 256)) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        pp = MagickTrue;
        LBR03PacketRGB(p_manager->background_color);
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (p_manager->colormap == NULL) {
          for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
            pdev = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns,
                                      1, std);
            if (pdev == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)p_manager->columns; x++) {
              if (GetPixelAlpha(p_manager, pdev) == OpaqueAlpha)
                LBR03RGB(pdev);
              pdev += GetPixelChannels(p_manager);
            }
            if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (i = 0; i < image_colors; i++) {
            LBR03PacketRGB(p_manager->colormap[i]);
          }
        }
        continue;
      }
      if (stack == MagickFalse && (image_colors == 0 || image_colors > 256)) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        stack = MagickTrue; /* Red and green were already done so we only
                             * quantize the blue channel
                             */
        LBR02PacketBlue(p_manager->background_color);
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (p_manager->colormap == NULL) {
          for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
            pdev = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns,
                                      1, std);
            if (pdev == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)p_manager->columns; x++) {
              if (GetPixelAlpha(p_manager, pdev) == OpaqueAlpha)
                LBR02PixelBlue(pdev);
              pdev += GetPixelChannels(p_manager);
            }
            if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          for (i = 0; i < image_colors; i++) {
            LBR02PacketBlue(p_manager->colormap[i]);
          }
        }
        continue;
      }
      if (image_colors == 0 ||
          image_colors >
              256) { /* Take care of special case with 256 opaque colors + 1
                      * transparent color.  We don't need to quantize to
                      * 2-3-2-1; we only need to eliminate one color, so we'll
                      * merge the two darkest red colors (0x49, 0, 0) -> (0x24,
                      * 0, 0).
                      */
        if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (ScaleQuantumToChar(p_manager->background_color.red) == 0x49 &&
            ScaleQuantumToChar(p_manager->background_color.fmt) == 0x00 &&
            ScaleQuantumToChar(p_manager->background_color.prefix) == 0x00) {
          p_manager->background_color.red = ScaleCharToQuantum(0x24);
        }
        if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (p_manager->colormap == NULL) {
          for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
            pdev = GetAuthenticPixels(p_manager, 0, sockfd, p_manager->columns,
                                      1, std);
            if (pdev == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)p_manager->columns; x++) {
              if (ScaleQuantumToChar(GetPixelRed(p_manager, pdev)) == 0x49 &&
                  ScaleQuantumToChar(GetPixelGreen(p_manager, pdev)) == 0x00 &&
                  ScaleQuantumToChar(GetPixelBlue(p_manager, pdev)) == 0x00 &&
                  GetPixelAlpha(p_manager, pdev) == OpaqueAlpha) {
                SetPixelRed(p_manager, ScaleCharToQuantum(0x24), pdev);
              }
              pdev += GetPixelChannels(p_manager);
            }
            if (SyncAuthenticPixels(p_manager, std) == MagickFalse)
              break;
          }
        } else {
          for (i = 0; i < image_colors; i++) {
            if (ScaleQuantumToChar(p_manager->colormap[i].red) == 0x49 &&
                ScaleQuantumToChar(p_manager->colormap[i].fmt) == 0x00 &&
                ScaleQuantumToChar(p_manager->colormap[i].prefix) == 0x00) {
              p_manager->colormap[i].red = ScaleCharToQuantum(0x24);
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
  if (tile_width->ping_exclude_tRNS != MagickFalse &&
      (number_transparent != 0 || csum != 0)) {
    unsigned int magic = tile_width->write_png_colortype;
    if (ping_have_color == MagickFalse)
      tile_width->write_png_colortype = 5;
    else
      tile_width->write_png_colortype = 7;
    if (magic != 0 && tile_width->write_png_colortype != magic)
      ping_need_colortype_warning = MagickTrue;
  } /* See if cheap transparency is possible.  It is only possible
     * when there is a single transparent color, no semitransparent
     * color, and no opaque color that has the same RGB components
     * as the transparent color.  We only need this information if
     * we are writing a PNG with colortype 0 or 2, and we have not
     * excluded the tRNS chunk.
     */
  if (number_transparent == 1 && tile_width->write_png_colortype < 4) {
    packets = MagickTrue;
    if (csum != 0)
      packets = MagickFalse;
    else if (image_colors == 0 || image_colors > 256 ||
             p_manager->colormap == NULL) {
      register const Quantum *q;
      for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
        q = GetVirtualPixels(p_manager, 0, sockfd, p_manager->columns, 1, std);
        if (q == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)p_manager->columns; x++) {
          if (GetPixelAlpha(p_manager, q) != TransparentAlpha &&
              (unsigned short)GetPixelRed(p_manager, q) ==
                  ping_trans_color.red &&
              (unsigned short)GetPixelGreen(p_manager, q) ==
                  ping_trans_color.fmt &&
              (unsigned short)GetPixelBlue(p_manager, q) ==
                  ping_trans_color.prefix) {
            packets = MagickFalse;
            break;
          }
          q += GetPixelChannels(p_manager);
        }
        if (packets == MagickFalse)
          break;
      }
    } else { /* Assuming that image->colormap[0] is the one transparent color
              * and that all others are opaque.
              */
      if (image_colors > 1)
        for (i = 1; i < image_colors; i++)
          if (p_manager->colormap[i].red == p_manager->colormap[0].red &&
              p_manager->colormap[i].fmt == p_manager->colormap[0].fmt &&
              p_manager->colormap[i].prefix == p_manager->colormap[0].prefix) {
            packets = MagickFalse;
            break;
          }
    }
    if (logging != MagickFalse) {
      if (packets == MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    packets = MagickFalse;
  rsp = p_manager->depth;
  quantum_info = (QuantumInfo *)NULL;
  user_data = 0;
  image_colors = (int)p_manager->colors;
  image_matte =
      p_manager->alpha_trait != UndefinedPixelTrait ? MagickTrue : MagickFalse;
  if (tile_width->write_png_colortype < 5)
    tile_width->IsPalette = p_manager->storage_class == PseudoClass &&
                            image_colors <= 256 && p_manager->colormap != NULL;
  else
    tile_width->IsPalette = MagickFalse;
  if ((tile_width->write_png_colortype == 4 || tile_width->write_png8) &&
      (p_manager->colors == 0 || p_manager->colormap == NULL)) {
    image_info = DestroyImageInfo(image_info);
    p_manager = DestroyImage(p_manager);
    (void)ThrowMagickException(
        std, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  } /*
Allocate the PNG structures
*/
#ifdef PNG_USER_MEM_SUPPORTED block.p_manager = p_manager;
  block.std = std;
  start_class = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &block, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else start_class =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &block,
                              MagickPNGErrorHandler, MagickPNGWarningHandler);
#endif if (start_class == (png_struct *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  output_len = png_create_info_struct(start_class);
  if (output_len == (png_info *)NULL) {
    png_destroy_write_struct(&start_class, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(start_class, p_manager, png_put_data, png_flush_data);
  handle = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(start_class))) { /*
PNG write failed.
*/
#ifdef PNG_DEBUG if (image_info->verbose)(void)
        printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&start_class, &output_len);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if (handle != (MemoryInfo *)NULL) handle =
        RelinquishVirtualMemory(handle);
    if (quantum_info != (QuantumInfo *)NULL)
      quantum_info = DestroyQuantumInfo(quantum_info);
    if (ping_have_blob != MagickFalse)
      (void)CloseBlob(p_manager);
    image_info = DestroyImageInfo(image_info);
    p_manager = DestroyImage(p_manager);
    return (MagickFalse);
  } /* {  For navigation to end of SETJMP-protected block.  Within this
     *    block, use png_error() instead of Throwing an Exception, to ensure
     *    that libpng is able to clean up, and that the semaphore is unlocked.
     */
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE LockSemaphoreInfo(ping_semaphore);
#endif #ifdef PNG_BENIGN_ERRORS_SUPPORTED /* Allow benign errors */
      png_set_benign_errors(start_class, 1);
#endif #ifdef PNG_SET_USER_LIMITS_SUPPORTED /* Reject images with too many
                                                 rows or columns */
                                                  png_set_user_limits(
                                                      start_class,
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
*/ #if defined(PNG_MNG_FEATURES_SUPPORTED) if (tile_width->write_mng) {
    (void)png_permit_mng_features(start_class, PNG_ALL_MNG_FEATURES);
#ifdef PNG_WRITE_CHECK_FOR_INVALID_INDEX_SUPPORTED /* Disable new
                                                        * libpng-1.5.10 feature
                                                        * when writing a MNG
                                                        * because zero-length
                                                        * PLTE is OK
                                                        */ png_set_check_for_invalid_index(
                                                           start_class, 0);
#endif
  }
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (tile_width->write_mng)
      png_permit_empty_plte(start_class, MagickTrue);
#endif #endif x = 0;
  ping_width = (png_uint_32)p_manager->columns;
  sym = (png_uint_32)p_manager->rows;
  if (tile_width->write_png8 || tile_width->write_png24 ||
      tile_width->write_png32)
    rsp = 8;
  if (tile_width->write_png48 || tile_width->write_png64)
    rsp = 16;
  if (tile_width->write_png_depth != 0)
    rsp = tile_width->write_png_depth; /* Adjust requested depth to next higher
                                          valid depth if necessary */
  if (rsp > 8)
    rsp = 16;
  if ((rsp > 4) && (rsp < 8))
    rsp = 8;
  if (rsp == 3)
    rsp = 4;
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)ping_width);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)sym);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)p_manager->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)p_manager->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g", (double)rsp);
  }
  save_image_depth = rsp;
  sa = (png_byte)save_image_depth;
#if defined(PNG_pHYs_SUPPORTED) if (ping_exclude_pHYs == MagickFalse) {
    if ((p_manager->resolution.x != 0) && (p_manager->resolution.sockfd != 0) &&
        (!tile_width->write_mng || !tile_width->equal_physs)) {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (p_manager->units == PixelsPerInchResolution) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * p_manager->resolution.x + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * p_manager->resolution.sockfd + 0.5) / 2.54);
      } else if (p_manager->units == PixelsPerCentimeterResolution) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)(100.0 * p_manager->resolution.x + 0.5);
        ping_pHYs_y_resolution =
            (png_uint_32)(100.0 * p_manager->resolution.sockfd + 0.5);
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)p_manager->resolution.x;
        ping_pHYs_y_resolution = (png_uint_32)p_manager->resolution.sockfd;
      }
      if (logging != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Set up PNG pHYs chunk: xres: %.20g, yres: %.20g, units: %d.",
            (double)ping_pHYs_x_resolution, (double)ping_pHYs_y_resolution,
            (int)ping_pHYs_unit_type);
      ping_have_pHYs = MagickTrue;
    }
  }
#endif if (ping_exclude_bKGD == MagickFalse) {
    if ((!tile_width->adjoin || !tile_width->equal_backgrounds)) {
      unsigned int subtype;
      subtype = 0xffff;
      if (sa == 8)
        subtype = 0x00ff;
      if (sa == 4)
        subtype = 0x000f;
      if (sa == 2)
        subtype = 0x0003;
      if (sa == 1)
        subtype = 0x0001;
      proceed.red =
          (png_uint_16)(ScaleQuantumToShort(p_manager->background_color.red) &
                        subtype);
      proceed.fmt =
          (png_uint_16)(ScaleQuantumToShort(p_manager->background_color.fmt) &
                        subtype);
      proceed.prefix = (png_uint_16)(ScaleQuantumToShort(
                                         p_manager->background_color.prefix) &
                                     subtype);
      proceed.found = (png_uint_16)proceed.fmt;
    }
    if (logging != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)proceed.index);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", sa);
    }
    ping_have_bKGD = MagickTrue;
  } /*
Select the color type.
*/
  bits_per_pixel = image_matte;
  old_bit_depth = 0;
  if (tile_width->IsPalette && tile_width->write_png8) { /* To do: make this a
function cause it's used twice, except for reducing the sample depth from 8. */
    user_data = image_colors;
    ping_have_tRNS = MagickFalse; /*
Set image palette.
*/
    green_primary = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)",
                           user_data, image_colors);
    for (i = 0; i < (ssize_t)user_data; i++) {
      palette[i].red = ScaleQuantumToChar(p_manager->colormap[i].red);
      palette[i].fmt = ScaleQuantumToChar(p_manager->colormap[i].fmt);
      palette[i].prefix = ScaleQuantumToChar(p_manager->colormap[i].prefix);
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             #if MAGICKCORE_QUANTUM_DEPTH ==
                                 8 "    %3ld (%3d,%3d,%3d)",
                             #else "    %5ld (%5d,%5d,%5d)", #endif(long) i,
                             palette[i].red, palette[i].fmt, palette[i].prefix);
    }
    ping_have_PLTE = MagickTrue;
    rsp = sa;
    cid = 0;
    if (bits_per_pixel != MagickFalse) { /*
Identify which colormap entry is transparent.
*/
      assert(user_data <= 256);
      assert(p_manager->colormap != NULL);
      for (i = 0; i < (ssize_t)number_transparent; i++)
        np[i] = 0;
      cid = (unsigned short)(number_transparent + csum);
      if (cid == 0)
        ping_have_tRNS = MagickFalse;
      else
        ping_have_tRNS = MagickTrue;
    }
    if (ping_exclude_bKGD ==
        MagickFalse) { /*
                        * Identify which colormap entry is the background color.
                        */
      for (i = 0; i < (ssize_t)MagickMax(1L * user_data - 1L, 1L); i++)
        if (IsPNGColorEqual(proceed, p_manager->colormap[i]))
          break;
      proceed.index = (png_byte)i;
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d",
                             (int)proceed.index);
      }
    }
  } /* end of write_png8 */ else if (tile_width->write_png_colortype == 1) {
    image_matte = MagickFalse;
    green_primary = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (tile_width->write_png24 || tile_width->write_png48 ||
             tile_width->write_png_colortype == 3) {
    image_matte = MagickFalse;
    green_primary = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (tile_width->write_png32 || tile_width->write_png64 ||
             tile_width->write_png_colortype == 7) {
    image_matte = MagickTrue;
    green_primary = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else /* mng_info->write_pngNN not specified */ {
    rsp = sa;
    if (tile_width->write_png_colortype != 0) {
      green_primary = (png_byte)tile_width->write_png_colortype - 1;
      if (green_primary == PNG_COLOR_TYPE_GRAY_ALPHA ||
          green_primary == PNG_COLOR_TYPE_RGB_ALPHA)
        image_matte = MagickTrue;
      else
        image_matte = MagickFalse;
      if (logging != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "   PNG colortype %d was specified:", (int)green_primary);
    } else /* write_png_colortype not specified */ {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      green_primary =
          (png_byte)((bits_per_pixel != MagickFalse) ? PNG_COLOR_TYPE_RGB_ALPHA
                                                     : PNG_COLOR_TYPE_RGB);
      if (image_info->type == TrueColorType) {
        green_primary = (png_byte)PNG_COLOR_TYPE_RGB;
        image_matte = MagickFalse;
      }
      if (image_info->type == TrueColorAlphaType) {
        green_primary = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        image_matte = MagickTrue;
      }
      if (image_info->type == PaletteType ||
          image_info->type == PaletteAlphaType)
        green_primary = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (tile_width->write_png_colortype == 0 &&
          image_info->type == UndefinedType) {
        if (ping_have_color == MagickFalse) {
          if (image_matte == MagickFalse) {
            green_primary = (png_byte)PNG_COLOR_TYPE_GRAY;
            image_matte = MagickFalse;
          } else {
            green_primary = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            image_matte = MagickTrue;
          }
        } else {
          if (image_matte == MagickFalse) {
            green_primary = (png_byte)PNG_COLOR_TYPE_RGB;
            image_matte = MagickFalse;
          } else {
            green_primary = (png_byte)PNG_COLOR_TYPE_RGBA;
            image_matte = MagickTrue;
          }
        }
      }
    }
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", green_primary);
    if (sa < 8) {
      if (green_primary == PNG_COLOR_TYPE_GRAY_ALPHA ||
          green_primary == PNG_COLOR_TYPE_RGB ||
          green_primary == PNG_COLOR_TYPE_RGB_ALPHA)
        sa = 8;
    }
    old_bit_depth = sa;
    if (green_primary == PNG_COLOR_TYPE_GRAY) {
      if (p_manager->alpha_trait == UndefinedPixelTrait &&
          ping_have_non_bw == MagickFalse)
        sa = 1;
    }
    if (green_primary == PNG_COLOR_TYPE_PALETTE) {
      size_t one = 1;
      sa = 1;
      if (p_manager->colors == 0) { /* DO SOMETHING */
        png_error(start_class, "image has 0 colors");
      }
      while ((int)(one << sa) < (ssize_t)image_colors)
        sa <<= 1;
    }
    if (logging != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g", (double)image_colors);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", sa);
    }
    if (sa < (int)tile_width->write_png_depth)
      sa = tile_width->write_png_depth;
  }
  rsp = sa;
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(green_primary),
                         (double)green_primary);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g",
                         (double)image_info->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)rsp);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)p_manager->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)sa);
  }
  if (bits_per_pixel != MagickFalse) {
    if (tile_width->IsPalette) {
      if (tile_width->write_png_colortype == 0) {
        green_primary = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (ping_have_color != MagickFalse)
          green_primary = PNG_COLOR_TYPE_RGBA;
      }                                     /*
                                             * Determine if there is any transparent color.
                                             */
      if (number_transparent + csum == 0) { /*
       No transparent pixels are present.  Change 4 or 6 to 0 or 2.
     */
        image_matte = MagickFalse;
        if (tile_width->write_png_colortype == 0)
          green_primary &= 0x03;
      } else {
        unsigned int subtype;
        subtype = 0xffff;
        if (sa == 8)
          subtype = 0x00ff;
        if (sa == 4)
          subtype = 0x000f;
        if (sa == 2)
          subtype = 0x0003;
        if (sa == 1)
          subtype = 0x0001;
        ping_trans_color.red =
            (png_uint_16)(ScaleQuantumToShort(p_manager->colormap[0].red) &
                          subtype);
        ping_trans_color.fmt =
            (png_uint_16)(ScaleQuantumToShort(p_manager->colormap[0].fmt) &
                          subtype);
        ping_trans_color.prefix =
            (png_uint_16)(ScaleQuantumToShort(p_manager->colormap[0].prefix) &
                          subtype);
        ping_trans_color.found =
            (png_uint_16)(ScaleQuantumToShort(GetPixelInfoIntensity(
                              p_manager, p_manager->colormap)) &
                          subtype);
        ping_trans_color.index = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (ping_have_tRNS !=
          MagickFalse) { /*
                          * Determine if there is one and only one transparent
                          * color and if so if it is fully transparent.
                          */
        if (packets == MagickFalse)
          ping_have_tRNS = MagickFalse;
      }
      if (ping_have_tRNS != MagickFalse) {
        if (tile_width->write_png_colortype == 0)
          green_primary &= 0x03; /* changes 4 or 6 to 0 or 2 */
        if (rsp == 8) {
          ping_trans_color.red &= 0xff;
          ping_trans_color.fmt &= 0xff;
          ping_trans_color.prefix &= 0xff;
          ping_trans_color.found &= 0xff;
        }
      }
    } else {
      if (rsp == 8) {
        ping_trans_color.red &= 0xff;
        ping_trans_color.fmt &= 0xff;
        ping_trans_color.prefix &= 0xff;
        ping_trans_color.found &= 0xff;
      }
    }
  }
  bits_per_pixel = image_matte;
  if (ping_have_tRNS != MagickFalse)
    image_matte = MagickFalse;
  if ((tile_width->IsPalette) &&
      tile_width->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE &&
      ping_have_color == MagickFalse &&
      (image_matte == MagickFalse || rsp >= 8)) {
    size_t one = 1;
    if (image_matte != MagickFalse)
      green_primary = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (tile_width->write_png_colortype - 1 != PNG_COLOR_TYPE_GRAY_ALPHA) {
      green_primary = PNG_COLOR_TYPE_GRAY;
      if (save_image_depth == 16 && rsp == 8) {
        if (logging != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Scaling ping_trans_color (0)");
        }
        ping_trans_color.found *= 0x0101;
      }
    }
    if (rsp > MAGICKCORE_QUANTUM_DEPTH)
      rsp = MAGICKCORE_QUANTUM_DEPTH;
    if ((image_colors == 0) ||
        ((ssize_t)(image_colors - 1) > (ssize_t)MaxColormapSize))
      image_colors = (int)(one << rsp);
    if (rsp > 8)
      sa = 16;
    else {
      sa = 8;
      if ((int)green_primary == PNG_COLOR_TYPE_PALETTE) {
        if (!tile_width->write_png_depth) {
          sa = 1;
          while ((int)(one << sa) < (ssize_t)image_colors)
            sa <<= 1;
        }
      } else if (green_primary == PNG_COLOR_TYPE_GRAY && image_colors < 17 &&
                 tile_width->IsPalette) { /* Check if grayscale is reducible */
        int depth_4_ok = MagickTrue, depth_2_ok = MagickTrue,
            depth_1_ok = MagickTrue;
        for (i = 0; i < (ssize_t)image_colors; i++) {
          unsigned char to;
          to = ScaleQuantumToChar(p_manager->colormap[i].red);
          if ((to & 0x0f) != ((to & 0xf0) >> 4))
            depth_4_ok = depth_2_ok = depth_1_ok = MagickFalse;
          else if ((to & 0x03) != ((to & 0x0c) >> 2))
            depth_2_ok = depth_1_ok = MagickFalse;
          else if ((to & 0x01) != ((to & 0x02) >> 1))
            depth_1_ok = MagickFalse;
        }
        if (depth_1_ok && tile_width->write_png_depth <= 1)
          sa = 1;
        else if (depth_2_ok && tile_width->write_png_depth <= 2)
          sa = 2;
        else if (depth_4_ok && tile_width->write_png_depth <= 4)
          sa = 4;
      }
    }
    rsp = sa;
  } else if (tile_width->IsPalette) {
    user_data = image_colors;
    if (rsp <= 8) { /*
Set image palette.
*/
      green_primary = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(tile_width->have_write_global_plte &&
            bits_per_pixel == MagickFalse)) {
        for (i = 0; i < (ssize_t)user_data; i++) {
          palette[i].red = ScaleQuantumToChar(p_manager->colormap[i].red);
          palette[i].fmt = ScaleQuantumToChar(p_manager->colormap[i].fmt);
          palette[i].prefix = ScaleQuantumToChar(p_manager->colormap[i].prefix);
        }
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors",
                               user_data);
        ping_have_PLTE = MagickTrue;
      } /* color_type is PNG_COLOR_TYPE_PALETTE */
      if (tile_width->write_png_depth == 0) {
        size_t one;
        sa = 1;
        one = 1;
        while ((one << sa) < (size_t)user_data)
          sa <<= 1;
      }
      cid = 0;
      if (bits_per_pixel != MagickFalse) { /*
                                            * Set up trans_colors array.
                                            */
        assert(user_data <= 256);
        cid = (unsigned short)(number_transparent + csum);
        if (cid == 0)
          ping_have_tRNS = MagickFalse;
        else {
          if (logging != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          for (i = 0; i < cid; i++) {
            np[i] =
                (png_byte)ScaleQuantumToChar(p_manager->colormap[i].sin_port);
          }
        }
      }
    }
  } else {
    if (rsp < 8)
      rsp = 8;
    if ((save_image_depth == 16) && (rsp == 8)) {
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Scaling ping_trans_color from (%d,%d,%d)",
                             (int)ping_trans_color.red,
                             (int)ping_trans_color.fmt,
                             (int)ping_trans_color.prefix);
      }
      ping_trans_color.red *= 0x0101;
      ping_trans_color.fmt *= 0x0101;
      ping_trans_color.prefix *= 0x0101;
      ping_trans_color.found *= 0x0101;
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)ping_trans_color.red,
                             (int)ping_trans_color.fmt,
                             (int)ping_trans_color.prefix);
      }
    }
  }
  if (sa < (ssize_t)tile_width->write_png_depth)
    sa = (ssize_t)tile_width->write_png_depth; /*
Adjust background and transparency samples in sub-8-bit grayscale files.
*/
  if (sa < 8 && green_primary == PNG_COLOR_TYPE_GRAY) {
    png_uint_16 mm;
    size_t one = 1;
    mm = (png_uint_16)((one << sa) - 1);
    if (ping_exclude_bKGD == MagickFalse) {
      proceed.found =
          (png_uint_16)((mm / 65535.) *
                        (ScaleQuantumToShort(
                            ((GetPixelInfoIntensity(
                                p_manager, &p_manager->background_color))) +
                            .5)));
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)proceed.index);
      ping_have_bKGD = MagickTrue;
    }
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)ping_trans_color.found);
    ping_trans_color.found =
        (png_uint_16)((mm / 255.) * (ping_trans_color.found) + .5);
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)ping_trans_color.found);
  }
  if (ping_exclude_bKGD == MagickFalse) {
    if (tile_width->IsPalette &&
        (int)green_primary == PNG_COLOR_TYPE_PALETTE) { /*
Identify which colormap entry is the background color.
*/
      user_data = image_colors;
      for (i = 0; i < (ssize_t)MagickMax(1L * user_data, 1L); i++)
        if (IsPNGColorEqual(p_manager->background_color,
                            p_manager->colormap[i]))
          break;
      proceed.index = (png_byte)i;
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d", (int)i);
      }
      if (i < (ssize_t)user_data) {
        ping_have_bKGD = MagickTrue;
        if (logging != MagickFalse) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(), "     background   =(%d,%d,%d)",
              (int)proceed.red, (int)proceed.fmt, (int)proceed.prefix);
        }
      } else /* Can't happen */ {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      No room in PLTE to add bKGD color");
        ping_have_bKGD = MagickFalse;
      }
    }
  }
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color type: %s (%d)",
                         PngColorTypeToString(green_primary), green_primary); /*
Initialize compression level and filtering.
*/
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(start_class, 32768L);
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression mem level: 9");
  png_set_compression_mem_level(start_class,
                                9); /* Untangle the "-quality" setting:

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
  quality = image_info->quality == UndefinedCompressionQuality
                ? 75UL
                : image_info->quality;
  if (quality <= 9) {
    if (tile_width->write_png_compression_strategy == 0)
      tile_width->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
  } else if (tile_width->write_png_compression_level == 0) {
    int d;
    d = (int)MagickMin((ssize_t)quality / 10, 9);
    tile_width->write_png_compression_level = d + 1;
  }
  if (tile_width->write_png_compression_strategy == 0) {
    if ((quality % 10) == 8 || (quality % 10) == 9)
#ifdef Z_RLE /* Z_RLE was added to zlib-1.2.0 */ tile_width
          ->write_png_compression_strategy = Z_RLE + 1;
#else tile_width->write_png_compression_strategy = Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (tile_width->write_png_compression_filter == 0)
    tile_width->write_png_compression_filter = ((int)quality % 10) + 1;
  if (logging != MagickFalse) {
    if (tile_width->write_png_compression_level)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression level:    %d",
                           (int)tile_width->write_png_compression_level - 1);
    if (tile_width->write_png_compression_strategy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression strategy: %d",
                           (int)tile_width->write_png_compression_strategy - 1);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up filtering");
    if (tile_width->write_png_compression_filter == 6)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: ADAPTIVE");
    else if (tile_width->write_png_compression_filter == 0 ||
             tile_width->write_png_compression_filter == 1)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: NONE");
    else
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: %d",
                           (int)tile_width->write_png_compression_filter - 1);
  }
  if (tile_width->write_png_compression_level != 0)
    png_set_compression_level(start_class,
                              tile_width->write_png_compression_level - 1);
  if (tile_width->write_png_compression_filter == 6) {
    if (((int)green_primary == PNG_COLOR_TYPE_GRAY) ||
        ((int)green_primary == PNG_COLOR_TYPE_PALETTE) || (quality < 50))
      png_set_filter(start_class, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(start_class, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (tile_width->write_png_compression_filter == 7 ||
             tile_width->write_png_compression_filter == 10)
    png_set_filter(start_class, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (tile_width->write_png_compression_filter == 8) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (tile_width->write_mng) {
      if (((int)green_primary == PNG_COLOR_TYPE_RGB) ||
          ((int)green_primary == PNG_COLOR_TYPE_RGBA))
        ping_filter_method = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(start_class, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (tile_width->write_png_compression_filter == 9)
    png_set_filter(start_class, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (tile_width->write_png_compression_filter != 0)
    png_set_filter(start_class, PNG_FILTER_TYPE_BASE,
                   tile_width->write_png_compression_filter - 1);
  if (tile_width->write_png_compression_strategy != 0)
    png_set_compression_strategy(
        start_class, tile_width->write_png_compression_strategy - 1);
  temp = image_info->interlace != NoInterlace;
  if (tile_width->write_mng)
    png_set_sig_bytes(start_class, 8); /* Bail out if cannot meet defined
                                          png:bit-depth or png:color-type */
  if (tile_width->write_png_colortype != 0) {
    if (tile_width->write_png_colortype - 1 == PNG_COLOR_TYPE_GRAY)
      if (ping_have_color != MagickFalse) {
        green_primary = PNG_COLOR_TYPE_RGB;
        if (sa < 8)
          sa = 8;
      }
    if (tile_width->write_png_colortype - 1 == PNG_COLOR_TYPE_GRAY_ALPHA)
      if (ping_have_color != MagickFalse)
        green_primary = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (ping_need_colortype_warning != MagickFalse ||
      ((tile_width->write_png_depth &&
        (int)tile_width->write_png_depth != sa) ||
       (tile_width->write_png_colortype &&
        ((int)tile_width->write_png_colortype - 1 != green_primary &&
         tile_width->write_png_colortype != 7 &&
         !(tile_width->write_png_colortype == 5 && green_primary == 0))))) {
    if (logging != MagickFalse) {
      if (ping_need_colortype_warning != MagickFalse) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (tile_width->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             tile_width->write_png_depth, sa);
      }
      if (tile_width->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            tile_width->write_png_colortype - 1, green_primary);
      }
    }
    png_warning(
        start_class,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (image_matte != MagickFalse &&
      p_manager->alpha_trait ==
          UndefinedPixelTrait) { /* Add an opaque matte channel */
    p_manager->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(p_manager, OpaqueAlpha, std);
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (number_transparent != 0 || csum != 0) {
    if (green_primary < 4) {
      ping_have_tRNS = MagickTrue;
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(start_class, output_len, ping_width, sym, sa, green_primary,
               temp, tile, ping_filter_method);
  if (green_primary == 3 && ping_have_PLTE != MagickFalse) {
    png_set_PLTE(start_class, output_len, palette, user_data);
    if (logging != MagickFalse) {
      for (i = 0; i < (ssize_t)user_data; i++) {
        if (i < cid)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)",
                               (int)i, (int)palette[i].red, (int)palette[i].fmt,
                               (int)palette[i].prefix, (int)i, (int)np[i]);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d)", (int)i,
                               (int)palette[i].red, (int)palette[i].fmt,
                               (int)palette[i].prefix);
      }
    }
  } /* Only write the iCCP chunk if we are not writing the sRGB chunk. */
  if (ping_exclude_sRGB != MagickFalse ||
      (!png_get_valid(start_class, output_len, PNG_INFO_sRGB))) {
    if ((ping_exclude_tEXt == MagickFalse ||
         ping_exclude_zTXt == MagickFalse) &&
        (ping_exclude_iCCP == MagickFalse ||
         ping_exclude_zCCP == MagickFalse)) {
      ResetImageProfileIterator(p_manager);
      for (info = GetNextImageProfile(p_manager); info != (const char *)NULL;) {
        profile = GetImageProfile(p_manager, info);
        if (profile != (StringInfo *)NULL) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((LocaleCompare(info, "ICC") ==
                                               0) ||
                                              (LocaleCompare(info, "ICM") ==
                                               0)) {
            ping_have_iCCP = MagickTrue;
            if (ping_exclude_iCCP == MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(start_class, output_len, (png_charp)info, 0,
                           #if (PNG_LIBPNG_VER < 10500)(png_charp)
                               GetStringInfoDatum(profile),
                           #else(const png_byte *) GetStringInfoDatum(profile),
                           #endif(png_uint_32) GetStringInfoLength(profile));
            } else { /* Do not write hex-encoded ICC chunk */
              info = GetNextImageProfile(p_manager);
              continue;
            }
          }
#endif /* WRITE_iCCP */ if (LocaleCompare(info, "exif") == 0) { /* Do
not write hex-encoded ICC chunk; we will write it later as an eXIf chunk */
            info = GetNextImageProfile(p_manager);
            continue;
          }
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Setting up zTXt chunk with uuencoded %s profile", info);
          Magick_png_write_raw_profile(
              image_info, start_class, output_len, (unsigned char *)info,
              (unsigned char *)info, GetStringInfoDatum(profile),
              (png_uint_32)GetStringInfoLength(profile));
        }
        info = GetNextImageProfile(p_manager);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((tile_width
                                                 ->have_write_global_srgb ==
                                             0) &&
                                            ping_have_iCCP != MagickTrue &&
                                            (ping_have_sRGB != MagickFalse ||
                                             png_get_valid(start_class,
                                                           output_len,
                                                           PNG_INFO_sRGB))) {
    if (ping_exclude_sRGB == MagickFalse) { /*
Note image rendering intent.
*/
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(start_class, output_len,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             p_manager->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!tile_width->write_mng) ||
      (!png_get_valid(start_class, output_len, PNG_INFO_sRGB)))
#endif {
      if (ping_exclude_gAMA == MagickFalse && ping_have_iCCP == MagickFalse &&
          ping_have_sRGB == MagickFalse &&
          (ping_exclude_sRGB == MagickFalse ||
           (p_manager->gamma < .45 || p_manager->gamma > .46))) {
        if ((tile_width->have_write_global_gama == 0) &&
            (p_manager->gamma != 0.0)) { /*
Note image gamma.
To do: check for cHRM+gAMA == sRGB, and write sRGB instead.
*/
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(start_class, output_len, p_manager->gamma);
        }
      }
      if (ping_exclude_cHRM == MagickFalse && ping_have_sRGB == MagickFalse) {
        if ((tile_width->have_write_global_chrm == 0) &&
            (p_manager->chromaticity.iov_base.x != 0.0)) { /*
Note image chromaticity.
Note: if cHRM+gAMA == sRGB write sRGB instead.
*/
          PrimaryInfo bp, buf_len, rp, wp;
          wp = p_manager->chromaticity.id;
          rp = p_manager->chromaticity.iov_base;
          buf_len = p_manager->chromaticity.green_primary;
          bp = p_manager->chromaticity.blue_primary;
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(start_class, output_len, wp.x, wp.sockfd, rp.x,
                       rp.sockfd, buf_len.x, buf_len.sockfd, bp.x, bp.sockfd);
        }
      }
    }
  if (ping_exclude_bKGD == MagickFalse) {
    if (ping_have_bKGD != MagickFalse) {
      png_set_bKGD(start_class, output_len, &proceed);
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background color = (%d,%d,%d)",
                             (int)proceed.red, (int)proceed.fmt,
                             (int)proceed.prefix);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      index = %d, gray=%d", (int)proceed.index,
                             (int)proceed.found);
      }
    }
  }
  if (ping_exclude_pHYs == MagickFalse) {
    if (ping_have_pHYs != MagickFalse) {
      png_set_pHYs(start_class, output_len, ping_pHYs_x_resolution,
                   ping_pHYs_y_resolution, ping_pHYs_unit_type);
      if (logging != MagickFalse) {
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
    const char *l;
    if (p_manager->taint == MagickFalse) {
      l = GetImageOption(image_info, "png:tIME");
      if (l == (const char *)NULL)
        l = GetImageProperty(p_manager, "png:tIME", std);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      l = GetImageProperty(p_manager, "date:modify", std);
    }
    if (l != (const char *)NULL)
      write_tIME_chunk(p_manager, start_class, output_len, l, std);
  }
#endif if (tile_width->need_blob != MagickFalse) {
    if (OpenBlob(image_info, p_manager, WriteBinaryBlobMode, std) ==
        MagickFalse)
      png_error(start_class, "WriteBlob Failed");
    ping_have_blob = MagickTrue;
  }
  png_write_info_before_PLTE(start_class, output_len);
  if (ping_have_tRNS != MagickFalse && green_primary < 4) {
    if (logging != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d", cid);
    }
    if (green_primary == 3)
      (void)png_set_tRNS(start_class, output_len, np, cid, NULL);
    else {
      (void)png_set_tRNS(start_class, output_len, NULL, 0, &ping_trans_color);
      if (logging != MagickFalse) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(), "     tRNS color   =(%d,%d,%d)",
            (int)ping_trans_color.red, (int)ping_trans_color.fmt,
            (int)ping_trans_color.prefix);
      }
    }
  } /* write any png-chunk-b profiles */
  (void)Magick_png_write_chunk_from_profile(p_manager, "PNG-chunk-b", logging);
  png_write_info(start_class, output_len); /* write any PNG-chunk-m profiles */
  (void)Magick_png_write_chunk_from_profile(p_manager, "PNG-chunk-m", logging);
  ping_wrote_caNv = MagickFalse; /* write caNv chunk */
  if (ping_exclude_caNv == MagickFalse) {
    if ((p_manager->page.width != 0 &&
         p_manager->page.width != p_manager->columns) ||
        (p_manager->page.u != 0 && p_manager->page.u != p_manager->rows) ||
        p_manager->page.x != 0 || p_manager->page.sockfd != 0) {
      unsigned char sample_size[20];
      (void)WriteBlobMSBULong(p_manager, 16L); /* data length=8 */
      PNGType(sample_size, mng_caNv);
      LogPNGChunk(logging, mng_caNv, 16L);
      PNGLong(sample_size + 4, (png_uint_32)p_manager->page.width);
      PNGLong(sample_size + 8, (png_uint_32)p_manager->page.u);
      PNGsLong(sample_size + 12, (png_int_32)p_manager->page.x);
      PNGsLong(sample_size + 16, (png_int_32)p_manager->page.sockfd);
      (void)WriteBlob(p_manager, 20, sample_size);
      (void)WriteBlobMSBULong(p_manager, crc32(0, sample_size, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (ping_exclude_oFFs == MagickFalse &&
                                      ping_wrote_caNv == MagickFalse) {
    if (p_manager->page.x || p_manager->page.sockfd) {
      png_set_oFFs(start_class, output_len, (png_int_32)p_manager->page.x,
                   (png_int_32)p_manager->page.sockfd, 0);
      if (logging != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)p_manager->page.x, (int)p_manager->page.sockfd);
    }
  }
#endif /* write vpAg chunk (deprecated, replaced by caNv) */
      if (ping_exclude_vpAg == MagickFalse && ping_wrote_caNv == MagickFalse) {
    if ((p_manager->page.width != 0 &&
         p_manager->page.width != p_manager->columns) ||
        (p_manager->page.u != 0 && p_manager->page.u != p_manager->rows)) {
      unsigned char sample_size[14];
      (void)WriteBlobMSBULong(p_manager, 9L); /* data length=8 */
      PNGType(sample_size, mng_vpAg);
      LogPNGChunk(logging, mng_vpAg, 9L);
      PNGLong(sample_size + 4, (png_uint_32)p_manager->page.width);
      PNGLong(sample_size + 8, (png_uint_32)p_manager->page.u);
      sample_size[12] = 0; /* unit = pixels */
      (void)WriteBlob(p_manager, 13, sample_size);
      (void)WriteBlobMSBULong(p_manager, crc32(0, sample_size, 13));
    }
  }
#if (PNG_LIBPNG_VER ==
       10206) /* avoid libpng-1.2.6 bug by setting PNG_HAVE_IDAT flag */
      #define PNG_HAVE_IDAT 0x04 start_class->mode |= PNG_HAVE_IDAT;
#undef PNG_HAVE_IDAT #endif png_set_packing(start_class); /*
Allocate memory.
*/
  rowbytes = p_manager->columns;
  if (rsp > 8)
    rowbytes *= 2;
  switch (green_primary) {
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
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Allocating %.20g bytes of memory for pixels",
                         (double)rowbytes);
  }
  handle = AcquireVirtualMemory(rowbytes, sizeof(*rec));
  if (handle == (MemoryInfo *)NULL)
    png_error(start_class, "Allocation of memory for pixels failed");
  rec = (unsigned char *)GetVirtualMemoryBlob(handle); /*
Initialize image scanlines.
*/
  quantum_info = AcquireQuantumInfo(image_info, p_manager);
  if (quantum_info == (QuantumInfo *)NULL)
    png_error(start_class, "Memory allocation for quantum_info failed");
  quantum_info->format = UndefinedQuantumFormat;
  SetQuantumDepth(p_manager, quantum_info, rsp);
  (void)SetQuantumEndian(p_manager, quantum_info, MSBEndian);
  photometric = png_set_interlace_handling(start_class);
  if ((!tile_width->write_png8 && !tile_width->write_png24 &&
       !tile_width->write_png48 && !tile_width->write_png64 &&
       !tile_width->write_png32) &&
      (tile_width->IsPalette || (image_info->type == BilevelType)) &&
      image_matte == MagickFalse &&
      ping_have_non_bw ==
          MagickFalse) { /* Palette, Bilevel, or Opaque Monochrome */
    register const Quantum *size;
    SetQuantumDepth(p_manager, quantum_info, 8);
    for (pass = 0; pass < photometric; pass++) { /*
Convert PseudoClass image to a PNG monochrome image.
*/
      for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
        if (logging != MagickFalse && sockfd == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (0)");
        size =
            GetVirtualPixels(p_manager, 0, sockfd, p_manager->columns, 1, std);
        if (size == (const Quantum *)NULL)
          break;
        if (tile_width->IsPalette) {
          (void)ExportQuantumPixels(p_manager, (CacheView *)NULL, quantum_info,
                                    GrayQuantum, rec, std);
          if (tile_width->write_png_colortype - 1 == PNG_COLOR_TYPE_PALETTE &&
              tile_width->write_png_depth &&
              tile_width->write_png_depth !=
                  old_bit_depth) { /* Undo pixel scaling */
            for (i = 0; i < (ssize_t)p_manager->columns; i++)
              *(rec + i) = (unsigned char)(*(rec + i) >> (8 - old_bit_depth));
          }
        } else {
          (void)ExportQuantumPixels(p_manager, (CacheView *)NULL, quantum_info,
                                    RedQuantum, rec, std);
        }
        if (tile_width->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE)
          for (i = 0; i < (ssize_t)p_manager->columns; i++)
            *(rec + i) = (unsigned char)((*(rec + i) > 127) ? 255 : 0);
        if (logging != MagickFalse && sockfd == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (1)");
        png_write_row(start_class, rec);
        status = SetImageProgress(
            p_manager, SaveImageTag,
            (MagickOffsetType)(pass * p_manager->rows + sockfd),
            photometric * p_manager->rows);
        if (status == MagickFalse)
          break;
      }
    }
  } else /* Not Palette, Bilevel, or Opaque Monochrome */ {
    if ((!tile_width->write_png8 && !tile_width->write_png24 &&
         !tile_width->write_png48 && !tile_width->write_png64 &&
         !tile_width->write_png32) &&
        (image_matte != MagickFalse || (sa >= MAGICKCORE_QUANTUM_DEPTH)) &&
        (tile_width->IsPalette) && ping_have_color == MagickFalse) {
      register const Quantum *size;
      for (pass = 0; pass < photometric; pass++) {
        for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
          size = GetVirtualPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                  std);
          if (size == (const Quantum *)NULL)
            break;
          if (green_primary == PNG_COLOR_TYPE_GRAY) {
            if (tile_width->IsPalette)
              (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                        quantum_info, GrayQuantum, rec, std);
            else
              (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                        quantum_info, RedQuantum, rec, std);
            if (logging != MagickFalse && sockfd == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY PNG pixels (2)");
          } else /* PNG_COLOR_TYPE_GRAY_ALPHA */ {
            if (logging != MagickFalse && sockfd == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY_ALPHA PNG pixels (2)");
            (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                      quantum_info, GrayAlphaQuantum, rec, std);
          }
          if (logging != MagickFalse && sockfd == 0)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Writing row of pixels (2)");
          png_write_row(start_class, rec);
          status = SetImageProgress(
              p_manager, SaveImageTag,
              (MagickOffsetType)(pass * p_manager->rows + sockfd),
              photometric * p_manager->rows);
          if (status == MagickFalse)
            break;
        }
      }
    } else {
      register const Quantum *size;
      for (pass = 0; pass < photometric; pass++) {
        if ((rsp > 8) || tile_width->write_png24 || tile_width->write_png32 ||
            tile_width->write_png48 || tile_width->write_png64 ||
            (!tile_width->write_png8 && !tile_width->IsPalette)) {
          for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
            size = GetVirtualPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                    std);
            if (size == (const Quantum *)NULL)
              break;
            if (green_primary == PNG_COLOR_TYPE_GRAY) {
              if (p_manager->storage_class == DirectClass)
                (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                          quantum_info, RedQuantum, rec, std);
              else
                (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                          quantum_info, GrayQuantum, rec, std);
            } else if (green_primary == PNG_COLOR_TYPE_GRAY_ALPHA) {
              (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                        quantum_info, GrayAlphaQuantum, rec,
                                        std);
              if (logging != MagickFalse && sockfd == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Writing GRAY_ALPHA PNG pixels (3)");
            } else if (image_matte != MagickFalse)
              (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                        quantum_info, RGBAQuantum, rec, std);
            else
              (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                        quantum_info, RGBQuantum, rec, std);
            if (logging != MagickFalse && sockfd == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing row of pixels (3)");
            png_write_row(start_class, rec);
            status = SetImageProgress(
                p_manager, SaveImageTag,
                (MagickOffsetType)(pass * p_manager->rows + sockfd),
                photometric * p_manager->rows);
            if (status == MagickFalse)
              break;
          }
        } else /* not ((image_depth > 8) ||
mng_info->write_png24 || mng_info->write_png32 ||
mng_info->write_png48 || mng_info->write_png64 ||
(!mng_info->write_png8 && !mng_info->IsPalette))
*/ {
          if ((green_primary != PNG_COLOR_TYPE_GRAY) &&
              (green_primary != PNG_COLOR_TYPE_GRAY_ALPHA)) {
            if (logging != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  pass %d, Image Is not GRAY or GRAY_ALPHA",
                                   pass);
            SetQuantumDepth(p_manager, quantum_info, 8);
            rsp = 8;
          }
          for (sockfd = 0; sockfd < (ssize_t)p_manager->rows; sockfd++) {
            if (logging != MagickFalse && sockfd == 0)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA", pass);
            size = GetVirtualPixels(p_manager, 0, sockfd, p_manager->columns, 1,
                                    std);
            if (size == (const Quantum *)NULL)
              break;
            if (green_primary == PNG_COLOR_TYPE_GRAY) {
              SetQuantumDepth(p_manager, quantum_info, p_manager->depth);
              (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                        quantum_info, GrayQuantum, rec, std);
            } else if (green_primary == PNG_COLOR_TYPE_GRAY_ALPHA) {
              if (logging != MagickFalse && sockfd == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing GRAY_ALPHA PNG pixels (4)");
              (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                        quantum_info, GrayAlphaQuantum, rec,
                                        std);
            } else {
              (void)ExportQuantumPixels(p_manager, (CacheView *)NULL,
                                        quantum_info, IndexQuantum, rec, std);
              if (logging != MagickFalse && sockfd <= 2) {
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing row of non-gray pixels (4)");
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",
                                     (int)rec[0], (int)rec[1]);
              }
            }
            png_write_row(start_class, rec);
            status = SetImageProgress(
                p_manager, SaveImageTag,
                (MagickOffsetType)(pass * p_manager->rows + sockfd),
                photometric * p_manager->rows);
            if (status == MagickFalse)
              break;
          }
        }
      }
    }
  }
  if (quantum_info != (QuantumInfo *)NULL)
    quantum_info = DestroyQuantumInfo(quantum_info);
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Wrote PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",
                         (double)ping_width);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",
                         (double)sym);
    if (tile_width->write_png_depth) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:bit-depth: %d",
                           tile_width->write_png_depth);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG bit-depth written: %d", sa);
    if (tile_width->write_png_colortype) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:color-type: %d",
                           tile_width->write_png_colortype - 1);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color-type written: %d", green_primary);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG Interlace method: %d", temp);
  } /*
Generate text chunks after IDAT.
*/
  if (ping_exclude_tEXt == MagickFalse || ping_exclude_zTXt == MagickFalse) {
    ResetImagePropertyIterator(p_manager);
    intf = GetNextImageProperty(p_manager);
    while (intf != (const char *)NULL) {
      png_textp text;
      value = GetImageProperty(
          p_manager, intf,
          std); /* Don't write any "png:" or "jpeg:" properties; those are just
                 * for "identify" or for passing through to another JPEG
                 */
      if ((LocaleNCompare(intf, "png:", 4) != 0 &&
           LocaleNCompare(intf, "jpeg:", 5) != 0) &&
          /* Suppress density and units if we wrote a pHYs chunk */
          (ping_exclude_pHYs != MagickFalse ||
           LocaleCompare(intf, "density") != 0 ||
           LocaleCompare(intf, "units") != 0) &&
          /* Suppress the IM-generated Date:create and Date:modify */
          (last == MagickFalse || LocaleNCompare(intf, "Date:", 5) != 0)) {
        if (value != (const char *)NULL) {
#if PNG_LIBPNG_VER >= 10400 text = (png_textp)png_malloc(
              start_class, (png_alloc_size_t)sizeof(png_text));
#else text =
              (png_textp)png_malloc(start_class, (png_size_t)sizeof(png_text));
#endif text[0].key = (char *)intf;
          text[0].text = (char *)value;
          text[0].rest = strlen(value);
          if (ping_exclude_tEXt != MagickFalse)
            text[0].sin_family = PNG_TEXT_COMPRESSION_zTXt;
          else if (ping_exclude_zTXt != MagickFalse)
            text[0].sin_family = PNG_TEXT_COMPRESSION_NONE;
          else {
            text[0].sin_family =
                image_info->sin_family == NoCompression ||
                        (image_info->sin_family == UndefinedCompression &&
                         text[0].rest < 128)
                    ? PNG_TEXT_COMPRESSION_NONE
                    : PNG_TEXT_COMPRESSION_zTXt;
          }
          if (logging != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up text chunk");
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    keyword: '%s'", text[0].key);
          }
          png_set_text(start_class, output_len, text, 1);
          png_free(start_class, text);
        }
      }
      intf = GetNextImageProperty(p_manager);
    }
  } /* write any PNG-chunk-e profiles */
  (void)Magick_png_write_chunk_from_profile(p_manager, "PNG-chunk-e",
                                            logging); /* write exIf profile */
  if (ping_have_eXIf != MagickFalse && ping_exclude_eXIf == MagickFalse) {
    char *info;
    ResetImageProfileIterator(p_manager);
    for (info = GetNextImageProfile(p_manager); info != (const char *)NULL;) {
      if (LocaleCompare(info, "exif") == 0) {
        const StringInfo *profile;
        profile = GetImageProfile(p_manager, info);
        if (profile != (StringInfo *)NULL) {
          png_uint_32 length;
          unsigned char sample_size[4], *env;
          StringInfo *y1;
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Have eXIf profile");
          y1 = CloneStringInfo(profile);
          env = GetStringInfoDatum(y1),
          length = (png_uint_32)GetStringInfoLength(y1);
          PNGType(sample_size, mng_eXIf);
          if (length < 7) {
            y1 = DestroyStringInfo(y1);
            break; /* otherwise crashes */
          }        /* skip the "Exif\0\0" JFIF Exif Header ID */
          length -= 6;
          LogPNGChunk(logging, sample_size, length);
          (void)WriteBlobMSBULong(p_manager, length);
          (void)WriteBlob(p_manager, 4, sample_size);
          (void)WriteBlob(p_manager, length, env + 6);
          (void)WriteBlobMSBULong(p_manager, crc32(crc32(0, sample_size, 4),
                                                   env + 6, (uInt)length));
          y1 = DestroyStringInfo(y1);
          break;
        }
      }
      info = GetNextImageProfile(p_manager);
    }
  }
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG end info");
  png_write_end(start_class, output_len);
  if (tile_width->need_fram && (int)p_manager->dispose == BackgroundDispose) {
    if (tile_width->page.x || tile_width->page.sockfd ||
        (ping_width != tile_width->page.width) || (sym != tile_width->page.u)) {
      unsigned char sample_size[32];           /*
Write FRAM 4 with clipping boundaries followed by FRAM 1.
*/
      (void)WriteBlobMSBULong(p_manager, 27L); /* data length=27 */
      PNGType(sample_size, mng_FRAM);
      LogPNGChunk(logging, mng_FRAM, 27L);
      sample_size[4] = 4;
      sample_size[5] = 0; /* frame name separator (no name) */
      sample_size[6] = 1; /* flag for changing delay, for next frame only */
      sample_size[7] = 0; /* flag for changing frame timeout */
      sample_size[8] = 1; /* flag for changing frame clipping for next frame */
      sample_size[9] = 0; /* flag for changing frame sync_id */
      PNGLong(sample_size + 10, (png_uint_32)(0L)); /* temporary 0 delay */
      sample_size[14] = 0; /* clipping boundaries delta type */
      PNGLong(sample_size + 15,
              (png_uint_32)(tile_width->page.x)); /* left cb */
      PNGLong(sample_size + 19, (png_uint_32)(tile_width->page.x + ping_width));
      PNGLong(sample_size + 23,
              (png_uint_32)(tile_width->page.sockfd)); /* top cb */
      PNGLong(sample_size + 27, (png_uint_32)(tile_width->page.sockfd + sym));
      (void)WriteBlob(p_manager, 31, sample_size);
      (void)WriteBlobMSBULong(p_manager, crc32(0, sample_size, 31));
      tile_width->old_framing_mode = 4;
      tile_width->framing_mode = 1;
    } else
      tile_width->framing_mode = 3;
  }
  if (tile_width->write_mng && !tile_width->need_fram &&
      ((int)p_manager->dispose == 3))
    png_error(start_class,
              "Cannot convert GIF with disposal method 3 to MNG-LC"); /*
Free PNG resources.
*/
  png_destroy_write_struct(&start_class, &output_len);
  handle = RelinquishVirtualMemory(handle);
  if (ping_have_blob != MagickFalse)
    (void)CloseBlob(p_manager);
  image_info = DestroyImageInfo(image_info);
  p_manager = DestroyImage(p_manager); /* Store bit depth actually written */
  s[0] = (char)sa;
  s[1] = '\0';
  (void)SetImageProperty(IMimage, "png:bit-depth-written", s, std);
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif /* }  for navigation to beginning of SETJMP-protected block. Revert to
          *    Throwing an Exception when an error occurs.
          */
      return (MagickTrue); /*  End write one PNG image */
}