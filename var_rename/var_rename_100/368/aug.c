static MagickBooleanType WriteOnePNGImage(MngInfo *sym_count,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage,
                                          ExceptionInfo *opcode) {
  char den[32], sin_family[32], libpng_vers[32], zlib_runv[32], zlib_vers[32];
  Image *s_addr;
  ImageInfo *gb;
  char s_len[2];
  const char *version_number, *property, *endian;
  const StringInfo *maxcount;
  int rows, p, ping_wrote_caNv;
  png_byte ping_trans_alpha[256];
  png_color bpp[257];
  png_color_16 arg, sample_size;
  png_info *temp;
  png_struct *ping;
  png_uint_32 diff, ping_width;
  ssize_t rq_nvec;
  MagickBooleanType substrs, attr, vda_next, z2, image, planes, xid,
      ping_have_PLTE, ping_have_bKGD, ping_have_eXIf, ping_have_iCCP,
      ping_have_pHYs, ping_have_sRGB, ping_have_tRNS, ping_exclude_bKGD,
      ping_exclude_cHRM, ping_exclude_date,
      /* ping_exclude_EXIF, */ ping_exclude_eXIf, ping_exclude_gAMA,
      ping_exclude_iCCP, /* ping_exclude_iTXt, */ ping_exclude_oFFs,
      ping_exclude_pHYs, ping_exclude_sRGB, ping_exclude_tEXt,
      ping_exclude_tIME, /* ping_exclude_tRNS, */ ping_exclude_vpAg,
      ping_exclude_caNv, ping_exclude_zCCP,
      /* hex-encoded iCCP */ ping_exclude_zTXt, prcvind, ping_preserve_iCCP, ic,
      top, gamma, ref, uint32_t;
  MemoryInfo *volatile prefix;
  QuantumInfo *passwd;
  PNGErrorInfo sc;
  register ssize_t e, output_len;
  unsigned char *dst;
  volatile int settings, offset, tiff, rsp, ping_compression_method,
      ping_filter_method, ret;
  volatile size_t length, parameters;
  size_t state, oldval, iter;
  int uid, value, vector, output, ok, ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  attr = LogMagickEvent(CoderEvent, GetMagickModule(),
                        "  Enter WriteOnePNGImage()");
  s_addr = CloneImage(IMimage, 0, 0, MagickFalse, opcode);
  gb = (ImageInfo *)CloneImageInfo(IMimage_info);
  if (gb == (ImageInfo *)NULL)
    ThrowWriterException(
        ResourceLimitError,
        "MemoryAllocationFailed"); /* Define these outside of the following "if
                                    * logging()" block so they will show in
                                    * debuggers.
                                    */
  *den = '\0';
  (void)ConcatenateMagickString(den, MagickLibVersionText, MagickPathExtent);
  (void)ConcatenateMagickString(den, MagickLibAddendum, MagickPathExtent);
  *libpng_vers = '\0';
  (void)ConcatenateMagickString(libpng_vers, PNG_LIBPNG_VER_STRING, 32);
  *sin_family = '\0';
  (void)ConcatenateMagickString(sin_family, png_get_libpng_ver(NULL), 32);
  *zlib_vers = '\0';
  (void)ConcatenateMagickString(zlib_vers, ZLIB_VERSION, 32);
  *zlib_runv = '\0';
  (void)ConcatenateMagickString(zlib_runv, zlib_version, 32);
  if (attr != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", den);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", libpng_vers);
    if (LocaleCompare(libpng_vers, sin_family) != 0) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", sin_family);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", zlib_vers);
    if (LocaleCompare(zlib_vers, zlib_runv) != 0) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", zlib_runv);
    }
  } /* Initialize some stuff */
  offset = 0, tiff = 0, rsp = 0, ping_compression_method = 0,
  ping_filter_method = 0, ret = 0;
  arg.ns = 0;
  arg.csum = 0;
  arg.options = 0;
  arg.pin = 0;
  arg.bytes_per_pixel = 0;
  sample_size.ns = 0;
  sample_size.csum = 0;
  sample_size.options = 0;
  sample_size.pin = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  z2 = MagickFalse;
  image = MagickFalse;
  planes = MagickTrue;
  xid = MagickTrue;
  ping_have_PLTE = MagickFalse;
  ping_have_bKGD = MagickFalse;
  ping_have_eXIf = MagickTrue;
  ping_have_iCCP = MagickFalse;
  ping_have_pHYs = MagickFalse;
  ping_have_sRGB = MagickFalse;
  ping_have_tRNS = MagickFalse;
  ping_exclude_bKGD = sym_count->ping_exclude_bKGD;
  ping_exclude_caNv = sym_count->ping_exclude_caNv;
  ping_exclude_cHRM = sym_count->ping_exclude_cHRM;
  ping_exclude_date = sym_count->ping_exclude_date;
  ping_exclude_eXIf = sym_count->ping_exclude_eXIf;
  ping_exclude_gAMA = sym_count->ping_exclude_gAMA;
  ping_exclude_iCCP = sym_count->ping_exclude_iCCP; /* ping_exclude_iTXt=mng_info->ping_exclude_iTXt;
                                                     */
  ping_exclude_oFFs = sym_count->ping_exclude_oFFs;
  ping_exclude_pHYs = sym_count->ping_exclude_pHYs;
  ping_exclude_sRGB = sym_count->ping_exclude_sRGB;
  ping_exclude_tEXt = sym_count->ping_exclude_tEXt;
  ping_exclude_tIME = sym_count->ping_exclude_tIME; /* ping_exclude_tRNS=mng_info->ping_exclude_tRNS;
                                                     */
  ping_exclude_vpAg = sym_count->ping_exclude_vpAg;
  ping_exclude_zCCP =
      sym_count->ping_exclude_zCCP; /* hex-encoded iCCP in zTXt */
  ping_exclude_zTXt = sym_count->ping_exclude_zTXt;
  prcvind = sym_count->prcvind;
  ping_preserve_iCCP = sym_count->ping_preserve_iCCP;
  ic = MagickFalse; /* Recognize the ICC sRGB profile and convert it to the sRGB
                     * chunk, i.e., eliminate the ICC profile and set
                     * image->rendering_intent. Note that this will not involve
                     * any changes to the actual pixels but merely passes
                     * information to applications that read the resulting PNG
                     * image.
                     *
                     * To do: recognize other variants of the sRGB profile,
                     * using the CRC to verify all recognized variants including
                     * the 7 already known.
                     *
                     * Work around libpng16+ rejecting some "known invalid sRGB
                     * profiles".
                     *
                     * Use something other than image->rendering_intent to
                     * record the fact that the sRGB profile was found.
                     *
                     * Record the ICC version (currently v2 or v4) of the
                     * incoming sRGB ICC profile.  Record the Blackpoint
                     * Compensation, if any.
                     */
  if (ping_exclude_sRGB == MagickFalse && ping_preserve_iCCP == MagickFalse) {
    char *version_number;
    const StringInfo *maxcount;
    ResetImageProfileIterator(s_addr);
    for (version_number = GetNextImageProfile(s_addr);
         version_number != (const char *)NULL;) {
      maxcount = GetImageProfile(s_addr, version_number);
      if (maxcount != (StringInfo *)NULL) {
        if ((LocaleCompare(version_number, "ICC") == 0) ||
            (LocaleCompare(version_number, "ICM") == 0)) {
          int tmp, af = 0;
          png_uint_32 rm, profile_crc = 0;
          unsigned char *aux;
          rm = (png_uint_32)GetStringInfoLength(maxcount);
          for (tmp = 0; sRGB_info[tmp].shdr > 0; tmp++) {
            if (rm == sRGB_info[tmp].shdr) {
              if (af == 0) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)rm);
                aux = GetStringInfoDatum(maxcount);
                profile_crc = crc32(0, aux, rm);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x",
                                     (unsigned int)profile_crc);
                af++;
              }
              if (profile_crc == sRGB_info[tmp].crc) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[tmp].intent));
                if (s_addr->rendering_intent == UndefinedIntent) {
                  s_addr->rendering_intent =
                      Magick_RenderingIntent_from_PNG_RenderingIntent(
                          sRGB_info[tmp].intent);
                }
                ping_exclude_iCCP = MagickTrue;
                ping_exclude_zCCP = MagickTrue;
                ping_have_sRGB = MagickTrue;
                break;
              }
            }
          }
          if (sRGB_info[tmp].shdr == 0)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)rm);
        }
      }
      version_number = GetNextImageProfile(s_addr);
    }
  }
  vector = 0;
  output = 0;
  ok = 0;
  if (attr != MagickFalse) {
    if (s_addr->storage_class == UndefinedClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=UndefinedClass");
    if (s_addr->storage_class == DirectClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=DirectClass");
    if (s_addr->storage_class == PseudoClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=PseudoClass");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         s_addr->taint ? "    image->taint=MagickTrue"
                                       : "    image->taint=MagickFalse");
  }
  if (s_addr->storage_class == PseudoClass &&
      (sym_count->write_png8 || sym_count->write_png24 ||
       sym_count->write_png32 || sym_count->write_png48 ||
       sym_count->write_png64 ||
       (sym_count->write_png_colortype != 1 &&
        sym_count->write_png_colortype != 5))) {
    (void)SyncImage(s_addr, opcode);
    s_addr->storage_class = DirectClass;
  }
  if (prcvind == MagickFalse) {
    if (s_addr->storage_class != PseudoClass &&
        s_addr->res !=
            NULL) { /* Free the bogus colormap; it can cause trouble later */
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(s_addr->res);
      s_addr->res = NULL;
    }
  }
  if (IssRGBCompatibleColorspace(s_addr->colorspace) == MagickFalse)
    (void)TransformImageColorspace(s_addr, sRGBColorspace, opcode); /*
Sometimes we get PseudoClass images whose RGB values don't match
the colors in the colormap.  This code syncs the RGB values.
*/
  if (s_addr->depth <= 8 && s_addr->taint &&
      s_addr->storage_class == PseudoClass)
    (void)SyncImage(s_addr, opcode);
#if (MAGICKCORE_QUANTUM_DEPTH == 8) if (s_addr->depth > 8) {
    if (attr != MagickFalse)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    s_addr->depth = 8;
  }
#endif /* Respect the -depth option */ if (s_addr->depth < 4) {
    register Quantum *proceed;
    if (s_addr->depth > 2) { /* Scale to 4-bit */
      LBR04PacketRGBO(s_addr->background_color);
      for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
        proceed =
            GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1, opcode);
        if (proceed == (Quantum *)NULL)
          break;
        for (output_len = 0; output_len < (ssize_t)s_addr->columns;
             output_len++) {
          LBR04PixelRGBA(proceed);
          proceed += GetPixelChannels(s_addr);
        }
        if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
          break;
      }
      if (s_addr->storage_class == PseudoClass && s_addr->res != NULL) {
        for (e = 0; e < (ssize_t)s_addr->colors; e++) {
          LBR04PacketRGBO(s_addr->res[e]);
        }
      }
    } else if (s_addr->depth > 1) { /* Scale to 2-bit */
      LBR02PacketRGBO(s_addr->background_color);
      for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
        proceed =
            GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1, opcode);
        if (proceed == (Quantum *)NULL)
          break;
        for (output_len = 0; output_len < (ssize_t)s_addr->columns;
             output_len++) {
          LBR02PixelRGBA(proceed);
          proceed += GetPixelChannels(s_addr);
        }
        if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
          break;
      }
      if (s_addr->storage_class == PseudoClass && s_addr->res != NULL) {
        for (e = 0; e < (ssize_t)s_addr->colors; e++) {
          LBR02PacketRGBO(s_addr->res[e]);
        }
      }
    } else { /* Scale to 1-bit */
      LBR01PacketRGBO(s_addr->background_color);
      for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
        proceed =
            GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1, opcode);
        if (proceed == (Quantum *)NULL)
          break;
        for (output_len = 0; output_len < (ssize_t)s_addr->columns;
             output_len++) {
          LBR01PixelRGBA(proceed);
          proceed += GetPixelChannels(s_addr);
        }
        if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
          break;
      }
      if (s_addr->storage_class == PseudoClass && s_addr->res != NULL) {
        for (e = 0; e < (ssize_t)s_addr->colors; e++) {
          LBR01PacketRGBO(s_addr->res[e]);
        }
      }
    }
  } /* To do: set to next higher multiple of 8 */
  if (s_addr->depth < 8)
    s_addr->depth = 8;
#if (MAGICKCORE_QUANTUM_DEPTH > 16) /* PNG does not handle depths greater than
                                       * 16 so reduce it even if lossy
                                       */
      if (s_addr->depth > 8) s_addr->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH >
              8) if (s_addr->depth > 8) { /* To do: fill low byte properly */
    s_addr->depth = 16;
  }
  if (s_addr->depth == 16 && sym_count->write_png_depth != 16)
    if (sym_count->write_png8 ||
        LosslessReduceDepthOK(s_addr, opcode) != MagickFalse)
      s_addr->depth = 8;
#endif settings = (int)s_addr->colors;
  vector = (int)s_addr->colors;
  ok = 0;
  output = 0;
  if (sym_count->write_png_colortype &&
      (sym_count->write_png_colortype > 4 ||
       (sym_count->write_png_depth >= 8 && sym_count->write_png_colortype < 4 &&
        s_addr->alpha_trait ==
            UndefinedPixelTrait))) { /* Avoid the expensive BUILD_PALETTE
                                      * operation if we're sure that we are not
                                      * going to need the result.
                                      */
    if (sym_count->write_png_colortype == 1 ||
        sym_count->write_png_colortype == 5)
      planes = MagickFalse;
    if (s_addr->alpha_trait != UndefinedPixelTrait) {
      ok = 2;
      output = 1;
    }
  }
  if (sym_count->write_png_colortype <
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
    gamma = MagickFalse;
    ref = MagickFalse;
    uint32_t = MagickFalse;
    for (uid = 0; uid < 6;
         uid++) { /*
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
                   * Even if the user wants to force GrayAlpha or RGBA
                   * (colortype 4 or 6) we need to check for bogus non-opaque
                   * values, at least.
                   */
      int y;
      PixelInfo magick[260], pchg[260], transparent[260];
      register const Quantum *s_len;
      register Quantum *sin_port, *proceed;
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (attr != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g",
                             (double)s_addr->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g", (double)s_addr->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)s_addr->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g", (double)s_addr->depth);
        if (s_addr->storage_class == PseudoClass && s_addr->res != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          for (e = 0; e < 256; e++) {
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                (int)e, (int)s_addr->res[e].ns, (int)s_addr->res[e].csum,
                (int)s_addr->res[e].options, (int)s_addr->res[e].src);
          }
          for (e = s_addr->colors - 10; e < (ssize_t)s_addr->colors; e++) {
            if (e > 255) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "        %d    (%d,%d,%d,%d)",
                  (int)e, (int)s_addr->res[e].ns, (int)s_addr->res[e].csum,
                  (int)s_addr->res[e].options, (int)s_addr->res[e].src);
            }
          }
        }
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)s_addr->colors);
        if (s_addr->colors == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        (zero means unknown)");
        if (prcvind == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Regenerate the colormap");
      }
      settings = 0;
      vector = 0;
      output = 0;
      ok = 0;
      for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
        sin_port =
            GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1, opcode);
        if (sin_port == (Quantum *)NULL)
          break;
        for (output_len = 0; output_len < (ssize_t)s_addr->columns;
             output_len++) {
          if (s_addr->alpha_trait == UndefinedPixelTrait ||
              GetPixelAlpha(s_addr, sin_port) == OpaqueAlpha) {
            if (vector < 259) {
              if (vector == 0) {
                GetPixelInfoPixel(s_addr, sin_port, magick);
                magick[0].src = OpaqueAlpha;
                vector = 1;
              }
              for (e = 0; e < (ssize_t)vector; e++) {
                if (Magick_png_color_equal(s_addr, sin_port, magick + e))
                  break;
              }
              if (e == (ssize_t)vector && vector < 259) {
                vector++;
                GetPixelInfoPixel(s_addr, sin_port, magick + e);
                magick[e].src = OpaqueAlpha;
              }
            }
          } else if (GetPixelAlpha(s_addr, sin_port) == TransparentAlpha) {
            if (ok < 259) {
              if (ok == 0) {
                GetPixelInfoPixel(s_addr, sin_port, transparent);
                sample_size.ns = (unsigned short)GetPixelRed(s_addr, sin_port);
                sample_size.csum =
                    (unsigned short)GetPixelGreen(s_addr, sin_port);
                sample_size.options =
                    (unsigned short)GetPixelBlue(s_addr, sin_port);
                sample_size.pin =
                    (unsigned short)GetPixelGray(s_addr, sin_port);
                ok = 1;
              }
              for (e = 0; e < (ssize_t)ok; e++) {
                if (Magick_png_color_equal(s_addr, sin_port, transparent + e))
                  break;
              }
              if (e == (ssize_t)ok && ok < 259) {
                ok++;
                GetPixelInfoPixel(s_addr, sin_port, transparent + e);
              }
            }
          } else {
            if (output < 259) {
              if (output == 0) {
                GetPixelInfoPixel(s_addr, sin_port, pchg);
                output = 1;
              }
              for (e = 0; e < (ssize_t)output; e++) {
                if (Magick_png_color_equal(s_addr, sin_port, pchg + e) &&
                    GetPixelAlpha(s_addr, sin_port) == pchg[e].src)
                  break;
              }
              if (e == (ssize_t)output && output < 259) {
                output++;
                GetPixelInfoPixel(s_addr, sin_port, pchg + e);
              }
            }
          }
          sin_port += GetPixelChannels(s_addr);
        }
      }
      if (sym_count->write_png8 == MagickFalse &&
          ping_exclude_bKGD ==
              MagickFalse) { /* Add the background color to the palette, if it
                              * isn't already there.
                              */
        if (attr != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)s_addr->background_color.ns,
                               (int)s_addr->background_color.csum,
                               (int)s_addr->background_color.options);
        }
        for (e = 0; e < vector; e++) {
          if (magick[e].ns == s_addr->background_color.ns &&
              magick[e].csum == s_addr->background_color.csum &&
              magick[e].options == s_addr->background_color.options)
            break;
        }
        if (vector < 259 && e == vector) {
          magick[e] = s_addr->background_color;
          arg.bytes_per_pixel = e;
          vector++;
          if (attr != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d", (int)e);
          }
        } else if (attr != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      settings = vector + ok + output;
      if (attr != MagickFalse) {
        if (settings > 256)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", settings);
      }
      if (prcvind != MagickFalse)
        break;
      if (sym_count->write_png_colortype != 7) /* We won't need this info */ {
        planes = MagickFalse;
        xid = MagickFalse;
        if (IssRGBCompatibleColorspace(s_addr->colorspace) == MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          planes = MagickTrue;
          xid = MagickTrue;
        }
        if (settings > 256) {
          for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
            sin_port = GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns,
                                          1, opcode);
            if (sin_port == (Quantum *)NULL)
              break;
            s_len = sin_port;
            for (output_len = 0; output_len < (ssize_t)s_addr->columns;
                 output_len++) {
              if (GetPixelRed(s_addr, s_len) != GetPixelGreen(s_addr, s_len) ||
                  GetPixelRed(s_addr, s_len) != GetPixelBlue(s_addr, s_len)) {
                planes = MagickTrue;
                xid = MagickTrue;
                break;
              }
              s_len += GetPixelChannels(s_addr);
            }
            if (planes != MagickFalse)
              break; /* Worst case is black-and-white; we are looking at every
                      * pixel twice.
                      */
            if (xid == MagickFalse) {
              s_len = sin_port;
              for (output_len = 0; output_len < (ssize_t)s_addr->columns;
                   output_len++) {
                if (GetPixelRed(s_addr, s_len) != 0 &&
                    GetPixelRed(s_addr, s_len) != QuantumRange) {
                  xid = MagickTrue;
                  break;
                }
                s_len += GetPixelChannels(s_addr);
              }
            }
          }
        }
      }
      if (settings < 257) {
        PixelInfo res[260]; /*
                             * Initialize image colormap.
                             */
        if (attr != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      Sort the new colormap"); /* Sort palette, transparent first
                                               */
        ;
        y = 0;
        for (e = 0; e < ok; e++)
          res[y++] = transparent[e];
        for (e = 0; e < output; e++)
          res[y++] = pchg[e];
        for (e = 0; e < vector; e++)
          res[y++] = magick[e];
        arg.bytes_per_pixel +=
            (ok +
             output); /* image_colors < 257; search the colormap instead of the
                       * pixels to get ping_have_color and ping_have_non_bw
                       */
        for (e = 0; e < y; e++) {
          if (planes == MagickFalse) {
            if (res[e].ns != res[e].csum || res[e].ns != res[e].options) {
              planes = MagickTrue;
              xid = MagickTrue;
              break;
            }
          }
          if (xid == MagickFalse) {
            if (res[e].ns != 0 && res[e].ns != QuantumRange)
              xid = MagickTrue;
          }
        }
        if ((sym_count->ping_exclude_tRNS == MagickFalse ||
             (ok == 0 && output == 0)) &&
            (((sym_count->write_png_colortype - 1) == PNG_COLOR_TYPE_PALETTE) ||
             (sym_count->write_png_colortype == 0))) {
          if (attr != MagickFalse) {
            if (y != (ssize_t)settings)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match", settings, y);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          s_addr->colors = settings;
          if (AcquireImageColormap(s_addr, settings, opcode) == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (e = 0; e < (ssize_t)settings; e++)
            s_addr->res[e] = res[e];
          if (attr != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)",
                                 (int)s_addr->colors, settings);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          } /* Sync the pixel indices with the new colormap */
          for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
            sin_port = GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns,
                                          1, opcode);
            if (sin_port == (Quantum *)NULL)
              break;
            for (output_len = 0; output_len < (ssize_t)s_addr->columns;
                 output_len++) {
              for (e = 0; e < (ssize_t)settings; e++) {
                if ((s_addr->alpha_trait == UndefinedPixelTrait ||
                     s_addr->res[e].src == GetPixelAlpha(s_addr, sin_port)) &&
                    s_addr->res[e].ns == GetPixelRed(s_addr, sin_port) &&
                    s_addr->res[e].csum == GetPixelGreen(s_addr, sin_port) &&
                    s_addr->res[e].options == GetPixelBlue(s_addr, sin_port)) {
                  SetPixelIndex(s_addr, e, sin_port);
                  break;
                }
              }
              sin_port += GetPixelChannels(s_addr);
            }
            if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
              break;
          }
        }
      }
      if (attr != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)s_addr->colors);
        if (s_addr->res != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (e = 0; e < (ssize_t)s_addr->colors; e++) {
            if (e < 300 || e >= (ssize_t)s_addr->colors - 10) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(), "       %d     (%d,%d,%d,%d)",
                  (int)e, (int)s_addr->res[e].ns, (int)s_addr->res[e].csum,
                  (int)s_addr->res[e].options, (int)s_addr->res[e].src);
            }
          }
        }
        if (ok < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     = %d", ok);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_transparent     > 256");
        if (vector < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d", vector);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (output < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d", output);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (xid == MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (planes == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      All pixels and the background are gray");
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      At least one pixel or the background is non-gray");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Exit BUILD_PALETTE:");
      }
      if (sym_count->write_png8 == MagickFalse)
        break; /* Make any reductions necessary for the PNG8 format */
      if (settings <= 256 && settings != 0 && s_addr->res != NULL &&
          output == 0 && ok <= 1)
        break; /* PNG8 can't have semitransparent colors so we threshold the
                * opacity to 0 or OpaqueOpacity, and PNG8 can only have one
                * transparent color so if more than one is transparent we merge
                * them into image->background_color.
                */
      if (output != 0 || ok > 1) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
          proceed = GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1,
                                       opcode);
          if (proceed == (Quantum *)NULL)
            break;
          for (output_len = 0; output_len < (ssize_t)s_addr->columns;
               output_len++) {
            if (GetPixelAlpha(s_addr, proceed) < OpaqueAlpha / 2) {
              SetPixelViaPixelInfo(s_addr, &s_addr->background_color, proceed);
              SetPixelAlpha(s_addr, TransparentAlpha, proceed);
            } else
              SetPixelAlpha(s_addr, OpaqueAlpha, proceed);
            proceed += GetPixelChannels(s_addr);
          }
          if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
            break;
          if (settings != 0 && settings <= 256 && s_addr->res != NULL)
            for (e = 0; e < settings; e++)
              s_addr->res[e].src =
                  (s_addr->res[e].src > TransparentAlpha / 2 ? TransparentAlpha
                                                             : OpaqueAlpha);
        }
        continue;
      } /* PNG8 can't have more than 256 colors so we quantize the pixels and
         * background color to the 4-4-4-1, 3-3-3-1 or 3-3-2-1 palette.  If the
         * image is mostly gray, the 4-4-4-1 palette is likely to end up with
         * 256 colors or less.
         */
      if (uint32_t == MagickFalse && (settings == 0 || settings > 256)) {
        if (attr != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        uint32_t = MagickTrue;
        LBR04PacketRGB(s_addr->background_color);
        if (attr != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (s_addr->res == NULL) {
          for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
            proceed = GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1,
                                         opcode);
            if (proceed == (Quantum *)NULL)
              break;
            for (output_len = 0; output_len < (ssize_t)s_addr->columns;
                 output_len++) {
              if (GetPixelAlpha(s_addr, proceed) == OpaqueAlpha)
                LBR04PixelRGB(proceed);
              proceed += GetPixelChannels(s_addr);
            }
            if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (attr != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          for (e = 0; e < settings; e++) {
            LBR04PacketRGB(s_addr->res[e]);
          }
        }
        continue;
      }
      if (ref == MagickFalse && (settings == 0 || settings > 256)) {
        if (attr != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        ref = MagickTrue;
        LBR03PacketRGB(s_addr->background_color);
        if (attr != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (s_addr->res == NULL) {
          for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
            proceed = GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1,
                                         opcode);
            if (proceed == (Quantum *)NULL)
              break;
            for (output_len = 0; output_len < (ssize_t)s_addr->columns;
                 output_len++) {
              if (GetPixelAlpha(s_addr, proceed) == OpaqueAlpha)
                LBR03RGB(proceed);
              proceed += GetPixelChannels(s_addr);
            }
            if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (attr != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (e = 0; e < settings; e++) {
            LBR03PacketRGB(s_addr->res[e]);
          }
        }
        continue;
      }
      if (gamma == MagickFalse && (settings == 0 || settings > 256)) {
        if (attr != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        gamma = MagickTrue; /* Red and green were already done so we only
                             * quantize the blue channel
                             */
        LBR02PacketBlue(s_addr->background_color);
        if (attr != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (s_addr->res == NULL) {
          for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
            proceed = GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1,
                                         opcode);
            if (proceed == (Quantum *)NULL)
              break;
            for (output_len = 0; output_len < (ssize_t)s_addr->columns;
                 output_len++) {
              if (GetPixelAlpha(s_addr, proceed) == OpaqueAlpha)
                LBR02PixelBlue(proceed);
              proceed += GetPixelChannels(s_addr);
            }
            if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (attr != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          for (e = 0; e < settings; e++) {
            LBR02PacketBlue(s_addr->res[e]);
          }
        }
        continue;
      }
      if (settings == 0 ||
          settings > 256) { /* Take care of special case with 256 opaque colors
                             * + 1 transparent color.  We don't need to quantize
                             * to 2-3-2-1; we only need to eliminate one color,
                             * so we'll merge the two darkest red colors (0x49,
                             * 0, 0) -> (0x24, 0, 0).
                             */
        if (attr != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (ScaleQuantumToChar(s_addr->background_color.ns) == 0x49 &&
            ScaleQuantumToChar(s_addr->background_color.csum) == 0x00 &&
            ScaleQuantumToChar(s_addr->background_color.options) == 0x00) {
          s_addr->background_color.ns = ScaleCharToQuantum(0x24);
        }
        if (attr != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (s_addr->res == NULL) {
          for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
            proceed = GetAuthenticPixels(s_addr, 0, rq_nvec, s_addr->columns, 1,
                                         opcode);
            if (proceed == (Quantum *)NULL)
              break;
            for (output_len = 0; output_len < (ssize_t)s_addr->columns;
                 output_len++) {
              if (ScaleQuantumToChar(GetPixelRed(s_addr, proceed)) == 0x49 &&
                  ScaleQuantumToChar(GetPixelGreen(s_addr, proceed)) == 0x00 &&
                  ScaleQuantumToChar(GetPixelBlue(s_addr, proceed)) == 0x00 &&
                  GetPixelAlpha(s_addr, proceed) == OpaqueAlpha) {
                SetPixelRed(s_addr, ScaleCharToQuantum(0x24), proceed);
              }
              proceed += GetPixelChannels(s_addr);
            }
            if (SyncAuthenticPixels(s_addr, opcode) == MagickFalse)
              break;
          }
        } else {
          for (e = 0; e < settings; e++) {
            if (ScaleQuantumToChar(s_addr->res[e].ns) == 0x49 &&
                ScaleQuantumToChar(s_addr->res[e].csum) == 0x00 &&
                ScaleQuantumToChar(s_addr->res[e].options) == 0x00) {
              s_addr->res[e].ns = ScaleCharToQuantum(0x24);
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
  if (sym_count->ping_exclude_tRNS != MagickFalse && (ok != 0 || output != 0)) {
    unsigned int colortype = sym_count->write_png_colortype;
    if (planes == MagickFalse)
      sym_count->write_png_colortype = 5;
    else
      sym_count->write_png_colortype = 7;
    if (colortype != 0 && sym_count->write_png_colortype != colortype)
      ic = MagickTrue;
  } /* See if cheap transparency is possible.  It is only possible
     * when there is a single transparent color, no semitransparent
     * color, and no opaque color that has the same RGB components
     * as the transparent color.  We only need this information if
     * we are writing a PNG with colortype 0 or 2, and we have not
     * excluded the tRNS chunk.
     */
  if (ok == 1 && sym_count->write_png_colortype < 4) {
    image = MagickTrue;
    if (output != 0)
      image = MagickFalse;
    else if (settings == 0 || settings > 256 || s_addr->res == NULL) {
      register const Quantum *sin_port;
      for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
        sin_port =
            GetVirtualPixels(s_addr, 0, rq_nvec, s_addr->columns, 1, opcode);
        if (sin_port == (Quantum *)NULL)
          break;
        for (output_len = 0; output_len < (ssize_t)s_addr->columns;
             output_len++) {
          if (GetPixelAlpha(s_addr, sin_port) != TransparentAlpha &&
              (unsigned short)GetPixelRed(s_addr, sin_port) == sample_size.ns &&
              (unsigned short)GetPixelGreen(s_addr, sin_port) ==
                  sample_size.csum &&
              (unsigned short)GetPixelBlue(s_addr, sin_port) ==
                  sample_size.options) {
            image = MagickFalse;
            break;
          }
          sin_port += GetPixelChannels(s_addr);
        }
        if (image == MagickFalse)
          break;
      }
    } else { /* Assuming that image->colormap[0] is the one transparent color
              * and that all others are opaque.
              */
      if (settings > 1)
        for (e = 1; e < settings; e++)
          if (s_addr->res[e].ns == s_addr->res[0].ns &&
              s_addr->res[e].csum == s_addr->res[0].csum &&
              s_addr->res[e].options == s_addr->res[0].options) {
            image = MagickFalse;
            break;
          }
    }
    if (attr != MagickFalse) {
      if (image == MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    image = MagickFalse;
  length = s_addr->depth;
  passwd = (QuantumInfo *)NULL;
  value = 0;
  settings = (int)s_addr->colors;
  substrs =
      s_addr->alpha_trait != UndefinedPixelTrait ? MagickTrue : MagickFalse;
  if (sym_count->write_png_colortype < 5)
    sym_count->IsPalette = s_addr->storage_class == PseudoClass &&
                           settings <= 256 && s_addr->res != NULL;
  else
    sym_count->IsPalette = MagickFalse;
  if ((sym_count->write_png_colortype == 4 || sym_count->write_png8) &&
      (s_addr->colors == 0 || s_addr->res == NULL)) {
    gb = DestroyImageInfo(gb);
    s_addr = DestroyImage(s_addr);
    (void)ThrowMagickException(
        opcode, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  } /*
Allocate the PNG structures
*/
#ifdef PNG_USER_MEM_SUPPORTED sc.s_addr = s_addr;
  sc.opcode = opcode;
  ping = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &sc, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else ping =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &sc, MagickPNGErrorHandler,
                              MagickPNGWarningHandler);
#endif if (ping == (png_struct *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  temp = png_create_info_struct(ping);
  if (temp == (png_info *)NULL) {
    png_destroy_write_struct(&ping, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(ping, s_addr, png_put_data, png_flush_data);
  prefix = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(ping))) { /*
PNG write failed.
*/
#ifdef PNG_DEBUG if (gb->verbose)(void) printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&ping, &temp);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if (prefix != (MemoryInfo *)NULL) prefix =
        RelinquishVirtualMemory(prefix);
    if (passwd != (QuantumInfo *)NULL)
      passwd = DestroyQuantumInfo(passwd);
    if (z2 != MagickFalse)
      (void)CloseBlob(s_addr);
    gb = DestroyImageInfo(gb);
    s_addr = DestroyImage(s_addr);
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
*/ #if defined(PNG_MNG_FEATURES_SUPPORTED) if (sym_count->write_mng) {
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
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (sym_count->write_mng)
      png_permit_empty_plte(ping, MagickTrue);
#endif #endif output_len = 0;
  ping_width = (png_uint_32)s_addr->columns;
  diff = (png_uint_32)s_addr->rows;
  if (sym_count->write_png8 || sym_count->write_png24 || sym_count->write_png32)
    length = 8;
  if (sym_count->write_png48 || sym_count->write_png64)
    length = 16;
  if (sym_count->write_png_depth != 0)
    length = sym_count->write_png_depth; /* Adjust requested depth to next
                                            higher valid depth if necessary */
  if (length > 8)
    length = 16;
  if ((length > 4) && (length < 8))
    length = 8;
  if (length == 3)
    length = 4;
  if (attr != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)ping_width);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)diff);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)s_addr->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)s_addr->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g", (double)length);
  }
  iter = length;
  offset = (png_byte)iter;
#if defined(PNG_pHYs_SUPPORTED) if (ping_exclude_pHYs == MagickFalse) {
    if ((s_addr->resolution.output_len != 0) &&
        (s_addr->resolution.rq_nvec != 0) &&
        (!sym_count->write_mng || !sym_count->equal_physs)) {
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (s_addr->units == PixelsPerInchResolution) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * s_addr->resolution.output_len + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * s_addr->resolution.rq_nvec + 0.5) / 2.54);
      } else if (s_addr->units == PixelsPerCentimeterResolution) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)(100.0 * s_addr->resolution.output_len + 0.5);
        ping_pHYs_y_resolution =
            (png_uint_32)(100.0 * s_addr->resolution.rq_nvec + 0.5);
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)s_addr->resolution.output_len;
        ping_pHYs_y_resolution = (png_uint_32)s_addr->resolution.rq_nvec;
      }
      if (attr != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Set up PNG pHYs chunk: xres: %.20g, yres: %.20g, units: %d.",
            (double)ping_pHYs_x_resolution, (double)ping_pHYs_y_resolution,
            (int)ping_pHYs_unit_type);
      ping_have_pHYs = MagickTrue;
    }
  }
#endif if (ping_exclude_bKGD == MagickFalse) {
    if ((!sym_count->adjoin || !sym_count->equal_backgrounds)) {
      unsigned int size_offset;
      size_offset = 0xffff;
      if (offset == 8)
        size_offset = 0x00ff;
      if (offset == 4)
        size_offset = 0x000f;
      if (offset == 2)
        size_offset = 0x0003;
      if (offset == 1)
        size_offset = 0x0001;
      arg.ns = (png_uint_16)(ScaleQuantumToShort(s_addr->background_color.ns) &
                             size_offset);
      arg.csum =
          (png_uint_16)(ScaleQuantumToShort(s_addr->background_color.csum) &
                        size_offset);
      arg.options =
          (png_uint_16)(ScaleQuantumToShort(s_addr->background_color.options) &
                        size_offset);
      arg.pin = (png_uint_16)arg.csum;
    }
    if (attr != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)arg.bytes_per_pixel);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", offset);
    }
    ping_have_bKGD = MagickTrue;
  } /*
Select the color type.
*/
  vda_next = substrs;
  parameters = 0;
  if (sym_count->IsPalette && sym_count->write_png8) { /* To do: make this a
function cause it's used twice, except for reducing the sample depth from 8. */
    value = settings;
    ping_have_tRNS = MagickFalse; /*
Set image palette.
*/
    tiff = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (attr != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)", value,
                           settings);
    for (e = 0; e < (ssize_t)value; e++) {
      bpp[e].ns = ScaleQuantumToChar(s_addr->res[e].ns);
      bpp[e].csum = ScaleQuantumToChar(s_addr->res[e].csum);
      bpp[e].options = ScaleQuantumToChar(s_addr->res[e].options);
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             #if MAGICKCORE_QUANTUM_DEPTH ==
                                 8 "    %3ld (%3d,%3d,%3d)",
                             #else "    %5ld (%5d,%5d,%5d)", #endif(long) e,
                             bpp[e].ns, bpp[e].csum, bpp[e].options);
    }
    ping_have_PLTE = MagickTrue;
    length = offset;
    ret = 0;
    if (vda_next != MagickFalse) { /*
Identify which colormap entry is transparent.
*/
      assert(value <= 256);
      assert(s_addr->res != NULL);
      for (e = 0; e < (ssize_t)ok; e++)
        ping_trans_alpha[e] = 0;
      ret = (unsigned short)(ok + output);
      if (ret == 0)
        ping_have_tRNS = MagickFalse;
      else
        ping_have_tRNS = MagickTrue;
    }
    if (ping_exclude_bKGD ==
        MagickFalse) { /*
                        * Identify which colormap entry is the background color.
                        */
      for (e = 0; e < (ssize_t)MagickMax(1L * value - 1L, 1L); e++)
        if (IsPNGColorEqual(arg, s_addr->res[e]))
          break;
      arg.bytes_per_pixel = (png_byte)e;
      if (attr != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d",
                             (int)arg.bytes_per_pixel);
      }
    }
  } /* end of write_png8 */ else if (sym_count->write_png_colortype == 1) {
    substrs = MagickFalse;
    tiff = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (sym_count->write_png24 || sym_count->write_png48 ||
             sym_count->write_png_colortype == 3) {
    substrs = MagickFalse;
    tiff = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (sym_count->write_png32 || sym_count->write_png64 ||
             sym_count->write_png_colortype == 7) {
    substrs = MagickTrue;
    tiff = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else /* mng_info->write_pngNN not specified */ {
    length = offset;
    if (sym_count->write_png_colortype != 0) {
      tiff = (png_byte)sym_count->write_png_colortype - 1;
      if (tiff == PNG_COLOR_TYPE_GRAY_ALPHA || tiff == PNG_COLOR_TYPE_RGB_ALPHA)
        substrs = MagickTrue;
      else
        substrs = MagickFalse;
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   PNG colortype %d was specified:", (int)tiff);
    } else /* write_png_colortype not specified */ {
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      tiff = (png_byte)((vda_next != MagickFalse) ? PNG_COLOR_TYPE_RGB_ALPHA
                                                  : PNG_COLOR_TYPE_RGB);
      if (gb->type == TrueColorType) {
        tiff = (png_byte)PNG_COLOR_TYPE_RGB;
        substrs = MagickFalse;
      }
      if (gb->type == TrueColorAlphaType) {
        tiff = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        substrs = MagickTrue;
      }
      if (gb->type == PaletteType || gb->type == PaletteAlphaType)
        tiff = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (sym_count->write_png_colortype == 0 && gb->type == UndefinedType) {
        if (planes == MagickFalse) {
          if (substrs == MagickFalse) {
            tiff = (png_byte)PNG_COLOR_TYPE_GRAY;
            substrs = MagickFalse;
          } else {
            tiff = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            substrs = MagickTrue;
          }
        } else {
          if (substrs == MagickFalse) {
            tiff = (png_byte)PNG_COLOR_TYPE_RGB;
            substrs = MagickFalse;
          } else {
            tiff = (png_byte)PNG_COLOR_TYPE_RGBA;
            substrs = MagickTrue;
          }
        }
      }
    }
    if (attr != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", tiff);
    if (offset < 8) {
      if (tiff == PNG_COLOR_TYPE_GRAY_ALPHA || tiff == PNG_COLOR_TYPE_RGB ||
          tiff == PNG_COLOR_TYPE_RGB_ALPHA)
        offset = 8;
    }
    parameters = offset;
    if (tiff == PNG_COLOR_TYPE_GRAY) {
      if (s_addr->alpha_trait == UndefinedPixelTrait && xid == MagickFalse)
        offset = 1;
    }
    if (tiff == PNG_COLOR_TYPE_PALETTE) {
      size_t frame = 1;
      offset = 1;
      if (s_addr->colors == 0) { /* DO SOMETHING */
        png_error(ping, "image has 0 colors");
      }
      while ((int)(frame << offset) < (ssize_t)settings)
        offset <<= 1;
    }
    if (attr != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g", (double)settings);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", offset);
    }
    if (offset < (int)sym_count->write_png_depth)
      offset = sym_count->write_png_depth;
  }
  length = offset;
  if (attr != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(tiff), (double)tiff);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g", (double)gb->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)length);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)s_addr->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)offset);
  }
  if (vda_next != MagickFalse) {
    if (sym_count->IsPalette) {
      if (sym_count->write_png_colortype == 0) {
        tiff = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (planes != MagickFalse)
          tiff = PNG_COLOR_TYPE_RGBA;
      }                       /*
                               * Determine if there is any transparent color.
                               */
      if (ok + output == 0) { /*
       No transparent pixels are present.  Change 4 or 6 to 0 or 2.
     */
        substrs = MagickFalse;
        if (sym_count->write_png_colortype == 0)
          tiff &= 0x03;
      } else {
        unsigned int size_offset;
        size_offset = 0xffff;
        if (offset == 8)
          size_offset = 0x00ff;
        if (offset == 4)
          size_offset = 0x000f;
        if (offset == 2)
          size_offset = 0x0003;
        if (offset == 1)
          size_offset = 0x0001;
        sample_size.ns =
            (png_uint_16)(ScaleQuantumToShort(s_addr->res[0].ns) & size_offset);
        sample_size.csum =
            (png_uint_16)(ScaleQuantumToShort(s_addr->res[0].csum) &
                          size_offset);
        sample_size.options =
            (png_uint_16)(ScaleQuantumToShort(s_addr->res[0].options) &
                          size_offset);
        sample_size.pin =
            (png_uint_16)(ScaleQuantumToShort(
                              GetPixelInfoIntensity(s_addr, s_addr->res)) &
                          size_offset);
        sample_size.bytes_per_pixel = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (ping_have_tRNS !=
          MagickFalse) { /*
                          * Determine if there is one and only one transparent
                          * color and if so if it is fully transparent.
                          */
        if (image == MagickFalse)
          ping_have_tRNS = MagickFalse;
      }
      if (ping_have_tRNS != MagickFalse) {
        if (sym_count->write_png_colortype == 0)
          tiff &= 0x03; /* changes 4 or 6 to 0 or 2 */
        if (length == 8) {
          sample_size.ns &= 0xff;
          sample_size.csum &= 0xff;
          sample_size.options &= 0xff;
          sample_size.pin &= 0xff;
        }
      }
    } else {
      if (length == 8) {
        sample_size.ns &= 0xff;
        sample_size.csum &= 0xff;
        sample_size.options &= 0xff;
        sample_size.pin &= 0xff;
      }
    }
  }
  vda_next = substrs;
  if (ping_have_tRNS != MagickFalse)
    substrs = MagickFalse;
  if ((sym_count->IsPalette) &&
      sym_count->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE &&
      planes == MagickFalse && (substrs == MagickFalse || length >= 8)) {
    size_t frame = 1;
    if (substrs != MagickFalse)
      tiff = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (sym_count->write_png_colortype - 1 != PNG_COLOR_TYPE_GRAY_ALPHA) {
      tiff = PNG_COLOR_TYPE_GRAY;
      if (iter == 16 && length == 8) {
        if (attr != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Scaling ping_trans_color (0)");
        }
        sample_size.pin *= 0x0101;
      }
    }
    if (length > MAGICKCORE_QUANTUM_DEPTH)
      length = MAGICKCORE_QUANTUM_DEPTH;
    if ((settings == 0) || ((ssize_t)(settings - 1) > (ssize_t)MaxColormapSize))
      settings = (int)(frame << length);
    if (length > 8)
      offset = 16;
    else {
      offset = 8;
      if ((int)tiff == PNG_COLOR_TYPE_PALETTE) {
        if (!sym_count->write_png_depth) {
          offset = 1;
          while ((int)(frame << offset) < (ssize_t)settings)
            offset <<= 1;
        }
      } else if (tiff == PNG_COLOR_TYPE_GRAY && settings < 17 &&
                 sym_count->IsPalette) { /* Check if grayscale is reducible */
        int result = MagickTrue, pixels = MagickTrue, width = MagickTrue;
        for (e = 0; e < (ssize_t)settings; e++) {
          unsigned char net;
          net = ScaleQuantumToChar(s_addr->res[e].ns);
          if ((net & 0x0f) != ((net & 0xf0) >> 4))
            result = pixels = width = MagickFalse;
          else if ((net & 0x03) != ((net & 0x0c) >> 2))
            pixels = width = MagickFalse;
          else if ((net & 0x01) != ((net & 0x02) >> 1))
            width = MagickFalse;
        }
        if (width && sym_count->write_png_depth <= 1)
          offset = 1;
        else if (pixels && sym_count->write_png_depth <= 2)
          offset = 2;
        else if (result && sym_count->write_png_depth <= 4)
          offset = 4;
      }
    }
    length = offset;
  } else if (sym_count->IsPalette) {
    value = settings;
    if (length <= 8) { /*
Set image palette.
*/
      tiff = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(sym_count->have_write_global_plte && vda_next == MagickFalse)) {
        for (e = 0; e < (ssize_t)value; e++) {
          bpp[e].ns = ScaleQuantumToChar(s_addr->res[e].ns);
          bpp[e].csum = ScaleQuantumToChar(s_addr->res[e].csum);
          bpp[e].options = ScaleQuantumToChar(s_addr->res[e].options);
        }
        if (attr != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors", value);
        ping_have_PLTE = MagickTrue;
      } /* color_type is PNG_COLOR_TYPE_PALETTE */
      if (sym_count->write_png_depth == 0) {
        size_t frame;
        offset = 1;
        frame = 1;
        while ((frame << offset) < (size_t)value)
          offset <<= 1;
      }
      ret = 0;
      if (vda_next != MagickFalse) { /*
                                      * Set up trans_colors array.
                                      */
        assert(value <= 256);
        ret = (unsigned short)(ok + output);
        if (ret == 0)
          ping_have_tRNS = MagickFalse;
        else {
          if (attr != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          for (e = 0; e < ret; e++) {
            ping_trans_alpha[e] =
                (png_byte)ScaleQuantumToChar(s_addr->res[e].src);
          }
        }
      }
    }
  } else {
    if (length < 8)
      length = 8;
    if ((iter == 16) && (length == 8)) {
      if (attr != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Scaling ping_trans_color from (%d,%d,%d)",
                             (int)sample_size.ns, (int)sample_size.csum,
                             (int)sample_size.options);
      }
      sample_size.ns *= 0x0101;
      sample_size.csum *= 0x0101;
      sample_size.options *= 0x0101;
      sample_size.pin *= 0x0101;
      if (attr != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)sample_size.ns, (int)sample_size.csum,
                             (int)sample_size.options);
      }
    }
  }
  if (offset < (ssize_t)sym_count->write_png_depth)
    offset = (ssize_t)sym_count->write_png_depth; /*
Adjust background and transparency samples in sub-8-bit grayscale files.
*/
  if (offset < 8 && tiff == PNG_COLOR_TYPE_GRAY) {
    png_uint_16 infile;
    size_t frame = 1;
    infile = (png_uint_16)((frame << offset) - 1);
    if (ping_exclude_bKGD == MagickFalse) {
      arg.pin = (png_uint_16)((infile / 65535.) *
                              (ScaleQuantumToShort(
                                  ((GetPixelInfoIntensity(
                                      s_addr, &s_addr->background_color))) +
                                  .5)));
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)arg.bytes_per_pixel);
      ping_have_bKGD = MagickTrue;
    }
    if (attr != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)sample_size.pin);
    sample_size.pin = (png_uint_16)((infile / 255.) * (sample_size.pin) + .5);
    if (attr != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)sample_size.pin);
  }
  if (ping_exclude_bKGD == MagickFalse) {
    if (sym_count->IsPalette && (int)tiff == PNG_COLOR_TYPE_PALETTE) { /*
Identify which colormap entry is the background color.
*/
      value = settings;
      for (e = 0; e < (ssize_t)MagickMax(1L * value, 1L); e++)
        if (IsPNGColorEqual(s_addr->background_color, s_addr->res[e]))
          break;
      arg.bytes_per_pixel = (png_byte)e;
      if (attr != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d", (int)e);
      }
      if (e < (ssize_t)value) {
        ping_have_bKGD = MagickTrue;
        if (attr != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     background   =(%d,%d,%d)", (int)arg.ns,
                               (int)arg.csum, (int)arg.options);
        }
      } else /* Can't happen */ {
        if (attr != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      No room in PLTE to add bKGD color");
        ping_have_bKGD = MagickFalse;
      }
    }
  }
  if (attr != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color type: %s (%d)",
                         PngColorTypeToString(tiff), tiff); /*
Initialize compression level and filtering.
*/
  if (attr != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(ping, 32768L);
  if (attr != MagickFalse)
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
  state = gb->state == UndefinedCompressionQuality ? 75UL : gb->state;
  if (state <= 9) {
    if (sym_count->write_png_compression_strategy == 0)
      sym_count->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
  } else if (sym_count->write_png_compression_level == 0) {
    int compression;
    compression = (int)MagickMin((ssize_t)state / 10, 9);
    sym_count->write_png_compression_level = compression + 1;
  }
  if (sym_count->write_png_compression_strategy == 0) {
    if ((state % 10) == 8 || (state % 10) == 9)
#ifdef Z_RLE /* Z_RLE was added to zlib-1.2.0 */ sym_count
          ->write_png_compression_strategy = Z_RLE + 1;
#else sym_count->write_png_compression_strategy = Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (sym_count->write_png_compression_filter == 0)
    sym_count->write_png_compression_filter = ((int)state % 10) + 1;
  if (attr != MagickFalse) {
    if (sym_count->write_png_compression_level)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression level:    %d",
                           (int)sym_count->write_png_compression_level - 1);
    if (sym_count->write_png_compression_strategy)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression strategy: %d",
                           (int)sym_count->write_png_compression_strategy - 1);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up filtering");
    if (sym_count->write_png_compression_filter == 6)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: ADAPTIVE");
    else if (sym_count->write_png_compression_filter == 0 ||
             sym_count->write_png_compression_filter == 1)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: NONE");
    else
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: %d",
                           (int)sym_count->write_png_compression_filter - 1);
  }
  if (sym_count->write_png_compression_level != 0)
    png_set_compression_level(ping, sym_count->write_png_compression_level - 1);
  if (sym_count->write_png_compression_filter == 6) {
    if (((int)tiff == PNG_COLOR_TYPE_GRAY) ||
        ((int)tiff == PNG_COLOR_TYPE_PALETTE) || (state < 50))
      png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (sym_count->write_png_compression_filter == 7 ||
             sym_count->write_png_compression_filter == 10)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (sym_count->write_png_compression_filter == 8) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (sym_count->write_mng) {
      if (((int)tiff == PNG_COLOR_TYPE_RGB) ||
          ((int)tiff == PNG_COLOR_TYPE_RGBA))
        ping_filter_method = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (sym_count->write_png_compression_filter == 9)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (sym_count->write_png_compression_filter != 0)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE,
                   sym_count->write_png_compression_filter - 1);
  if (sym_count->write_png_compression_strategy != 0)
    png_set_compression_strategy(ping,
                                 sym_count->write_png_compression_strategy - 1);
  rsp = gb->interlace != NoInterlace;
  if (sym_count->write_mng)
    png_set_sig_bytes(ping, 8); /* Bail out if cannot meet defined png:bit-depth
                                   or png:color-type */
  if (sym_count->write_png_colortype != 0) {
    if (sym_count->write_png_colortype - 1 == PNG_COLOR_TYPE_GRAY)
      if (planes != MagickFalse) {
        tiff = PNG_COLOR_TYPE_RGB;
        if (offset < 8)
          offset = 8;
      }
    if (sym_count->write_png_colortype - 1 == PNG_COLOR_TYPE_GRAY_ALPHA)
      if (planes != MagickFalse)
        tiff = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (ic != MagickFalse ||
      ((sym_count->write_png_depth &&
        (int)sym_count->write_png_depth != offset) ||
       (sym_count->write_png_colortype &&
        ((int)sym_count->write_png_colortype - 1 != tiff &&
         sym_count->write_png_colortype != 7 &&
         !(sym_count->write_png_colortype == 5 && tiff == 0))))) {
    if (attr != MagickFalse) {
      if (ic != MagickFalse) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (sym_count->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             sym_count->write_png_depth, offset);
      }
      if (sym_count->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            sym_count->write_png_colortype - 1, tiff);
      }
    }
    png_warning(
        ping,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (substrs != MagickFalse &&
      s_addr->alpha_trait ==
          UndefinedPixelTrait) { /* Add an opaque matte channel */
    s_addr->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(s_addr, OpaqueAlpha, opcode);
    if (attr != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (ok != 0 || output != 0) {
    if (tiff < 4) {
      ping_have_tRNS = MagickTrue;
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (attr != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(ping, temp, ping_width, diff, offset, tiff, rsp,
               ping_compression_method, ping_filter_method);
  if (tiff == 3 && ping_have_PLTE != MagickFalse) {
    png_set_PLTE(ping, temp, bpp, value);
    if (attr != MagickFalse) {
      for (e = 0; e < (ssize_t)value; e++) {
        if (e < ret)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)",
                               (int)e, (int)bpp[e].ns, (int)bpp[e].csum,
                               (int)bpp[e].options, (int)e,
                               (int)ping_trans_alpha[e]);
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(), "     PLTE[%d] = (%d,%d,%d)",
              (int)e, (int)bpp[e].ns, (int)bpp[e].csum, (int)bpp[e].options);
      }
    }
  } /* Only write the iCCP chunk if we are not writing the sRGB chunk. */
  if (ping_exclude_sRGB != MagickFalse ||
      (!png_get_valid(ping, temp, PNG_INFO_sRGB))) {
    if ((ping_exclude_tEXt == MagickFalse ||
         ping_exclude_zTXt == MagickFalse) &&
        (ping_exclude_iCCP == MagickFalse ||
         ping_exclude_zCCP == MagickFalse)) {
      ResetImageProfileIterator(s_addr);
      for (version_number = GetNextImageProfile(s_addr);
           version_number != (const char *)NULL;) {
        maxcount = GetImageProfile(s_addr, version_number);
        if (maxcount != (StringInfo *)NULL) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((LocaleCompare(version_number,
                                                             "ICC") == 0) ||
                                              (LocaleCompare(version_number,
                                                             "ICM") == 0)) {
            ping_have_iCCP = MagickTrue;
            if (ping_exclude_iCCP == MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(ping, temp, (png_charp)version_number, 0,
                           #if (PNG_LIBPNG_VER < 10500)(png_charp)
                               GetStringInfoDatum(maxcount),
                           #else(const png_byte *) GetStringInfoDatum(maxcount),
                           #endif(png_uint_32) GetStringInfoLength(maxcount));
            } else { /* Do not write hex-encoded ICC chunk */
              version_number = GetNextImageProfile(s_addr);
              continue;
            }
          }
#endif /* WRITE_iCCP */ if (LocaleCompare(version_number, "exif") ==
                                      0) { /* Do not write hex-encoded ICC
chunk; we will write it later as an eXIf chunk */
            version_number = GetNextImageProfile(s_addr);
            continue;
          }
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Setting up zTXt chunk with uuencoded %s profile",
              version_number);
          Magick_png_write_raw_profile(
              gb, ping, temp, (unsigned char *)version_number,
              (unsigned char *)version_number, GetStringInfoDatum(maxcount),
              (png_uint_32)GetStringInfoLength(maxcount));
        }
        version_number = GetNextImageProfile(s_addr);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((sym_count
                                                 ->have_write_global_srgb ==
                                             0) &&
                                            ping_have_iCCP != MagickTrue &&
                                            (ping_have_sRGB != MagickFalse ||
                                             png_get_valid(ping, temp,
                                                           PNG_INFO_sRGB))) {
    if (ping_exclude_sRGB == MagickFalse) { /*
Note image rendering intent.
*/
      if (attr != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(ping, temp,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             s_addr->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!sym_count->write_mng) || (!png_get_valid(ping, temp, PNG_INFO_sRGB)))
#endif {
      if (ping_exclude_gAMA == MagickFalse && ping_have_iCCP == MagickFalse &&
          ping_have_sRGB == MagickFalse &&
          (ping_exclude_sRGB == MagickFalse ||
           (s_addr->gamma < .45 || s_addr->gamma > .46))) {
        if ((sym_count->have_write_global_gama == 0) &&
            (s_addr->gamma != 0.0)) { /*
Note image gamma.
To do: check for cHRM+gAMA == sRGB, and write sRGB instead.
*/
          if (attr != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(ping, temp, s_addr->gamma);
        }
      }
      if (ping_exclude_cHRM == MagickFalse && ping_have_sRGB == MagickFalse) {
        if ((sym_count->have_write_global_chrm == 0) &&
            (s_addr->chromaticity.red_primary.output_len != 0.0)) { /*
Note image chromaticity.
Note: if cHRM+gAMA == sRGB write sRGB instead.
*/
          PrimaryInfo target, gp, rp, wp;
          wp = s_addr->chromaticity.white_point;
          rp = s_addr->chromaticity.red_primary;
          gp = s_addr->chromaticity.green_primary;
          target = s_addr->chromaticity.blue_primary;
          if (attr != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(ping, temp, wp.output_len, wp.rq_nvec, rp.output_len,
                       rp.rq_nvec, gp.output_len, gp.rq_nvec, target.output_len,
                       target.rq_nvec);
        }
      }
    }
  if (ping_exclude_bKGD == MagickFalse) {
    if (ping_have_bKGD != MagickFalse) {
      png_set_bKGD(ping, temp, &arg);
      if (attr != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background color = (%d,%d,%d)", (int)arg.ns,
                             (int)arg.csum, (int)arg.options);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      index = %d, gray=%d",
                             (int)arg.bytes_per_pixel, (int)arg.pin);
      }
    }
  }
  if (ping_exclude_pHYs == MagickFalse) {
    if (ping_have_pHYs != MagickFalse) {
      png_set_pHYs(ping, temp, ping_pHYs_x_resolution, ping_pHYs_y_resolution,
                   ping_pHYs_unit_type);
      if (attr != MagickFalse) {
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
    const char *copy;
    if (s_addr->taint == MagickFalse) {
      copy = GetImageOption(gb, "png:tIME");
      if (copy == (const char *)NULL)
        copy = GetImageProperty(s_addr, "png:tIME", opcode);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      copy = GetImageProperty(s_addr, "date:modify", opcode);
    }
    if (copy != (const char *)NULL)
      write_tIME_chunk(s_addr, ping, temp, copy, opcode);
  }
#endif if (sym_count->need_blob != MagickFalse) {
    if (OpenBlob(gb, s_addr, WriteBinaryBlobMode, opcode) == MagickFalse)
      png_error(ping, "WriteBlob Failed");
    z2 = MagickTrue;
  }
  png_write_info_before_PLTE(ping, temp);
  if (ping_have_tRNS != MagickFalse && tiff < 4) {
    if (attr != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d", ret);
    }
    if (tiff == 3)
      (void)png_set_tRNS(ping, temp, ping_trans_alpha, ret, NULL);
    else {
      (void)png_set_tRNS(ping, temp, NULL, 0, &sample_size);
      if (attr != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "     tRNS color   =(%d,%d,%d)",
                             (int)sample_size.ns, (int)sample_size.csum,
                             (int)sample_size.options);
      }
    }
  } /* write any png-chunk-b profiles */
  (void)Magick_png_write_chunk_from_profile(s_addr, "PNG-chunk-b", attr);
  png_write_info(ping, temp); /* write any PNG-chunk-m profiles */
  (void)Magick_png_write_chunk_from_profile(s_addr, "PNG-chunk-m", attr);
  ping_wrote_caNv = MagickFalse; /* write caNv chunk */
  if (ping_exclude_caNv == MagickFalse) {
    if ((s_addr->page.properties != 0 &&
         s_addr->page.properties != s_addr->columns) ||
        (s_addr->page.shift != 0 && s_addr->page.shift != s_addr->rows) ||
        s_addr->page.output_len != 0 || s_addr->page.rq_nvec != 0) {
      unsigned char duration[20];
      (void)WriteBlobMSBULong(s_addr, 16L); /* data length=8 */
      PNGType(duration, mng_caNv);
      LogPNGChunk(attr, mng_caNv, 16L);
      PNGLong(duration + 4, (png_uint_32)s_addr->page.properties);
      PNGLong(duration + 8, (png_uint_32)s_addr->page.shift);
      PNGsLong(duration + 12, (png_int_32)s_addr->page.output_len);
      PNGsLong(duration + 16, (png_int_32)s_addr->page.rq_nvec);
      (void)WriteBlob(s_addr, 20, duration);
      (void)WriteBlobMSBULong(s_addr, crc32(0, duration, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (ping_exclude_oFFs == MagickFalse &&
                                      ping_wrote_caNv == MagickFalse) {
    if (s_addr->page.output_len || s_addr->page.rq_nvec) {
      png_set_oFFs(ping, temp, (png_int_32)s_addr->page.output_len,
                   (png_int_32)s_addr->page.rq_nvec, 0);
      if (attr != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)s_addr->page.output_len, (int)s_addr->page.rq_nvec);
    }
  }
#endif /* write vpAg chunk (deprecated, replaced by caNv) */
      if (ping_exclude_vpAg == MagickFalse && ping_wrote_caNv == MagickFalse) {
    if ((s_addr->page.properties != 0 &&
         s_addr->page.properties != s_addr->columns) ||
        (s_addr->page.shift != 0 && s_addr->page.shift != s_addr->rows)) {
      unsigned char duration[14];
      (void)WriteBlobMSBULong(s_addr, 9L); /* data length=8 */
      PNGType(duration, mng_vpAg);
      LogPNGChunk(attr, mng_vpAg, 9L);
      PNGLong(duration + 4, (png_uint_32)s_addr->page.properties);
      PNGLong(duration + 8, (png_uint_32)s_addr->page.shift);
      duration[12] = 0; /* unit = pixels */
      (void)WriteBlob(s_addr, 13, duration);
      (void)WriteBlobMSBULong(s_addr, crc32(0, duration, 13));
    }
  }
#if (PNG_LIBPNG_VER ==
       10206) /* avoid libpng-1.2.6 bug by setting PNG_HAVE_IDAT flag */
      #define PNG_HAVE_IDAT 0x04 ping->mode |= PNG_HAVE_IDAT;
#undef PNG_HAVE_IDAT #endif png_set_packing(ping); /*
Allocate memory.
*/
  oldval = s_addr->columns;
  if (length > 8)
    oldval *= 2;
  switch (tiff) {
  case PNG_COLOR_TYPE_RGB:
    oldval *= 3;
    break;
  case PNG_COLOR_TYPE_GRAY_ALPHA:
    oldval *= 2;
    break;
  case PNG_COLOR_TYPE_RGBA:
    oldval *= 4;
    break;
  default:
    break;
  }
  if (attr != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Allocating %.20g bytes of memory for pixels",
                         (double)oldval);
  }
  prefix = AcquireVirtualMemory(oldval, sizeof(*dst));
  if (prefix == (MemoryInfo *)NULL)
    png_error(ping, "Allocation of memory for pixels failed");
  dst = (unsigned char *)GetVirtualMemoryBlob(prefix); /*
Initialize image scanlines.
*/
  passwd = AcquireQuantumInfo(gb, s_addr);
  if (passwd == (QuantumInfo *)NULL)
    png_error(ping, "Memory allocation for quantum_info failed");
  passwd->format = UndefinedQuantumFormat;
  SetQuantumDepth(s_addr, passwd, length);
  (void)SetQuantumEndian(s_addr, passwd, MSBEndian);
  rows = png_set_interlace_handling(ping);
  if ((!sym_count->write_png8 && !sym_count->write_png24 &&
       !sym_count->write_png48 && !sym_count->write_png64 &&
       !sym_count->write_png32) &&
      (sym_count->IsPalette || (gb->type == BilevelType)) &&
      substrs == MagickFalse &&
      xid == MagickFalse) { /* Palette, Bilevel, or Opaque Monochrome */
    register const Quantum *plane;
    SetQuantumDepth(s_addr, passwd, 8);
    for (p = 0; p < rows; p++) { /*
Convert PseudoClass image to a PNG monochrome image.
*/
      for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
        if (attr != MagickFalse && rq_nvec == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (0)");
        plane =
            GetVirtualPixels(s_addr, 0, rq_nvec, s_addr->columns, 1, opcode);
        if (plane == (const Quantum *)NULL)
          break;
        if (sym_count->IsPalette) {
          (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                    GrayQuantum, dst, opcode);
          if (sym_count->write_png_colortype - 1 == PNG_COLOR_TYPE_PALETTE &&
              sym_count->write_png_depth &&
              sym_count->write_png_depth !=
                  parameters) { /* Undo pixel scaling */
            for (e = 0; e < (ssize_t)s_addr->columns; e++)
              *(dst + e) = (unsigned char)(*(dst + e) >> (8 - parameters));
          }
        } else {
          (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                    RedQuantum, dst, opcode);
        }
        if (sym_count->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE)
          for (e = 0; e < (ssize_t)s_addr->columns; e++)
            *(dst + e) = (unsigned char)((*(dst + e) > 127) ? 255 : 0);
        if (attr != MagickFalse && rq_nvec == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (1)");
        png_write_row(ping, dst);
        top = SetImageProgress(s_addr, SaveImageTag,
                               (MagickOffsetType)(p * s_addr->rows + rq_nvec),
                               rows * s_addr->rows);
        if (top == MagickFalse)
          break;
      }
    }
  } else /* Not Palette, Bilevel, or Opaque Monochrome */ {
    if ((!sym_count->write_png8 && !sym_count->write_png24 &&
         !sym_count->write_png48 && !sym_count->write_png64 &&
         !sym_count->write_png32) &&
        (substrs != MagickFalse || (offset >= MAGICKCORE_QUANTUM_DEPTH)) &&
        (sym_count->IsPalette) && planes == MagickFalse) {
      register const Quantum *plane;
      for (p = 0; p < rows; p++) {
        for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
          plane =
              GetVirtualPixels(s_addr, 0, rq_nvec, s_addr->columns, 1, opcode);
          if (plane == (const Quantum *)NULL)
            break;
          if (tiff == PNG_COLOR_TYPE_GRAY) {
            if (sym_count->IsPalette)
              (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                        GrayQuantum, dst, opcode);
            else
              (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                        RedQuantum, dst, opcode);
            if (attr != MagickFalse && rq_nvec == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY PNG pixels (2)");
          } else /* PNG_COLOR_TYPE_GRAY_ALPHA */ {
            if (attr != MagickFalse && rq_nvec == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY_ALPHA PNG pixels (2)");
            (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                      GrayAlphaQuantum, dst, opcode);
          }
          if (attr != MagickFalse && rq_nvec == 0)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Writing row of pixels (2)");
          png_write_row(ping, dst);
          top = SetImageProgress(s_addr, SaveImageTag,
                                 (MagickOffsetType)(p * s_addr->rows + rq_nvec),
                                 rows * s_addr->rows);
          if (top == MagickFalse)
            break;
        }
      }
    } else {
      register const Quantum *plane;
      for (p = 0; p < rows; p++) {
        if ((length > 8) || sym_count->write_png24 || sym_count->write_png32 ||
            sym_count->write_png48 || sym_count->write_png64 ||
            (!sym_count->write_png8 && !sym_count->IsPalette)) {
          for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
            plane = GetVirtualPixels(s_addr, 0, rq_nvec, s_addr->columns, 1,
                                     opcode);
            if (plane == (const Quantum *)NULL)
              break;
            if (tiff == PNG_COLOR_TYPE_GRAY) {
              if (s_addr->storage_class == DirectClass)
                (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                          RedQuantum, dst, opcode);
              else
                (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                          GrayQuantum, dst, opcode);
            } else if (tiff == PNG_COLOR_TYPE_GRAY_ALPHA) {
              (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                        GrayAlphaQuantum, dst, opcode);
              if (attr != MagickFalse && rq_nvec == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Writing GRAY_ALPHA PNG pixels (3)");
            } else if (substrs != MagickFalse)
              (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                        RGBAQuantum, dst, opcode);
            else
              (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                        RGBQuantum, dst, opcode);
            if (attr != MagickFalse && rq_nvec == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing row of pixels (3)");
            png_write_row(ping, dst);
            top =
                SetImageProgress(s_addr, SaveImageTag,
                                 (MagickOffsetType)(p * s_addr->rows + rq_nvec),
                                 rows * s_addr->rows);
            if (top == MagickFalse)
              break;
          }
        } else /* not ((image_depth > 8) ||
mng_info->write_png24 || mng_info->write_png32 ||
mng_info->write_png48 || mng_info->write_png64 ||
(!mng_info->write_png8 && !mng_info->IsPalette))
*/ {
          if ((tiff != PNG_COLOR_TYPE_GRAY) &&
              (tiff != PNG_COLOR_TYPE_GRAY_ALPHA)) {
            if (attr != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  pass %d, Image Is not GRAY or GRAY_ALPHA",
                                   p);
            SetQuantumDepth(s_addr, passwd, 8);
            length = 8;
          }
          for (rq_nvec = 0; rq_nvec < (ssize_t)s_addr->rows; rq_nvec++) {
            if (attr != MagickFalse && rq_nvec == 0)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA", p);
            plane = GetVirtualPixels(s_addr, 0, rq_nvec, s_addr->columns, 1,
                                     opcode);
            if (plane == (const Quantum *)NULL)
              break;
            if (tiff == PNG_COLOR_TYPE_GRAY) {
              SetQuantumDepth(s_addr, passwd, s_addr->depth);
              (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                        GrayQuantum, dst, opcode);
            } else if (tiff == PNG_COLOR_TYPE_GRAY_ALPHA) {
              if (attr != MagickFalse && rq_nvec == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing GRAY_ALPHA PNG pixels (4)");
              (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                        GrayAlphaQuantum, dst, opcode);
            } else {
              (void)ExportQuantumPixels(s_addr, (CacheView *)NULL, passwd,
                                        IndexQuantum, dst, opcode);
              if (attr != MagickFalse && rq_nvec <= 2) {
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing row of non-gray pixels (4)");
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",
                                     (int)dst[0], (int)dst[1]);
              }
            }
            png_write_row(ping, dst);
            top =
                SetImageProgress(s_addr, SaveImageTag,
                                 (MagickOffsetType)(p * s_addr->rows + rq_nvec),
                                 rows * s_addr->rows);
            if (top == MagickFalse)
              break;
          }
        }
      }
    }
  }
  if (passwd != (QuantumInfo *)NULL)
    passwd = DestroyQuantumInfo(passwd);
  if (attr != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Wrote PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",
                         (double)ping_width);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",
                         (double)diff);
    if (sym_count->write_png_depth) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:bit-depth: %d",
                           sym_count->write_png_depth);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG bit-depth written: %d", offset);
    if (sym_count->write_png_colortype) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:color-type: %d",
                           sym_count->write_png_colortype - 1);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color-type written: %d", tiff);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG Interlace method: %d", rsp);
  } /*
Generate text chunks after IDAT.
*/
  if (ping_exclude_tEXt == MagickFalse || ping_exclude_zTXt == MagickFalse) {
    ResetImagePropertyIterator(s_addr);
    property = GetNextImageProperty(s_addr);
    while (property != (const char *)NULL) {
      png_textp text;
      endian = GetImageProperty(
          s_addr, property,
          opcode); /* Don't write any "png:" or "jpeg:" properties; those are
                    * just for "identify" or for passing through to another JPEG
                    */
      if ((LocaleNCompare(property, "png:", 4) != 0 &&
           LocaleNCompare(property, "jpeg:", 5) != 0) &&
          /* Suppress density and units if we wrote a pHYs chunk */
          (ping_exclude_pHYs != MagickFalse ||
           LocaleCompare(property, "density") != 0 ||
           LocaleCompare(property, "units") != 0) &&
          /* Suppress the IM-generated Date:create and Date:modify */
          (ping_exclude_date == MagickFalse ||
           LocaleNCompare(property, "Date:", 5) != 0)) {
        if (endian != (const char *)NULL) {
#if PNG_LIBPNG_VER >= 10400 text =
              (png_textp)png_malloc(ping, (png_alloc_size_t)sizeof(png_text));
#else text =
              (png_textp)png_malloc(ping, (png_size_t)sizeof(png_text));
#endif text[0].unknown1 = (char *)property;
          text[0].text = (char *)endian;
          text[0].to = strlen(endian);
          if (ping_exclude_tEXt != MagickFalse)
            text[0].j = PNG_TEXT_COMPRESSION_zTXt;
          else if (ping_exclude_zTXt != MagickFalse)
            text[0].j = PNG_TEXT_COMPRESSION_NONE;
          else {
            text[0].j =
                gb->j == NoCompression ||
                        (gb->j == UndefinedCompression && text[0].to < 128)
                    ? PNG_TEXT_COMPRESSION_NONE
                    : PNG_TEXT_COMPRESSION_zTXt;
          }
          if (attr != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up text chunk");
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    keyword: '%s'", text[0].unknown1);
          }
          png_set_text(ping, temp, text, 1);
          png_free(ping, text);
        }
      }
      property = GetNextImageProperty(s_addr);
    }
  } /* write any PNG-chunk-e profiles */
  (void)Magick_png_write_chunk_from_profile(s_addr, "PNG-chunk-e",
                                            attr); /* write exIf profile */
  if (ping_have_eXIf != MagickFalse && ping_exclude_eXIf == MagickFalse) {
    char *version_number;
    ResetImageProfileIterator(s_addr);
    for (version_number = GetNextImageProfile(s_addr);
         version_number != (const char *)NULL;) {
      if (LocaleCompare(version_number, "exif") == 0) {
        const StringInfo *maxcount;
        maxcount = GetImageProfile(s_addr, version_number);
        if (maxcount != (StringInfo *)NULL) {
          png_uint_32 rm;
          unsigned char duration[4], *aux;
          StringInfo *ping_profile;
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Have eXIf profile");
          ping_profile = CloneStringInfo(maxcount);
          aux = GetStringInfoDatum(ping_profile),
          rm = (png_uint_32)GetStringInfoLength(ping_profile);
          PNGType(duration, mng_eXIf);
          if (rm < 7) {
            ping_profile = DestroyStringInfo(ping_profile);
            break; /* otherwise crashes */
          }        /* skip the "Exif\0\0" JFIF Exif Header ID */
          rm -= 6;
          LogPNGChunk(attr, duration, rm);
          (void)WriteBlobMSBULong(s_addr, rm);
          (void)WriteBlob(s_addr, 4, duration);
          (void)WriteBlob(s_addr, rm, aux + 6);
          (void)WriteBlobMSBULong(
              s_addr, crc32(crc32(0, duration, 4), aux + 6, (uInt)rm));
          ping_profile = DestroyStringInfo(ping_profile);
          break;
        }
      }
      version_number = GetNextImageProfile(s_addr);
    }
  }
  if (attr != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG end info");
  png_write_end(ping, temp);
  if (sym_count->need_fram && (int)s_addr->dispose == BackgroundDispose) {
    if (sym_count->page.output_len || sym_count->page.rq_nvec ||
        (ping_width != sym_count->page.properties) ||
        (diff != sym_count->page.shift)) {
      unsigned char duration[32];           /*
Write FRAM 4 with clipping boundaries followed by FRAM 1.
*/
      (void)WriteBlobMSBULong(s_addr, 27L); /* data length=27 */
      PNGType(duration, mng_FRAM);
      LogPNGChunk(attr, mng_FRAM, 27L);
      duration[4] = 4;
      duration[5] = 0; /* frame name separator (no name) */
      duration[6] = 1; /* flag for changing delay, for next frame only */
      duration[7] = 0; /* flag for changing frame timeout */
      duration[8] = 1; /* flag for changing frame clipping for next frame */
      duration[9] = 0; /* flag for changing frame sync_id */
      PNGLong(duration + 10, (png_uint_32)(0L)); /* temporary 0 delay */
      duration[14] = 0; /* clipping boundaries delta type */
      PNGLong(duration + 15,
              (png_uint_32)(sym_count->page.output_len)); /* left cb */
      PNGLong(duration + 19,
              (png_uint_32)(sym_count->page.output_len + ping_width));
      PNGLong(duration + 23,
              (png_uint_32)(sym_count->page.rq_nvec)); /* top cb */
      PNGLong(duration + 27, (png_uint_32)(sym_count->page.rq_nvec + diff));
      (void)WriteBlob(s_addr, 31, duration);
      (void)WriteBlobMSBULong(s_addr, crc32(0, duration, 31));
      sym_count->old_framing_mode = 4;
      sym_count->framing_mode = 1;
    } else
      sym_count->framing_mode = 3;
  }
  if (sym_count->write_mng && !sym_count->need_fram &&
      ((int)s_addr->dispose == 3))
    png_error(ping, "Cannot convert GIF with disposal method 3 to MNG-LC"); /*
Free PNG resources.
*/
  png_destroy_write_struct(&ping, &temp);
  prefix = RelinquishVirtualMemory(prefix);
  if (z2 != MagickFalse)
    (void)CloseBlob(s_addr);
  gb = DestroyImageInfo(gb);
  s_addr = DestroyImage(s_addr); /* Store bit depth actually written */
  s_len[0] = (char)offset;
  s_len[1] = '\0';
  (void)SetImageProperty(IMimage, "png:bit-depth-written", s_len, opcode);
  if (attr != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif /* }  for navigation to beginning of SETJMP-protected block. Revert to
          *    Throwing an Exception when an error occurs.
          */
      return (MagickTrue); /*  End write one PNG image */
}