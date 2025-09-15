static MagickBooleanType WriteOnePNGImage(MngInfo *number_pixels,
                                          const ImageInfo *IMimage_info,
                                          Image *IMimage,
                                          ExceptionInfo *maxval) {
  char rqst[32], libpng_runv[32], logging[32], pp[32], zip[32];
  Image *sv;
  ImageInfo *image_info;
  char s[2];
  const char *name, *property, *s;
  const StringInfo *profile;
  int num_passes, size_t, ping_wrote_caNv;
  png_byte prcvind[256];
  png_color palette[257];
  png_color_16 swap, nb;
  png_info *ping_info;
  png_struct *ping;
  png_uint_32 ping_height, si;
  ssize_t y;
  MagickBooleanType image_matte, logging, debug, ping_have_blob,
      ping_have_cheap_transparency, next_image, ping_have_non_bw,
      ping_have_PLTE, ping_have_bKGD, ping_have_eXIf, ping_have_iCCP,
      ping_have_pHYs, ping_have_sRGB, ping_have_tRNS, ping_exclude_bKGD,
      ping_exclude_cHRM, sdb_verdef, /* ping_exclude_EXIF, */ ping_exclude_eXIf,
      ping_exclude_gAMA, ping_exclude_iCCP,
      /* ping_exclude_iTXt, */ ping_exclude_oFFs, ping_exclude_pHYs,
      ping_exclude_sRGB, ping_exclude_tEXt, ping_exclude_tIME,
      /* ping_exclude_tRNS, */ ping_exclude_vpAg, ping_exclude_caNv,
      ping_exclude_zCCP, /* hex-encoded iCCP */ ping_exclude_zTXt,
      ping_preserve_colormap, ping_preserve_iCCP, need, status, tmp,
      magick_restrict, mm;
  MemoryInfo *volatile hdr;
  QuantumInfo *nb_sections;
  PNGErrorInfo resp_buftype;
  register ssize_t i, x;
  unsigned char *ping_pixels;
  volatile int dummy, result, endp, ping_interlace_method,
      ping_compression_method, uint32_t, t;
  volatile size_t f, p_manager;
  size_t quality, tile_width, save_image_depth;
  int errno, number_colors, number_opaque, buf_len, number_transparent,
      ping_pHYs_unit_type;
  png_uint_32 ping_pHYs_x_resolution, ping_pHYs_y_resolution;
  logging = LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Enter WriteOnePNGImage()");
  sv = CloneImage(IMimage, 0, 0, MagickFalse, maxval);
  if (sv == (Image *)NULL)
    return (MagickFalse);
  image_info = (ImageInfo *)CloneImageInfo(IMimage_info);
  if (image_info == (ImageInfo *)NULL)
    ThrowWriterException(
        ResourceLimitError,
        "MemoryAllocationFailed"); /* Define these outside of the following "if
                                    * logging()" block so they will show in
                                    * debuggers.
                                    */
  *rqst = '\0';
  (void)ConcatenateMagickString(rqst, MagickLibVersionText, MagickPathExtent);
  (void)ConcatenateMagickString(rqst, MagickLibAddendum, MagickPathExtent);
  *logging = '\0';
  (void)ConcatenateMagickString(logging, PNG_LIBPNG_VER_STRING, 32);
  *libpng_runv = '\0';
  (void)ConcatenateMagickString(libpng_runv, png_get_libpng_ver(NULL), 32);
  *zip = '\0';
  (void)ConcatenateMagickString(zip, ZLIB_VERSION, 32);
  *pp = '\0';
  (void)ConcatenateMagickString(pp, zlib_version, 32);
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    IM version     = %s", rqst);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Libpng version = %s", logging);
    if (LocaleCompare(logging, libpng_runv) != 0) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", libpng_runv);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Zlib version   = %s", zip);
    if (LocaleCompare(zip, pp) != 0) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      running with   %s", pp);
    }
  } /* Initialize some stuff */
  result = 0, endp = 0, ping_interlace_method = 0, ping_compression_method = 0,
  uint32_t = 0, t = 0;
  swap.mr = 0;
  swap.green = 0;
  swap.tag = 0;
  swap.gray = 0;
  swap.index = 0;
  nb.mr = 0;
  nb.green = 0;
  nb.tag = 0;
  nb.gray = 0;
  ping_pHYs_unit_type = 0;
  ping_pHYs_x_resolution = 0;
  ping_pHYs_y_resolution = 0;
  ping_have_blob = MagickFalse;
  ping_have_cheap_transparency = MagickFalse;
  next_image = MagickTrue;
  ping_have_non_bw = MagickTrue;
  ping_have_PLTE = MagickFalse;
  ping_have_bKGD = MagickFalse;
  ping_have_eXIf = MagickTrue;
  ping_have_iCCP = MagickFalse;
  ping_have_pHYs = MagickFalse;
  ping_have_sRGB = MagickFalse;
  ping_have_tRNS = MagickFalse;
  ping_exclude_bKGD = number_pixels->ping_exclude_bKGD;
  ping_exclude_caNv = number_pixels->ping_exclude_caNv;
  ping_exclude_cHRM = number_pixels->ping_exclude_cHRM;
  sdb_verdef = number_pixels->sdb_verdef;
  ping_exclude_eXIf = number_pixels->ping_exclude_eXIf;
  ping_exclude_gAMA = number_pixels->ping_exclude_gAMA;
  ping_exclude_iCCP = number_pixels->ping_exclude_iCCP; /* ping_exclude_iTXt=mng_info->ping_exclude_iTXt;
                                                         */
  ping_exclude_oFFs = number_pixels->ping_exclude_oFFs;
  ping_exclude_pHYs = number_pixels->ping_exclude_pHYs;
  ping_exclude_sRGB = number_pixels->ping_exclude_sRGB;
  ping_exclude_tEXt = number_pixels->ping_exclude_tEXt;
  ping_exclude_tIME = number_pixels->ping_exclude_tIME; /* ping_exclude_tRNS=mng_info->ping_exclude_tRNS;
                                                         */
  ping_exclude_vpAg = number_pixels->ping_exclude_vpAg;
  ping_exclude_zCCP =
      number_pixels->ping_exclude_zCCP; /* hex-encoded iCCP in zTXt */
  ping_exclude_zTXt = number_pixels->ping_exclude_zTXt;
  ping_preserve_colormap = number_pixels->ping_preserve_colormap;
  ping_preserve_iCCP = number_pixels->ping_preserve_iCCP;
  need = MagickFalse; /* Recognize the ICC sRGB profile and convert it to the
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
    char *name;
    const StringInfo *profile;
    ResetImageProfileIterator(sv);
    for (name = GetNextImageProfile(sv); name != (const char *)NULL;) {
      profile = GetImageProfile(sv, name);
      if (profile != (StringInfo *)NULL) {
        if ((LocaleCompare(name, "ICC") == 0) ||
            (LocaleCompare(name, "ICM") == 0)) {
          int entry, pixel_value = 0;
          png_uint_32 length, profile_crc = 0;
          unsigned char *e;
          length = (png_uint_32)GetStringInfoLength(profile);
          for (entry = 0; sRGB_info[entry].output > 0; entry++) {
            if (length == sRGB_info[entry].output) {
              if (pixel_value == 0) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Got a %lu-byte ICC profile (potentially sRGB)",
                    (unsigned long)length);
                e = GetStringInfoDatum(profile);
                profile_crc = crc32(0, e, length);
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "      with crc=%8x",
                                     (unsigned int)profile_crc);
                pixel_value++;
              }
              if (profile_crc == sRGB_info[entry].num) {
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "      It is sRGB with rendering intent = %s",
                    Magick_RenderingIntentString_from_PNG_RenderingIntent(
                        sRGB_info[entry].intent));
                if (sv->rendering_intent == UndefinedIntent) {
                  sv->rendering_intent =
                      Magick_RenderingIntent_from_PNG_RenderingIntent(
                          sRGB_info[entry].intent);
                }
                ping_exclude_iCCP = MagickTrue;
                ping_exclude_zCCP = MagickTrue;
                ping_have_sRGB = MagickTrue;
                break;
              }
            }
          }
          if (sRGB_info[entry].output == 0)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "    Got %lu-byte ICC profile not recognized as sRGB",
                (unsigned long)length);
        }
      }
      name = GetNextImageProfile(sv);
    }
  }
  number_opaque = 0;
  buf_len = 0;
  number_transparent = 0;
  if (logging != MagickFalse) {
    if (sv->storage_class == UndefinedClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=UndefinedClass");
    if (sv->storage_class == DirectClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=DirectClass");
    if (sv->storage_class == PseudoClass)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    image->storage_class=PseudoClass");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         sv->taint ? "    image->taint=MagickTrue"
                                   : "    image->taint=MagickFalse");
  }
  if (sv->storage_class == PseudoClass &&
      (number_pixels->write_png8 || number_pixels->write_png24 ||
       number_pixels->write_png32 || number_pixels->write_png48 ||
       number_pixels->write_png64 ||
       (number_pixels->write_png_colortype != 1 &&
        number_pixels->write_png_colortype != 5))) {
    (void)SyncImage(sv, maxval);
    sv->storage_class = DirectClass;
  }
  if (ping_preserve_colormap == MagickFalse) {
    if (sv->storage_class != PseudoClass &&
        sv->sock !=
            NULL) { /* Free the bogus colormap; it can cause trouble later */
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Freeing bogus colormap");
      (void)RelinquishMagickMemory(sv->sock);
      sv->sock = NULL;
    }
  }
  if (IssRGBCompatibleColorspace(sv->colorspace) == MagickFalse)
    (void)TransformImageColorspace(sv, sRGBColorspace, maxval); /*
Sometimes we get PseudoClass images whose RGB values don't match
the colors in the colormap.  This code syncs the RGB values.
*/
  if (sv->depth <= 8 && sv->taint && sv->storage_class == PseudoClass)
    (void)SyncImage(sv, maxval);
#if (MAGICKCORE_QUANTUM_DEPTH == 8) if (sv->depth > 8) {
    if (logging != MagickFalse)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(),
          "    Reducing PNG bit depth to 8 since this is a Q8 build.");
    sv->depth = 8;
  }
#endif /* Respect the -depth option */ if (sv->depth < 4) {
    register Quantum *r;
    if (sv->depth > 2) { /* Scale to 4-bit */
      LBR04PacketRGBO(sv->background_color);
      for (y = 0; y < (ssize_t)sv->rows; y++) {
        r = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
        if (r == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)sv->columns; x++) {
          LBR04PixelRGBA(r);
          r += GetPixelChannels(sv);
        }
        if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
          break;
      }
      if (sv->storage_class == PseudoClass && sv->sock != NULL) {
        for (i = 0; i < (ssize_t)sv->colors; i++) {
          LBR04PacketRGBO(sv->sock[i]);
        }
      }
    } else if (sv->depth > 1) { /* Scale to 2-bit */
      LBR02PacketRGBO(sv->background_color);
      for (y = 0; y < (ssize_t)sv->rows; y++) {
        r = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
        if (r == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)sv->columns; x++) {
          LBR02PixelRGBA(r);
          r += GetPixelChannels(sv);
        }
        if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
          break;
      }
      if (sv->storage_class == PseudoClass && sv->sock != NULL) {
        for (i = 0; i < (ssize_t)sv->colors; i++) {
          LBR02PacketRGBO(sv->sock[i]);
        }
      }
    } else { /* Scale to 1-bit */
      LBR01PacketRGBO(sv->background_color);
      for (y = 0; y < (ssize_t)sv->rows; y++) {
        r = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
        if (r == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)sv->columns; x++) {
          LBR01PixelRGBA(r);
          r += GetPixelChannels(sv);
        }
        if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
          break;
      }
      if (sv->storage_class == PseudoClass && sv->sock != NULL) {
        for (i = 0; i < (ssize_t)sv->colors; i++) {
          LBR01PacketRGBO(sv->sock[i]);
        }
      }
    }
  } /* To do: set to next higher multiple of 8 */
  if (sv->depth < 8)
    sv->depth = 8;
#if (MAGICKCORE_QUANTUM_DEPTH > 16) /* PNG does not handle depths greater than
                                       * 16 so reduce it even if lossy
                                       */
      if (sv->depth > 8) sv->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH >
              8) if (sv->depth > 8) { /* To do: fill low byte properly */
    sv->depth = 16;
  }
  if (sv->depth == 16 && number_pixels->write_png_depth != 16)
    if (number_pixels->write_png8 ||
        LosslessReduceDepthOK(sv, maxval) != MagickFalse)
      sv->depth = 8;
#endif dummy = (int)sv->colors;
  number_opaque = (int)sv->colors;
  number_transparent = 0;
  buf_len = 0;
  if (number_pixels->write_png_colortype &&
      (number_pixels->write_png_colortype > 4 ||
       (number_pixels->write_png_depth >= 8 &&
        number_pixels->write_png_colortype < 4 &&
        sv->alpha_trait ==
            UndefinedPixelTrait))) { /* Avoid the expensive BUILD_PALETTE
                                      * operation if we're sure that we are not
                                      * going to need the result.
                                      */
    if (number_pixels->write_png_colortype == 1 ||
        number_pixels->write_png_colortype == 5)
      next_image = MagickFalse;
    if (sv->alpha_trait != UndefinedPixelTrait) {
      number_transparent = 2;
      buf_len = 1;
    }
  }
  if (number_pixels->write_png_colortype <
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
    tmp = MagickFalse;
    magick_restrict = MagickFalse;
    mm = MagickFalse;
    for (errno = 0; errno < 6;
         errno++) { /*
                     * Sometimes we get DirectClass images that have 256 colors
                     * or fewer. This code will build a colormap.
                     *
                     * Also, sometimes we get PseudoClass images with an
                     * out-of-date colormap.  This code will replace the
                     * colormap with a new one. Sometimes we get PseudoClass
                     * images that have more than 256 colors. This code will
                     * delete the colormap and change the image to DirectClass.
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
      int max_value;
      PixelInfo prchind[260], semitransparent[260], n[260];
      register const Quantum *s;
      register Quantum *q, *r;
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Enter BUILD_PALETTE:");
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->columns=%.20g", (double)sv->columns);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->rows=%.20g", (double)sv->rows);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->alpha_trait=%.20g",
                             (double)sv->alpha_trait);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->depth=%.20g", (double)sv->depth);
        if (sv->storage_class == PseudoClass && sv->sock != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Original colormap:");
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        i    (red,green,blue,alpha)");
          for (i = 0; i < 256; i++) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "        %d    (%d,%d,%d,%d)", (int)i,
                                 (int)sv->sock[i].mr, (int)sv->sock[i].green,
                                 (int)sv->sock[i].tag, (int)sv->sock[i].id);
          }
          for (i = sv->colors - 10; i < (ssize_t)sv->colors; i++) {
            if (i > 255) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "        %d    (%d,%d,%d,%d)", (int)i,
                                   (int)sv->sock[i].mr, (int)sv->sock[i].green,
                                   (int)sv->sock[i].tag, (int)sv->sock[i].id);
            }
          }
        }
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)sv->colors);
        if (sv->colors == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "        (zero means unknown)");
        if (ping_preserve_colormap == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Regenerate the colormap");
      }
      dummy = 0;
      number_opaque = 0;
      buf_len = 0;
      number_transparent = 0;
      for (y = 0; y < (ssize_t)sv->rows; y++) {
        q = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
        if (q == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)sv->columns; x++) {
          if (sv->alpha_trait == UndefinedPixelTrait ||
              GetPixelAlpha(sv, q) == OpaqueAlpha) {
            if (number_opaque < 259) {
              if (number_opaque == 0) {
                GetPixelInfoPixel(sv, q, prchind);
                prchind[0].id = OpaqueAlpha;
                number_opaque = 1;
              }
              for (i = 0; i < (ssize_t)number_opaque; i++) {
                if (Magick_png_color_equal(sv, q, prchind + i))
                  break;
              }
              if (i == (ssize_t)number_opaque && number_opaque < 259) {
                number_opaque++;
                GetPixelInfoPixel(sv, q, prchind + i);
                prchind[i].id = OpaqueAlpha;
              }
            }
          } else if (GetPixelAlpha(sv, q) == TransparentAlpha) {
            if (number_transparent < 259) {
              if (number_transparent == 0) {
                GetPixelInfoPixel(sv, q, n);
                nb.mr = (unsigned short)GetPixelRed(sv, q);
                nb.green = (unsigned short)GetPixelGreen(sv, q);
                nb.tag = (unsigned short)GetPixelBlue(sv, q);
                nb.gray = (unsigned short)GetPixelGray(sv, q);
                number_transparent = 1;
              }
              for (i = 0; i < (ssize_t)number_transparent; i++) {
                if (Magick_png_color_equal(sv, q, n + i))
                  break;
              }
              if (i == (ssize_t)number_transparent &&
                  number_transparent < 259) {
                number_transparent++;
                GetPixelInfoPixel(sv, q, n + i);
              }
            }
          } else {
            if (buf_len < 259) {
              if (buf_len == 0) {
                GetPixelInfoPixel(sv, q, semitransparent);
                buf_len = 1;
              }
              for (i = 0; i < (ssize_t)buf_len; i++) {
                if (Magick_png_color_equal(sv, q, semitransparent + i) &&
                    GetPixelAlpha(sv, q) == semitransparent[i].id)
                  break;
              }
              if (i == (ssize_t)buf_len && buf_len < 259) {
                buf_len++;
                GetPixelInfoPixel(sv, q, semitransparent + i);
              }
            }
          }
          q += GetPixelChannels(sv);
        }
      }
      if (number_pixels->write_png8 == MagickFalse &&
          ping_exclude_bKGD ==
              MagickFalse) { /* Add the background color to the palette, if it
                              * isn't already there.
                              */
        if (logging != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      Check colormap for background (%d,%d,%d)",
                               (int)sv->background_color.mr,
                               (int)sv->background_color.green,
                               (int)sv->background_color.tag);
        }
        for (i = 0; i < number_opaque; i++) {
          if (prchind[i].mr == sv->background_color.mr &&
              prchind[i].green == sv->background_color.green &&
              prchind[i].tag == sv->background_color.tag)
            break;
        }
        if (number_opaque < 259 && i == number_opaque) {
          prchind[i] = sv->background_color;
          swap.index = i;
          number_opaque++;
          if (logging != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      background_color index is %d", (int)i);
          }
        } else if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      No room in the colormap to add background color");
      }
      dummy = number_opaque + number_transparent + buf_len;
      if (logging != MagickFalse) {
        if (dummy > 256)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has more than 256 colors");
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      image has %d colors", dummy);
      }
      if (ping_preserve_colormap != MagickFalse)
        break;
      if (number_pixels->write_png_colortype !=
          7) /* We won't need this info */ {
        next_image = MagickFalse;
        ping_have_non_bw = MagickFalse;
        if (IssRGBCompatibleColorspace(sv->colorspace) == MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "incompatible colorspace");
          next_image = MagickTrue;
          ping_have_non_bw = MagickTrue;
        }
        if (dummy > 256) {
          for (y = 0; y < (ssize_t)sv->rows; y++) {
            q = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
            if (q == (Quantum *)NULL)
              break;
            s = q;
            for (x = 0; x < (ssize_t)sv->columns; x++) {
              if (GetPixelRed(sv, s) != GetPixelGreen(sv, s) ||
                  GetPixelRed(sv, s) != GetPixelBlue(sv, s)) {
                next_image = MagickTrue;
                ping_have_non_bw = MagickTrue;
                break;
              }
              s += GetPixelChannels(sv);
            }
            if (next_image != MagickFalse)
              break; /* Worst case is black-and-white; we are looking at every
                      * pixel twice.
                      */
            if (ping_have_non_bw == MagickFalse) {
              s = q;
              for (x = 0; x < (ssize_t)sv->columns; x++) {
                if (GetPixelRed(sv, s) != 0 &&
                    GetPixelRed(sv, s) != QuantumRange) {
                  ping_have_non_bw = MagickTrue;
                  break;
                }
                s += GetPixelChannels(sv);
              }
            }
          }
        }
      }
      if (dummy < 257) {
        PixelInfo sock[260]; /*
                              * Initialize image colormap.
                              */
        if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      Sort the new colormap"); /* Sort palette, transparent first
                                               */
        ;
        max_value = 0;
        for (i = 0; i < number_transparent; i++)
          sock[max_value++] = n[i];
        for (i = 0; i < buf_len; i++)
          sock[max_value++] = semitransparent[i];
        for (i = 0; i < number_opaque; i++)
          sock[max_value++] = prchind[i];
        swap.index +=
            (number_transparent +
             buf_len); /* image_colors < 257; search the colormap instead of the
                        * pixels to get ping_have_color and ping_have_non_bw
                        */
        for (i = 0; i < max_value; i++) {
          if (next_image == MagickFalse) {
            if (sock[i].mr != sock[i].green || sock[i].mr != sock[i].tag) {
              next_image = MagickTrue;
              ping_have_non_bw = MagickTrue;
              break;
            }
          }
          if (ping_have_non_bw == MagickFalse) {
            if (sock[i].mr != 0 && sock[i].mr != QuantumRange)
              ping_have_non_bw = MagickTrue;
          }
        }
        if ((number_pixels->ping_exclude_tRNS == MagickFalse ||
             (number_transparent == 0 && buf_len == 0)) &&
            (((number_pixels->write_png_colortype - 1) ==
              PNG_COLOR_TYPE_PALETTE) ||
             (number_pixels->write_png_colortype == 0))) {
          if (logging != MagickFalse) {
            if (max_value != (ssize_t)dummy)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "   image_colors (%d) and n (%d)  don't match", dummy,
                  max_value);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      AcquireImageColormap");
          }
          sv->colors = dummy;
          if (AcquireImageColormap(sv, dummy, maxval) == MagickFalse)
            ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
          for (i = 0; i < (ssize_t)dummy; i++)
            sv->sock[i] = sock[i];
          if (logging != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      image->colors=%d (%d)", (int)sv->colors,
                                 dummy);
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "      Update the pixel indexes");
          } /* Sync the pixel indices with the new colormap */
          for (y = 0; y < (ssize_t)sv->rows; y++) {
            q = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
            if (q == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)sv->columns; x++) {
              for (i = 0; i < (ssize_t)dummy; i++) {
                if ((sv->alpha_trait == UndefinedPixelTrait ||
                     sv->sock[i].id == GetPixelAlpha(sv, q)) &&
                    sv->sock[i].mr == GetPixelRed(sv, q) &&
                    sv->sock[i].green == GetPixelGreen(sv, q) &&
                    sv->sock[i].tag == GetPixelBlue(sv, q)) {
                  SetPixelIndex(sv, i, q);
                  break;
                }
              }
              q += GetPixelChannels(sv);
            }
            if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
              break;
          }
        }
      }
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      image->colors=%d", (int)sv->colors);
        if (sv->sock != NULL) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "       i     (red,green,blue,alpha)");
          for (i = 0; i < (ssize_t)sv->colors; i++) {
            if (i < 300 || i >= (ssize_t)sv->colors - 10) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "       %d     (%d,%d,%d,%d)", (int)i,
                                   (int)sv->sock[i].mr, (int)sv->sock[i].green,
                                   (int)sv->sock[i].tag, (int)sv->sock[i].id);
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
        if (number_opaque < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          = %d",
                               number_opaque);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_opaque          > 256");
        if (buf_len < 257)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent = %d", buf_len);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      number_semitransparent > 256");
        if (ping_have_non_bw == MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      All pixels and the background are black or white");
        else if (next_image == MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "      All pixels and the background are gray");
        else
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "      At least one pixel or the background is non-gray");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Exit BUILD_PALETTE:");
      }
      if (number_pixels->write_png8 == MagickFalse)
        break; /* Make any reductions necessary for the PNG8 format */
      if (dummy <= 256 && dummy != 0 && sv->sock != NULL && buf_len == 0 &&
          number_transparent <= 1)
        break; /* PNG8 can't have semitransparent colors so we threshold the
                * opacity to 0 or OpaqueOpacity, and PNG8 can only have one
                * transparent color so if more than one is transparent we merge
                * them into image->background_color.
                */
      if (buf_len != 0 || number_transparent > 1) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Thresholding the alpha channel to binary");
        for (y = 0; y < (ssize_t)sv->rows; y++) {
          r = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
          if (r == (Quantum *)NULL)
            break;
          for (x = 0; x < (ssize_t)sv->columns; x++) {
            if (GetPixelAlpha(sv, r) < OpaqueAlpha / 2) {
              SetPixelViaPixelInfo(sv, &sv->background_color, r);
              SetPixelAlpha(sv, TransparentAlpha, r);
            } else
              SetPixelAlpha(sv, OpaqueAlpha, r);
            r += GetPixelChannels(sv);
          }
          if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
            break;
          if (dummy != 0 && dummy <= 256 && sv->sock != NULL)
            for (i = 0; i < dummy; i++)
              sv->sock[i].id =
                  (sv->sock[i].id > TransparentAlpha / 2 ? TransparentAlpha
                                                         : OpaqueAlpha);
        }
        continue;
      } /* PNG8 can't have more than 256 colors so we quantize the pixels and
         * background color to the 4-4-4-1, 3-3-3-1 or 3-3-2-1 palette.  If the
         * image is mostly gray, the 4-4-4-1 palette is likely to end up with
         * 256 colors or less.
         */
      if (mm == MagickFalse && (dummy == 0 || dummy > 256)) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 4-4-4");
        mm = MagickTrue;
        LBR04PacketRGB(sv->background_color);
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 4-4-4");
        if (sv->sock == NULL) {
          for (y = 0; y < (ssize_t)sv->rows; y++) {
            r = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
            if (r == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)sv->columns; x++) {
              if (GetPixelAlpha(sv, r) == OpaqueAlpha)
                LBR04PixelRGB(r);
              r += GetPixelChannels(sv);
            }
            if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 4-4-4");
          for (i = 0; i < dummy; i++) {
            LBR04PacketRGB(sv->sock[i]);
          }
        }
        continue;
      }
      if (magick_restrict == MagickFalse && (dummy == 0 || dummy > 256)) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-3");
        magick_restrict = MagickTrue;
        LBR03PacketRGB(sv->background_color);
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-3-1");
        if (sv->sock == NULL) {
          for (y = 0; y < (ssize_t)sv->rows; y++) {
            r = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
            if (r == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)sv->columns; x++) {
              if (GetPixelAlpha(sv, r) == OpaqueAlpha)
                LBR03RGB(r);
              r += GetPixelChannels(sv);
            }
            if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-3-1");
          for (i = 0; i < dummy; i++) {
            LBR03PacketRGB(sv->sock[i]);
          }
        }
        continue;
      }
      if (tmp == MagickFalse && (dummy == 0 || dummy > 256)) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the background color to 3-3-2");
        tmp = MagickTrue; /* Red and green were already done so we only quantize
                           * the blue channel
                           */
        LBR02PacketBlue(sv->background_color);
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Quantizing the pixel colors to 3-3-2-1");
        if (sv->sock == NULL) {
          for (y = 0; y < (ssize_t)sv->rows; y++) {
            r = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
            if (r == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)sv->columns; x++) {
              if (GetPixelAlpha(sv, r) == OpaqueAlpha)
                LBR02PixelBlue(r);
              r += GetPixelChannels(sv);
            }
            if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
              break;
          }
        } else /* Should not reach this; colormap already exists and
must be <= 256 */
        {
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Quantizing the colormap to 3-3-2-1");
          for (i = 0; i < dummy; i++) {
            LBR02PacketBlue(sv->sock[i]);
          }
        }
        continue;
      }
      if (dummy == 0 ||
          dummy > 256) { /* Take care of special case with 256 opaque colors + 1
                          * transparent color.  We don't need to quantize to
                          * 2-3-2-1; we only need to eliminate one color, so
                          * we'll merge the two darkest red colors (0x49, 0, 0)
                          * -> (0x24, 0, 0).
                          */
        if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red background colors to 3-3-2-1");
        if (ScaleQuantumToChar(sv->background_color.mr) == 0x49 &&
            ScaleQuantumToChar(sv->background_color.green) == 0x00 &&
            ScaleQuantumToChar(sv->background_color.tag) == 0x00) {
          sv->background_color.mr = ScaleCharToQuantum(0x24);
        }
        if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    Merging two dark red pixel colors to 3-3-2-1");
        if (sv->sock == NULL) {
          for (y = 0; y < (ssize_t)sv->rows; y++) {
            r = GetAuthenticPixels(sv, 0, y, sv->columns, 1, maxval);
            if (r == (Quantum *)NULL)
              break;
            for (x = 0; x < (ssize_t)sv->columns; x++) {
              if (ScaleQuantumToChar(GetPixelRed(sv, r)) == 0x49 &&
                  ScaleQuantumToChar(GetPixelGreen(sv, r)) == 0x00 &&
                  ScaleQuantumToChar(GetPixelBlue(sv, r)) == 0x00 &&
                  GetPixelAlpha(sv, r) == OpaqueAlpha) {
                SetPixelRed(sv, ScaleCharToQuantum(0x24), r);
              }
              r += GetPixelChannels(sv);
            }
            if (SyncAuthenticPixels(sv, maxval) == MagickFalse)
              break;
          }
        } else {
          for (i = 0; i < dummy; i++) {
            if (ScaleQuantumToChar(sv->sock[i].mr) == 0x49 &&
                ScaleQuantumToChar(sv->sock[i].green) == 0x00 &&
                ScaleQuantumToChar(sv->sock[i].tag) == 0x00) {
              sv->sock[i].mr = ScaleCharToQuantum(0x24);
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
  if (number_pixels->ping_exclude_tRNS != MagickFalse &&
      (number_transparent != 0 || buf_len != 0)) {
    unsigned int colortype = number_pixels->write_png_colortype;
    if (next_image == MagickFalse)
      number_pixels->write_png_colortype = 5;
    else
      number_pixels->write_png_colortype = 7;
    if (colortype != 0 && number_pixels->write_png_colortype != colortype)
      need = MagickTrue;
  } /* See if cheap transparency is possible.  It is only possible
     * when there is a single transparent color, no semitransparent
     * color, and no opaque color that has the same RGB components
     * as the transparent color.  We only need this information if
     * we are writing a PNG with colortype 0 or 2, and we have not
     * excluded the tRNS chunk.
     */
  if (number_transparent == 1 && number_pixels->write_png_colortype < 4) {
    ping_have_cheap_transparency = MagickTrue;
    if (buf_len != 0)
      ping_have_cheap_transparency = MagickFalse;
    else if (dummy == 0 || dummy > 256 || sv->sock == NULL) {
      register const Quantum *q;
      for (y = 0; y < (ssize_t)sv->rows; y++) {
        q = GetVirtualPixels(sv, 0, y, sv->columns, 1, maxval);
        if (q == (Quantum *)NULL)
          break;
        for (x = 0; x < (ssize_t)sv->columns; x++) {
          if (GetPixelAlpha(sv, q) != TransparentAlpha &&
              (unsigned short)GetPixelRed(sv, q) == nb.mr &&
              (unsigned short)GetPixelGreen(sv, q) == nb.green &&
              (unsigned short)GetPixelBlue(sv, q) == nb.tag) {
            ping_have_cheap_transparency = MagickFalse;
            break;
          }
          q += GetPixelChannels(sv);
        }
        if (ping_have_cheap_transparency == MagickFalse)
          break;
      }
    } else { /* Assuming that image->colormap[0] is the one transparent color
              * and that all others are opaque.
              */
      if (dummy > 1)
        for (i = 1; i < dummy; i++)
          if (sv->sock[i].mr == sv->sock[0].mr &&
              sv->sock[i].green == sv->sock[0].green &&
              sv->sock[i].tag == sv->sock[0].tag) {
            ping_have_cheap_transparency = MagickFalse;
            break;
          }
    }
    if (logging != MagickFalse) {
      if (ping_have_cheap_transparency == MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is not possible.");
      else
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   Cheap transparency is possible.");
    }
  } else
    ping_have_cheap_transparency = MagickFalse;
  f = sv->depth;
  nb_sections = (QuantumInfo *)NULL;
  number_colors = 0;
  dummy = (int)sv->colors;
  image_matte =
      sv->alpha_trait != UndefinedPixelTrait ? MagickTrue : MagickFalse;
  if (number_pixels->write_png_colortype < 5)
    number_pixels->IsPalette =
        sv->storage_class == PseudoClass && dummy <= 256 && sv->sock != NULL;
  else
    number_pixels->IsPalette = MagickFalse;
  if ((number_pixels->write_png_colortype == 4 || number_pixels->write_png8) &&
      (sv->colors == 0 || sv->sock == NULL)) {
    image_info = DestroyImageInfo(image_info);
    sv = DestroyImage(sv);
    (void)ThrowMagickException(
        maxval, GetMagickModule(), CoderError,
        "Cannot write PNG8 or color-type 3; colormap is NULL", "`%s'",
        IMimage->filename);
    return (MagickFalse);
  } /*
Allocate the PNG structures
*/
#ifdef PNG_USER_MEM_SUPPORTED resp_buftype.sv = sv;
  resp_buftype.maxval = maxval;
  ping = png_create_write_struct_2(
      PNG_LIBPNG_VER_STRING, &resp_buftype, MagickPNGErrorHandler,
      MagickPNGWarningHandler, (void *)NULL, (png_malloc_ptr)Magick_png_malloc,
      (png_free_ptr)Magick_png_free);
#else ping =
      png_create_write_struct(PNG_LIBPNG_VER_STRING, &resp_buftype,
                              MagickPNGErrorHandler, MagickPNGWarningHandler);
#endif if (ping == (png_struct *)NULL)
      ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  ping_info = png_create_info_struct(ping);
  if (ping_info == (png_info *)NULL) {
    png_destroy_write_struct(&ping, (png_info **)NULL);
    ThrowWriterException(ResourceLimitError, "MemoryAllocationFailed");
  }
  png_set_write_fn(ping, sv, png_put_data, png_flush_data);
  hdr = (MemoryInfo *)NULL;
  if (setjmp(png_jmpbuf(ping))) { /*
PNG write failed.
*/
#ifdef PNG_DEBUG if (image_info->verbose)(void)
        printf("PNG write has failed.\n");
#endif png_destroy_write_struct(&ping, &ping_info);
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif if (hdr != (MemoryInfo *)NULL) hdr = RelinquishVirtualMemory(hdr);
    if (nb_sections != (QuantumInfo *)NULL)
      nb_sections = DestroyQuantumInfo(nb_sections);
    if (ping_have_blob != MagickFalse)
      (void)CloseBlob(sv);
    image_info = DestroyImageInfo(image_info);
    sv = DestroyImage(sv);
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
*/ #if defined(PNG_MNG_FEATURES_SUPPORTED) if (number_pixels->write_mng) {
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
#else #ifdef PNG_WRITE_EMPTY_PLTE_SUPPORTED if (number_pixels->write_mng)
      png_permit_empty_plte(ping, MagickTrue);
#endif #endif x = 0;
  si = (png_uint_32)sv->columns;
  ping_height = (png_uint_32)sv->rows;
  if (number_pixels->write_png8 || number_pixels->write_png24 ||
      number_pixels->write_png32)
    f = 8;
  if (number_pixels->write_png48 || number_pixels->write_png64)
    f = 16;
  if (number_pixels->write_png_depth != 0)
    f = number_pixels->write_png_depth; /* Adjust requested depth to next higher
                                           valid depth if necessary */
  if (f > 8)
    f = 16;
  if ((f > 4) && (f < 8))
    f = 8;
  if (f == 3)
    f = 4;
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    width=%.20g",
                         (double)si);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    height=%.20g",
                         (double)ping_height);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    image_matte=%.20g",
                         (double)sv->alpha_trait);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth=%.20g", (double)sv->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative ping_bit_depth=%.20g", (double)f);
  }
  save_image_depth = f;
  result = (png_byte)save_image_depth;
#if defined(PNG_pHYs_SUPPORTED) if (ping_exclude_pHYs == MagickFalse) {
    if ((sv->resolution.x != 0) && (sv->resolution.y != 0) &&
        (!number_pixels->write_mng || !number_pixels->equal_physs)) {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up pHYs chunk");
      if (sv->units == PixelsPerInchResolution) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution =
            (png_uint_32)((100.0 * sv->resolution.x + 0.5) / 2.54);
        ping_pHYs_y_resolution =
            (png_uint_32)((100.0 * sv->resolution.y + 0.5) / 2.54);
      } else if (sv->units == PixelsPerCentimeterResolution) {
        ping_pHYs_unit_type = PNG_RESOLUTION_METER;
        ping_pHYs_x_resolution = (png_uint_32)(100.0 * sv->resolution.x + 0.5);
        ping_pHYs_y_resolution = (png_uint_32)(100.0 * sv->resolution.y + 0.5);
      } else {
        ping_pHYs_unit_type = PNG_RESOLUTION_UNKNOWN;
        ping_pHYs_x_resolution = (png_uint_32)sv->resolution.x;
        ping_pHYs_y_resolution = (png_uint_32)sv->resolution.y;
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
    if ((!number_pixels->adjoin || !number_pixels->equal_backgrounds)) {
      unsigned int mask;
      mask = 0xffff;
      if (result == 8)
        mask = 0x00ff;
      if (result == 4)
        mask = 0x000f;
      if (result == 2)
        mask = 0x0003;
      if (result == 1)
        mask = 0x0001;
      swap.mr =
          (png_uint_16)(ScaleQuantumToShort(sv->background_color.mr) & mask);
      swap.green =
          (png_uint_16)(ScaleQuantumToShort(sv->background_color.green) & mask);
      swap.tag =
          (png_uint_16)(ScaleQuantumToShort(sv->background_color.tag) & mask);
      swap.gray = (png_uint_16)swap.green;
    }
    if (logging != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Setting up bKGD chunk (1)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)swap.index);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    ping_bit_depth=%d", result);
    }
    ping_have_bKGD = MagickTrue;
  } /*
Select the color type.
*/
  debug = image_matte;
  p_manager = 0;
  if (number_pixels->IsPalette &&
      number_pixels->write_png8) { /* To do: make this a function cause it's
used twice, except for reducing the sample depth from 8. */
    number_colors = dummy;
    ping_have_tRNS = MagickFalse; /*
Set image palette.
*/
    endp = (png_byte)PNG_COLOR_TYPE_PALETTE;
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Setting up PLTE chunk with %d colors (%d)",
                           number_colors, dummy);
    for (i = 0; i < (ssize_t)number_colors; i++) {
      palette[i].mr = ScaleQuantumToChar(sv->sock[i].mr);
      palette[i].green = ScaleQuantumToChar(sv->sock[i].green);
      palette[i].tag = ScaleQuantumToChar(sv->sock[i].tag);
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             #if MAGICKCORE_QUANTUM_DEPTH ==
                                 8 "    %3ld (%3d,%3d,%3d)",
                             #else "    %5ld (%5d,%5d,%5d)", #endif(long) i,
                             palette[i].mr, palette[i].green, palette[i].tag);
    }
    ping_have_PLTE = MagickTrue;
    f = result;
    t = 0;
    if (debug != MagickFalse) { /*
Identify which colormap entry is transparent.
*/
      assert(number_colors <= 256);
      assert(sv->sock != NULL);
      for (i = 0; i < (ssize_t)number_transparent; i++)
        prcvind[i] = 0;
      t = (unsigned short)(number_transparent + buf_len);
      if (t == 0)
        ping_have_tRNS = MagickFalse;
      else
        ping_have_tRNS = MagickTrue;
    }
    if (ping_exclude_bKGD ==
        MagickFalse) { /*
                        * Identify which colormap entry is the background color.
                        */
      for (i = 0; i < (ssize_t)MagickMax(1L * number_colors - 1L, 1L); i++)
        if (IsPNGColorEqual(swap, sv->sock[i]))
          break;
      swap.index = (png_byte)i;
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background_color index is %d",
                             (int)swap.index);
      }
    }
  } /* end of write_png8 */ else if (number_pixels->write_png_colortype == 1) {
    image_matte = MagickFalse;
    endp = (png_byte)PNG_COLOR_TYPE_GRAY;
  } else if (number_pixels->write_png24 || number_pixels->write_png48 ||
             number_pixels->write_png_colortype == 3) {
    image_matte = MagickFalse;
    endp = (png_byte)PNG_COLOR_TYPE_RGB;
  } else if (number_pixels->write_png32 || number_pixels->write_png64 ||
             number_pixels->write_png_colortype == 7) {
    image_matte = MagickTrue;
    endp = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
  } else /* mng_info->write_pngNN not specified */ {
    f = result;
    if (number_pixels->write_png_colortype != 0) {
      endp = (png_byte)number_pixels->write_png_colortype - 1;
      if (endp == PNG_COLOR_TYPE_GRAY_ALPHA || endp == PNG_COLOR_TYPE_RGB_ALPHA)
        image_matte = MagickTrue;
      else
        image_matte = MagickFalse;
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   PNG colortype %d was specified:", (int)endp);
    } else /* write_png_colortype not specified */ {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Selecting PNG colortype:");
      endp = (png_byte)((debug != MagickFalse) ? PNG_COLOR_TYPE_RGB_ALPHA
                                               : PNG_COLOR_TYPE_RGB);
      if (image_info->type == TrueColorType) {
        endp = (png_byte)PNG_COLOR_TYPE_RGB;
        image_matte = MagickFalse;
      }
      if (image_info->type == TrueColorAlphaType) {
        endp = (png_byte)PNG_COLOR_TYPE_RGB_ALPHA;
        image_matte = MagickTrue;
      }
      if (image_info->type == PaletteType ||
          image_info->type == PaletteAlphaType)
        endp = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (number_pixels->write_png_colortype == 0 &&
          image_info->type == UndefinedType) {
        if (next_image == MagickFalse) {
          if (image_matte == MagickFalse) {
            endp = (png_byte)PNG_COLOR_TYPE_GRAY;
            image_matte = MagickFalse;
          } else {
            endp = (png_byte)PNG_COLOR_TYPE_GRAY_ALPHA;
            image_matte = MagickTrue;
          }
        } else {
          if (image_matte == MagickFalse) {
            endp = (png_byte)PNG_COLOR_TYPE_RGB;
            image_matte = MagickFalse;
          } else {
            endp = (png_byte)PNG_COLOR_TYPE_RGBA;
            image_matte = MagickTrue;
          }
        }
      }
    }
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Selected PNG colortype=%d", endp);
    if (result < 8) {
      if (endp == PNG_COLOR_TYPE_GRAY_ALPHA || endp == PNG_COLOR_TYPE_RGB ||
          endp == PNG_COLOR_TYPE_RGB_ALPHA)
        result = 8;
    }
    p_manager = result;
    if (endp == PNG_COLOR_TYPE_GRAY) {
      if (sv->alpha_trait == UndefinedPixelTrait &&
          ping_have_non_bw == MagickFalse)
        result = 1;
    }
    if (endp == PNG_COLOR_TYPE_PALETTE) {
      size_t one = 1;
      result = 1;
      if (sv->colors == 0) { /* DO SOMETHING */
        png_error(ping, "image has 0 colors");
      }
      while ((int)(one << result) < (ssize_t)dummy)
        result <<= 1;
    }
    if (logging != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Number of colors: %.20g", (double)dummy);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Tentative PNG bit depth: %d", result);
    }
    if (result < (int)number_pixels->write_png_depth)
      result = number_pixels->write_png_depth;
  }
  f = result;
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Tentative PNG color type: %s (%.20g)",
                         PngColorTypeToString(endp), (double)endp);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_info->type: %.20g",
                         (double)image_info->type);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image_depth: %.20g", (double)f);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    image->depth: %.20g", (double)sv->depth);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    ping_bit_depth: %.20g", (double)result);
  }
  if (debug != MagickFalse) {
    if (number_pixels->IsPalette) {
      if (number_pixels->write_png_colortype == 0) {
        endp = PNG_COLOR_TYPE_GRAY_ALPHA;
        if (next_image != MagickFalse)
          endp = PNG_COLOR_TYPE_RGBA;
      }                                        /*
                                                * Determine if there is any transparent color.
                                                */
      if (number_transparent + buf_len == 0) { /*
       No transparent pixels are present.  Change 4 or 6 to 0 or 2.
     */
        image_matte = MagickFalse;
        if (number_pixels->write_png_colortype == 0)
          endp &= 0x03;
      } else {
        unsigned int mask;
        mask = 0xffff;
        if (result == 8)
          mask = 0x00ff;
        if (result == 4)
          mask = 0x000f;
        if (result == 2)
          mask = 0x0003;
        if (result == 1)
          mask = 0x0001;
        nb.mr = (png_uint_16)(ScaleQuantumToShort(sv->sock[0].mr) & mask);
        nb.green = (png_uint_16)(ScaleQuantumToShort(sv->sock[0].green) & mask);
        nb.tag = (png_uint_16)(ScaleQuantumToShort(sv->sock[0].tag) & mask);
        nb.gray = (png_uint_16)(ScaleQuantumToShort(
                                    GetPixelInfoIntensity(sv, sv->sock)) &
                                mask);
        nb.index = (png_byte)0;
        ping_have_tRNS = MagickTrue;
      }
      if (ping_have_tRNS !=
          MagickFalse) { /*
                          * Determine if there is one and only one transparent
                          * color and if so if it is fully transparent.
                          */
        if (ping_have_cheap_transparency == MagickFalse)
          ping_have_tRNS = MagickFalse;
      }
      if (ping_have_tRNS != MagickFalse) {
        if (number_pixels->write_png_colortype == 0)
          endp &= 0x03; /* changes 4 or 6 to 0 or 2 */
        if (f == 8) {
          nb.mr &= 0xff;
          nb.green &= 0xff;
          nb.tag &= 0xff;
          nb.gray &= 0xff;
        }
      }
    } else {
      if (f == 8) {
        nb.mr &= 0xff;
        nb.green &= 0xff;
        nb.tag &= 0xff;
        nb.gray &= 0xff;
      }
    }
  }
  debug = image_matte;
  if (ping_have_tRNS != MagickFalse)
    image_matte = MagickFalse;
  if ((number_pixels->IsPalette) &&
      number_pixels->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE &&
      next_image == MagickFalse && (image_matte == MagickFalse || f >= 8)) {
    size_t one = 1;
    if (image_matte != MagickFalse)
      endp = PNG_COLOR_TYPE_GRAY_ALPHA;
    else if (number_pixels->write_png_colortype - 1 !=
             PNG_COLOR_TYPE_GRAY_ALPHA) {
      endp = PNG_COLOR_TYPE_GRAY;
      if (save_image_depth == 16 && f == 8) {
        if (logging != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Scaling ping_trans_color (0)");
        }
        nb.gray *= 0x0101;
      }
    }
    if (f > MAGICKCORE_QUANTUM_DEPTH)
      f = MAGICKCORE_QUANTUM_DEPTH;
    if ((dummy == 0) || ((ssize_t)(dummy - 1) > (ssize_t)MaxColormapSize))
      dummy = (int)(one << f);
    if (f > 8)
      result = 16;
    else {
      result = 8;
      if ((int)endp == PNG_COLOR_TYPE_PALETTE) {
        if (!number_pixels->write_png_depth) {
          result = 1;
          while ((int)(one << result) < (ssize_t)dummy)
            result <<= 1;
        }
      } else if (endp == PNG_COLOR_TYPE_GRAY && dummy < 17 &&
                 number_pixels
                     ->IsPalette) { /* Check if grayscale is reducible */
        int compact_pixels = MagickTrue, depth_2_ok = MagickTrue,
            depth_1_ok = MagickTrue;
        for (i = 0; i < (ssize_t)dummy; i++) {
          unsigned char try0;
          try0 = ScaleQuantumToChar(sv->sock[i].mr);
          if ((try0 & 0x0f) != ((try0 & 0xf0) >> 4))
            compact_pixels = depth_2_ok = depth_1_ok = MagickFalse;
          else if ((try0 & 0x03) != ((try0 & 0x0c) >> 2))
            depth_2_ok = depth_1_ok = MagickFalse;
          else if ((try0 & 0x01) != ((try0 & 0x02) >> 1))
            depth_1_ok = MagickFalse;
        }
        if (depth_1_ok && number_pixels->write_png_depth <= 1)
          result = 1;
        else if (depth_2_ok && number_pixels->write_png_depth <= 2)
          result = 2;
        else if (compact_pixels && number_pixels->write_png_depth <= 4)
          result = 4;
      }
    }
    f = result;
  } else if (number_pixels->IsPalette) {
    number_colors = dummy;
    if (f <= 8) { /*
Set image palette.
*/
      endp = (png_byte)PNG_COLOR_TYPE_PALETTE;
      if (!(number_pixels->have_write_global_plte && debug == MagickFalse)) {
        for (i = 0; i < (ssize_t)number_colors; i++) {
          palette[i].mr = ScaleQuantumToChar(sv->sock[i].mr);
          palette[i].green = ScaleQuantumToChar(sv->sock[i].green);
          palette[i].tag = ScaleQuantumToChar(sv->sock[i].tag);
        }
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Setting up PLTE chunk with %d colors",
                               number_colors);
        ping_have_PLTE = MagickTrue;
      } /* color_type is PNG_COLOR_TYPE_PALETTE */
      if (number_pixels->write_png_depth == 0) {
        size_t one;
        result = 1;
        one = 1;
        while ((one << result) < (size_t)number_colors)
          result <<= 1;
      }
      t = 0;
      if (debug != MagickFalse) { /*
                                   * Set up trans_colors array.
                                   */
        assert(number_colors <= 256);
        t = (unsigned short)(number_transparent + buf_len);
        if (t == 0)
          ping_have_tRNS = MagickFalse;
        else {
          if (logging != MagickFalse) {
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Scaling ping_trans_color (1)");
          }
          ping_have_tRNS = MagickTrue;
          for (i = 0; i < t; i++) {
            prcvind[i] = (png_byte)ScaleQuantumToChar(sv->sock[i].id);
          }
        }
      }
    }
  } else {
    if (f < 8)
      f = 8;
    if ((save_image_depth == 16) && (f == 8)) {
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Scaling ping_trans_color from (%d,%d,%d)",
                             (int)nb.mr, (int)nb.green, (int)nb.tag);
      }
      nb.mr *= 0x0101;
      nb.green *= 0x0101;
      nb.tag *= 0x0101;
      nb.gray *= 0x0101;
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    to (%d,%d,%d)",
                             (int)nb.mr, (int)nb.green, (int)nb.tag);
      }
    }
  }
  if (result < (ssize_t)number_pixels->write_png_depth)
    result = (ssize_t)number_pixels->write_png_depth; /*
Adjust background and transparency samples in sub-8-bit grayscale files.
*/
  if (result < 8 && endp == PNG_COLOR_TYPE_GRAY) {
    png_uint_16 list;
    size_t one = 1;
    list = (png_uint_16)((one << result) - 1);
    if (ping_exclude_bKGD == MagickFalse) {
      swap.gray =
          (png_uint_16)((list / 65535.) *
                        (ScaleQuantumToShort(((GetPixelInfoIntensity(
                                                 sv, &sv->background_color))) +
                                             .5)));
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk (2)");
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "      background_color index is %d",
                           (int)swap.index);
      ping_have_bKGD = MagickTrue;
    }
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Scaling ping_trans_color.gray from %d",
                           (int)nb.gray);
    nb.gray = (png_uint_16)((list / 255.) * (nb.gray) + .5);
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "      to %d",
                           (int)nb.gray);
  }
  if (ping_exclude_bKGD == MagickFalse) {
    if (number_pixels->IsPalette && (int)endp == PNG_COLOR_TYPE_PALETTE) { /*
Identify which colormap entry is the background color.
*/
      number_colors = dummy;
      for (i = 0; i < (ssize_t)MagickMax(1L * number_colors, 1L); i++)
        if (IsPNGColorEqual(sv->background_color, sv->sock[i]))
          break;
      swap.index = (png_byte)i;
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up bKGD chunk with index=%d", (int)i);
      }
      if (i < (ssize_t)number_colors) {
        ping_have_bKGD = MagickTrue;
        if (logging != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     background   =(%d,%d,%d)", (int)swap.mr,
                               (int)swap.green, (int)swap.tag);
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
                         PngColorTypeToString(endp), endp); /*
Initialize compression level and filtering.
*/
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up deflate compression");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Compression buffer size: 32768");
  }
  png_set_compression_buffer_size(ping, 32768L);
  if (logging != MagickFalse)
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
  quality = image_info->quality == UndefinedCompressionQuality
                ? 75UL
                : image_info->quality;
  if (quality <= 9) {
    if (number_pixels->write_png_compression_strategy == 0)
      number_pixels->write_png_compression_strategy = Z_HUFFMAN_ONLY + 1;
  } else if (number_pixels->write_png_compression_level == 0) {
    int threshold_view;
    threshold_view = (int)MagickMin((ssize_t)quality / 10, 9);
    number_pixels->write_png_compression_level = threshold_view + 1;
  }
  if (number_pixels->write_png_compression_strategy == 0) {
    if ((quality % 10) == 8 || (quality % 10) == 9)
#ifdef Z_RLE /* Z_RLE was added to zlib-1.2.0 */ number_pixels
          ->write_png_compression_strategy = Z_RLE + 1;
#else number_pixels->write_png_compression_strategy =
        Z_DEFAULT_STRATEGY + 1;
#endif
  }
  if (number_pixels->write_png_compression_filter == 0)
    number_pixels->write_png_compression_filter = ((int)quality % 10) + 1;
  if (logging != MagickFalse) {
    if (number_pixels->write_png_compression_level)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Compression level:    %d",
                           (int)number_pixels->write_png_compression_level - 1);
    if (number_pixels->write_png_compression_strategy)
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(), "    Compression strategy: %d",
          (int)number_pixels->write_png_compression_strategy - 1);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Setting up filtering");
    if (number_pixels->write_png_compression_filter == 6)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: ADAPTIVE");
    else if (number_pixels->write_png_compression_filter == 0 ||
             number_pixels->write_png_compression_filter == 1)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Base filter method: NONE");
    else
      (void)LogMagickEvent(
          CoderEvent, GetMagickModule(), "    Base filter method: %d",
          (int)number_pixels->write_png_compression_filter - 1);
  }
  if (number_pixels->write_png_compression_level != 0)
    png_set_compression_level(ping,
                              number_pixels->write_png_compression_level - 1);
  if (number_pixels->write_png_compression_filter == 6) {
    if (((int)endp == PNG_COLOR_TYPE_GRAY) ||
        ((int)endp == PNG_COLOR_TYPE_PALETTE) || (quality < 50))
      png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
    else
      png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  } else if (number_pixels->write_png_compression_filter == 7 ||
             number_pixels->write_png_compression_filter == 10)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_ALL_FILTERS);
  else if (number_pixels->write_png_compression_filter == 8) {
#if defined(PNG_MNG_FEATURES_SUPPORTED) &&
        defined(PNG_INTRAPIXEL_DIFFERENCING) if (number_pixels->write_mng) {
      if (((int)endp == PNG_COLOR_TYPE_RGB) ||
          ((int)endp == PNG_COLOR_TYPE_RGBA))
        uint32_t = PNG_INTRAPIXEL_DIFFERENCING;
    }
#endif png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  } else if (number_pixels->write_png_compression_filter == 9)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE, PNG_NO_FILTERS);
  else if (number_pixels->write_png_compression_filter != 0)
    png_set_filter(ping, PNG_FILTER_TYPE_BASE,
                   number_pixels->write_png_compression_filter - 1);
  if (number_pixels->write_png_compression_strategy != 0)
    png_set_compression_strategy(
        ping, number_pixels->write_png_compression_strategy - 1);
  ping_interlace_method = image_info->interlace != NoInterlace;
  if (number_pixels->write_mng)
    png_set_sig_bytes(ping, 8); /* Bail out if cannot meet defined png:bit-depth
                                   or png:color-type */
  if (number_pixels->write_png_colortype != 0) {
    if (number_pixels->write_png_colortype - 1 == PNG_COLOR_TYPE_GRAY)
      if (next_image != MagickFalse) {
        endp = PNG_COLOR_TYPE_RGB;
        if (result < 8)
          result = 8;
      }
    if (number_pixels->write_png_colortype - 1 == PNG_COLOR_TYPE_GRAY_ALPHA)
      if (next_image != MagickFalse)
        endp = PNG_COLOR_TYPE_RGB_ALPHA;
  }
  if (need != MagickFalse ||
      ((number_pixels->write_png_depth &&
        (int)number_pixels->write_png_depth != result) ||
       (number_pixels->write_png_colortype &&
        ((int)number_pixels->write_png_colortype - 1 != endp &&
         number_pixels->write_png_colortype != 7 &&
         !(number_pixels->write_png_colortype == 5 && endp == 0))))) {
    if (logging != MagickFalse) {
      if (need != MagickFalse) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Image has transparency but tRNS chunk was excluded");
      }
      if (number_pixels->write_png_depth) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Defined png:bit-depth=%u, Computed depth=%u",
                             number_pixels->write_png_depth, result);
      }
      if (number_pixels->write_png_colortype) {
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "  Defined png:color-type=%u, Computed color type=%u",
            number_pixels->write_png_colortype - 1, endp);
      }
    }
    png_warning(
        ping,
        "Cannot write image with defined png:bit-depth or png:color-type.");
  }
  if (image_matte != MagickFalse &&
      sv->alpha_trait ==
          UndefinedPixelTrait) { /* Add an opaque matte channel */
    sv->alpha_trait = BlendPixelTrait;
    (void)SetImageAlpha(sv, OpaqueAlpha, maxval);
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Added an opaque matte channel");
  }
  if (number_transparent != 0 || buf_len != 0) {
    if (endp < 4) {
      ping_have_tRNS = MagickTrue;
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting ping_have_tRNS=MagickTrue.");
    }
  }
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG header chunks");
  png_set_IHDR(ping, ping_info, si, ping_height, result, endp,
               ping_interlace_method, ping_compression_method, uint32_t);
  if (endp == 3 && ping_have_PLTE != MagickFalse) {
    png_set_PLTE(ping, ping_info, palette, number_colors);
    if (logging != MagickFalse) {
      for (i = 0; i < (ssize_t)number_colors; i++) {
        if (i < t)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d), tRNS[%d] = (%d)",
                               (int)i, (int)palette[i].mr,
                               (int)palette[i].green, (int)palette[i].tag,
                               (int)i, (int)prcvind[i]);
        else
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "     PLTE[%d] = (%d,%d,%d)", (int)i,
                               (int)palette[i].mr, (int)palette[i].green,
                               (int)palette[i].tag);
      }
    }
  } /* Only write the iCCP chunk if we are not writing the sRGB chunk. */
  if (ping_exclude_sRGB != MagickFalse ||
      (!png_get_valid(ping, ping_info, PNG_INFO_sRGB))) {
    if ((ping_exclude_tEXt == MagickFalse ||
         ping_exclude_zTXt == MagickFalse) &&
        (ping_exclude_iCCP == MagickFalse ||
         ping_exclude_zCCP == MagickFalse)) {
      ResetImageProfileIterator(sv);
      for (name = GetNextImageProfile(sv); name != (const char *)NULL;) {
        profile = GetImageProfile(sv, name);
        if (profile != (StringInfo *)NULL) {
#ifdef PNG_WRITE_iCCP_SUPPORTED if ((LocaleCompare(name, "ICC") ==
                                               0) ||
                                              (LocaleCompare(name, "ICM") ==
                                               0)) {
            ping_have_iCCP = MagickTrue;
            if (ping_exclude_iCCP == MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  Setting up iCCP chunk");
              png_set_iCCP(ping, ping_info, (png_charp)name, 0,
                           #if (PNG_LIBPNG_VER < 10500)(png_charp)
                               GetStringInfoDatum(profile),
                           #else(const png_byte *) GetStringInfoDatum(profile),
                           #endif(png_uint_32) GetStringInfoLength(profile));
            } else { /* Do not write hex-encoded ICC chunk */
              name = GetNextImageProfile(sv);
              continue;
            }
          }
#endif /* WRITE_iCCP */ if (LocaleCompare(name, "exif") == 0) { /* Do
not write hex-encoded ICC chunk; we will write it later as an eXIf chunk */
            name = GetNextImageProfile(sv);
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
        name = GetNextImageProfile(sv);
      }
    }
  }
#if defined(PNG_WRITE_sRGB_SUPPORTED) if ((number_pixels
                                                 ->have_write_global_srgb ==
                                             0) &&
                                            ping_have_iCCP != MagickTrue &&
                                            (ping_have_sRGB != MagickFalse ||
                                             png_get_valid(ping, ping_info,
                                                           PNG_INFO_sRGB))) {
    if (ping_exclude_sRGB == MagickFalse) { /*
Note image rendering intent.
*/
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Setting up sRGB chunk");
      (void)png_set_sRGB(ping, ping_info,
                         (Magick_RenderingIntent_to_PNG_RenderingIntent(
                             sv->rendering_intent)));
      ping_have_sRGB = MagickTrue;
    }
  }
  if ((!number_pixels->write_mng) ||
      (!png_get_valid(ping, ping_info, PNG_INFO_sRGB)))
#endif {
      if (ping_exclude_gAMA == MagickFalse && ping_have_iCCP == MagickFalse &&
          ping_have_sRGB == MagickFalse &&
          (ping_exclude_sRGB == MagickFalse ||
           (sv->gamma < .45 || sv->gamma > .46))) {
        if ((number_pixels->have_write_global_gama == 0) &&
            (sv->gamma != 0.0)) { /*
Note image gamma.
To do: check for cHRM+gAMA == sRGB, and write sRGB instead.
*/
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up gAMA chunk");
          png_set_gAMA(ping, ping_info, sv->gamma);
        }
      }
      if (ping_exclude_cHRM == MagickFalse && ping_have_sRGB == MagickFalse) {
        if ((number_pixels->have_write_global_chrm == 0) &&
            (sv->chromaticity.bits_per_pixel.x != 0.0)) { /*
Note image chromaticity.
Note: if cHRM+gAMA == sRGB write sRGB instead.
*/
          PrimaryInfo bp, gp, ref, wp;
          wp = sv->chromaticity.position;
          ref = sv->chromaticity.bits_per_pixel;
          gp = sv->chromaticity.green_primary;
          bp = sv->chromaticity.reg;
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Setting up cHRM chunk");
          png_set_cHRM(ping, ping_info, wp.x, wp.y, ref.x, ref.y, gp.x, gp.y,
                       bp.x, bp.y);
        }
      }
    }
  if (ping_exclude_bKGD == MagickFalse) {
    if (ping_have_bKGD != MagickFalse) {
      png_set_bKGD(ping, ping_info, &swap);
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "    Setting up bKGD chunk");
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      background color = (%d,%d,%d)",
                             (int)swap.mr, (int)swap.green, (int)swap.tag);
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "      index = %d, gray=%d", (int)swap.index,
                             (int)swap.gray);
      }
    }
  }
  if (ping_exclude_pHYs == MagickFalse) {
    if (ping_have_pHYs != MagickFalse) {
      png_set_pHYs(ping, ping_info, ping_pHYs_x_resolution,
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
    const char *timestamp;
    if (sv->taint == MagickFalse) {
      timestamp = GetImageOption(image_info, "png:tIME");
      if (timestamp == (const char *)NULL)
        timestamp = GetImageProperty(sv, "png:tIME", maxval);
    } else {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Reset tIME in tainted image");
      timestamp = GetImageProperty(sv, "date:modify", maxval);
    }
    if (timestamp != (const char *)NULL)
      write_tIME_chunk(sv, ping, ping_info, timestamp, maxval);
  }
#endif if (number_pixels->need_blob != MagickFalse) {
    if (OpenBlob(image_info, sv, WriteBinaryBlobMode, maxval) == MagickFalse)
      png_error(ping, "WriteBlob Failed");
    ping_have_blob = MagickTrue;
  }
  png_write_info_before_PLTE(ping, ping_info);
  if (ping_have_tRNS != MagickFalse && endp < 4) {
    if (logging != MagickFalse) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Calling png_set_tRNS with num_trans=%d", t);
    }
    if (endp == 3)
      (void)png_set_tRNS(ping, ping_info, prcvind, t, NULL);
    else {
      (void)png_set_tRNS(ping, ping_info, NULL, 0, &nb);
      if (logging != MagickFalse) {
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "     tRNS color   =(%d,%d,%d)", (int)nb.mr,
                             (int)nb.green, (int)nb.tag);
      }
    }
  } /* write any png-chunk-b profiles */
  (void)Magick_png_write_chunk_from_profile(sv, "PNG-chunk-b", logging);
  png_write_info(ping, ping_info); /* write any PNG-chunk-m profiles */
  (void)Magick_png_write_chunk_from_profile(sv, "PNG-chunk-m", logging);
  ping_wrote_caNv = MagickFalse; /* write caNv chunk */
  if (ping_exclude_caNv == MagickFalse) {
    if ((sv->page.width != 0 && sv->page.width != sv->columns) ||
        (sv->page.height != 0 && sv->page.height != sv->rows) ||
        sv->page.x != 0 || sv->page.y != 0) {
      unsigned char mean[20];
      (void)WriteBlobMSBULong(sv, 16L); /* data length=8 */
      PNGType(mean, mng_caNv);
      LogPNGChunk(logging, mng_caNv, 16L);
      PNGLong(mean + 4, (png_uint_32)sv->page.width);
      PNGLong(mean + 8, (png_uint_32)sv->page.height);
      PNGsLong(mean + 12, (png_int_32)sv->page.x);
      PNGsLong(mean + 16, (png_int_32)sv->page.y);
      (void)WriteBlob(sv, 20, mean);
      (void)WriteBlobMSBULong(sv, crc32(0, mean, 20));
      ping_wrote_caNv = MagickTrue;
    }
  }
#if defined(PNG_oFFs_SUPPORTED) if (ping_exclude_oFFs == MagickFalse &&
                                      ping_wrote_caNv == MagickFalse) {
    if (sv->page.x || sv->page.y) {
      png_set_oFFs(ping, ping_info, (png_int_32)sv->page.x,
                   (png_int_32)sv->page.y, 0);
      if (logging != MagickFalse)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            "    Setting up oFFs chunk with x=%d, y=%d, units=0",
            (int)sv->page.x, (int)sv->page.y);
    }
  }
#endif /* write vpAg chunk (deprecated, replaced by caNv) */
      if (ping_exclude_vpAg == MagickFalse && ping_wrote_caNv == MagickFalse) {
    if ((sv->page.width != 0 && sv->page.width != sv->columns) ||
        (sv->page.height != 0 && sv->page.height != sv->rows)) {
      unsigned char mean[14];
      (void)WriteBlobMSBULong(sv, 9L); /* data length=8 */
      PNGType(mean, mng_vpAg);
      LogPNGChunk(logging, mng_vpAg, 9L);
      PNGLong(mean + 4, (png_uint_32)sv->page.width);
      PNGLong(mean + 8, (png_uint_32)sv->page.height);
      mean[12] = 0; /* unit = pixels */
      (void)WriteBlob(sv, 13, mean);
      (void)WriteBlobMSBULong(sv, crc32(0, mean, 13));
    }
  }
#if (PNG_LIBPNG_VER ==
       10206) /* avoid libpng-1.2.6 bug by setting PNG_HAVE_IDAT flag */
      #define PNG_HAVE_IDAT 0x04 ping->mode |= PNG_HAVE_IDAT;
#undef PNG_HAVE_IDAT #endif png_set_packing(ping); /*
Allocate memory.
*/
  tile_width = sv->columns;
  if (f > 8)
    tile_width *= 2;
  switch (endp) {
  case PNG_COLOR_TYPE_RGB:
    tile_width *= 3;
    break;
  case PNG_COLOR_TYPE_GRAY_ALPHA:
    tile_width *= 2;
    break;
  case PNG_COLOR_TYPE_RGBA:
    tile_width *= 4;
    break;
  default:
    break;
  }
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    Allocating %.20g bytes of memory for pixels",
                         (double)tile_width);
  }
  hdr = AcquireVirtualMemory(tile_width, sizeof(*ping_pixels));
  if (hdr == (MemoryInfo *)NULL)
    png_error(ping, "Allocation of memory for pixels failed");
  ping_pixels = (unsigned char *)GetVirtualMemoryBlob(hdr); /*
Initialize image scanlines.
*/
  nb_sections = AcquireQuantumInfo(image_info, sv);
  if (nb_sections == (QuantumInfo *)NULL)
    png_error(ping, "Memory allocation for quantum_info failed");
  nb_sections->format = UndefinedQuantumFormat;
  SetQuantumDepth(sv, nb_sections, f);
  (void)SetQuantumEndian(sv, nb_sections, MSBEndian);
  num_passes = png_set_interlace_handling(ping);
  if ((!number_pixels->write_png8 && !number_pixels->write_png24 &&
       !number_pixels->write_png48 && !number_pixels->write_png64 &&
       !number_pixels->write_png32) &&
      (number_pixels->IsPalette || (image_info->type == BilevelType)) &&
      image_matte == MagickFalse &&
      ping_have_non_bw ==
          MagickFalse) { /* Palette, Bilevel, or Opaque Monochrome */
    register const Quantum *ci;
    SetQuantumDepth(sv, nb_sections, 8);
    for (size_t = 0; size_t < num_passes; size_t++) { /*
Convert PseudoClass image to a PNG monochrome image.
*/
      for (y = 0; y < (ssize_t)sv->rows; y++) {
        if (logging != MagickFalse && y == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (0)");
        ci = GetVirtualPixels(sv, 0, y, sv->columns, 1, maxval);
        if (ci == (const Quantum *)NULL)
          break;
        if (number_pixels->IsPalette) {
          (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                    GrayQuantum, ping_pixels, maxval);
          if (number_pixels->write_png_colortype - 1 ==
                  PNG_COLOR_TYPE_PALETTE &&
              number_pixels->write_png_depth &&
              number_pixels->write_png_depth !=
                  p_manager) { /* Undo pixel scaling */
            for (i = 0; i < (ssize_t)sv->columns; i++)
              *(ping_pixels + i) =
                  (unsigned char)(*(ping_pixels + i) >> (8 - p_manager));
          }
        } else {
          (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                    RedQuantum, ping_pixels, maxval);
        }
        if (number_pixels->write_png_colortype - 1 != PNG_COLOR_TYPE_PALETTE)
          for (i = 0; i < (ssize_t)sv->columns; i++)
            *(ping_pixels + i) =
                (unsigned char)((*(ping_pixels + i) > 127) ? 255 : 0);
        if (logging != MagickFalse && y == 0)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Writing row of pixels (1)");
        png_write_row(ping, ping_pixels);
        status = SetImageProgress(sv, SaveImageTag,
                                  (MagickOffsetType)(size_t * sv->rows + y),
                                  num_passes * sv->rows);
        if (status == MagickFalse)
          break;
      }
    }
  } else /* Not Palette, Bilevel, or Opaque Monochrome */ {
    if ((!number_pixels->write_png8 && !number_pixels->write_png24 &&
         !number_pixels->write_png48 && !number_pixels->write_png64 &&
         !number_pixels->write_png32) &&
        (image_matte != MagickFalse || (result >= MAGICKCORE_QUANTUM_DEPTH)) &&
        (number_pixels->IsPalette) && next_image == MagickFalse) {
      register const Quantum *ci;
      for (size_t = 0; size_t < num_passes; size_t++) {
        for (y = 0; y < (ssize_t)sv->rows; y++) {
          ci = GetVirtualPixels(sv, 0, y, sv->columns, 1, maxval);
          if (ci == (const Quantum *)NULL)
            break;
          if (endp == PNG_COLOR_TYPE_GRAY) {
            if (number_pixels->IsPalette)
              (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                        GrayQuantum, ping_pixels, maxval);
            else
              (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                        RedQuantum, ping_pixels, maxval);
            if (logging != MagickFalse && y == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY PNG pixels (2)");
          } else /* PNG_COLOR_TYPE_GRAY_ALPHA */ {
            if (logging != MagickFalse && y == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing GRAY_ALPHA PNG pixels (2)");
            (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                      GrayAlphaQuantum, ping_pixels, maxval);
          }
          if (logging != MagickFalse && y == 0)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Writing row of pixels (2)");
          png_write_row(ping, ping_pixels);
          status = SetImageProgress(sv, SaveImageTag,
                                    (MagickOffsetType)(size_t * sv->rows + y),
                                    num_passes * sv->rows);
          if (status == MagickFalse)
            break;
        }
      }
    } else {
      register const Quantum *ci;
      for (size_t = 0; size_t < num_passes; size_t++) {
        if ((f > 8) || number_pixels->write_png24 ||
            number_pixels->write_png32 || number_pixels->write_png48 ||
            number_pixels->write_png64 ||
            (!number_pixels->write_png8 && !number_pixels->IsPalette)) {
          for (y = 0; y < (ssize_t)sv->rows; y++) {
            ci = GetVirtualPixels(sv, 0, y, sv->columns, 1, maxval);
            if (ci == (const Quantum *)NULL)
              break;
            if (endp == PNG_COLOR_TYPE_GRAY) {
              if (sv->storage_class == DirectClass)
                (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                          RedQuantum, ping_pixels, maxval);
              else
                (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                          GrayQuantum, ping_pixels, maxval);
            } else if (endp == PNG_COLOR_TYPE_GRAY_ALPHA) {
              (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                        GrayAlphaQuantum, ping_pixels, maxval);
              if (logging != MagickFalse && y == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Writing GRAY_ALPHA PNG pixels (3)");
            } else if (image_matte != MagickFalse)
              (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                        RGBAQuantum, ping_pixels, maxval);
            else
              (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                        RGBQuantum, ping_pixels, maxval);
            if (logging != MagickFalse && y == 0)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "    Writing row of pixels (3)");
            png_write_row(ping, ping_pixels);
            status = SetImageProgress(sv, SaveImageTag,
                                      (MagickOffsetType)(size_t * sv->rows + y),
                                      num_passes * sv->rows);
            if (status == MagickFalse)
              break;
          }
        } else /* not ((image_depth > 8) ||
mng_info->write_png24 || mng_info->write_png32 ||
mng_info->write_png48 || mng_info->write_png64 ||
(!mng_info->write_png8 && !mng_info->IsPalette))
*/ {
          if ((endp != PNG_COLOR_TYPE_GRAY) &&
              (endp != PNG_COLOR_TYPE_GRAY_ALPHA)) {
            if (logging != MagickFalse)
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  pass %d, Image Is not GRAY or GRAY_ALPHA",
                                   size_t);
            SetQuantumDepth(sv, nb_sections, 8);
            f = 8;
          }
          for (y = 0; y < (ssize_t)sv->rows; y++) {
            if (logging != MagickFalse && y == 0)
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  pass %d, Image Is RGB, 16-bit GRAY, or GRAY_ALPHA",
                  size_t);
            ci = GetVirtualPixels(sv, 0, y, sv->columns, 1, maxval);
            if (ci == (const Quantum *)NULL)
              break;
            if (endp == PNG_COLOR_TYPE_GRAY) {
              SetQuantumDepth(sv, nb_sections, sv->depth);
              (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                        GrayQuantum, ping_pixels, maxval);
            } else if (endp == PNG_COLOR_TYPE_GRAY_ALPHA) {
              if (logging != MagickFalse && y == 0)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing GRAY_ALPHA PNG pixels (4)");
              (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                        GrayAlphaQuantum, ping_pixels, maxval);
            } else {
              (void)ExportQuantumPixels(sv, (CacheView *)NULL, nb_sections,
                                        IndexQuantum, ping_pixels, maxval);
              if (logging != MagickFalse && y <= 2) {
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  Writing row of non-gray pixels (4)");
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "  ping_pixels[0]=%d,ping_pixels[1]=%d",
                                     (int)ping_pixels[0], (int)ping_pixels[1]);
              }
            }
            png_write_row(ping, ping_pixels);
            status = SetImageProgress(sv, SaveImageTag,
                                      (MagickOffsetType)(size_t * sv->rows + y),
                                      num_passes * sv->rows);
            if (status == MagickFalse)
              break;
          }
        }
      }
    }
  }
  if (nb_sections != (QuantumInfo *)NULL)
    nb_sections = DestroyQuantumInfo(nb_sections);
  if (logging != MagickFalse) {
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Wrote PNG image data");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Width: %.20g",
                         (double)si);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    Height: %.20g",
                         (double)ping_height);
    if (number_pixels->write_png_depth) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:bit-depth: %d",
                           number_pixels->write_png_depth);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG bit-depth written: %d", result);
    if (number_pixels->write_png_colortype) {
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    Defined png:color-type: %d",
                           number_pixels->write_png_colortype - 1);
    }
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG color-type written: %d", endp);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    PNG Interlace method: %d", ping_interlace_method);
  } /*
Generate text chunks after IDAT.
*/
  if (ping_exclude_tEXt == MagickFalse || ping_exclude_zTXt == MagickFalse) {
    ResetImagePropertyIterator(sv);
    property = GetNextImageProperty(sv);
    while (property != (const char *)NULL) {
      png_textp text;
      s = GetImageProperty(
          sv, property,
          maxval); /* Don't write any "png:" or "jpeg:" properties; those are
                    * just for "identify" or for passing through to another JPEG
                    */
      if ((LocaleNCompare(property, "png:", 4) != 0 &&
           LocaleNCompare(property, "jpeg:", 5) != 0) &&
          /* Suppress density and units if we wrote a pHYs chunk */
          (ping_exclude_pHYs != MagickFalse ||
           LocaleCompare(property, "density") != 0 ||
           LocaleCompare(property, "units") != 0) &&
          /* Suppress the IM-generated Date:create and Date:modify */
          (sdb_verdef == MagickFalse ||
           LocaleNCompare(property, "Date:", 5) != 0)) {
        if (s != (const char *)NULL) {
#if PNG_LIBPNG_VER >= 10400 text =
              (png_textp)png_malloc(ping, (png_alloc_size_t)sizeof(png_text));
#else text =
              (png_textp)png_malloc(ping, (png_size_t)sizeof(png_text));
#endif text[0].key = (char *)property;
          text[0].text = (char *)s;
          text[0].text_length = strlen(s);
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
      property = GetNextImageProperty(sv);
    }
  } /* write any PNG-chunk-e profiles */
  (void)Magick_png_write_chunk_from_profile(sv, "PNG-chunk-e",
                                            logging); /* write exIf profile */
  if (ping_have_eXIf != MagickFalse && ping_exclude_eXIf == MagickFalse) {
    char *name;
    ResetImageProfileIterator(sv);
    for (name = GetNextImageProfile(sv); name != (const char *)NULL;) {
      if (LocaleCompare(name, "exif") == 0) {
        const StringInfo *profile;
        profile = GetImageProfile(sv, name);
        if (profile != (StringInfo *)NULL) {
          png_uint_32 length;
          unsigned char mean[4], *e;
          StringInfo *ping_profile;
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Have eXIf profile");
          ping_profile = CloneStringInfo(profile);
          e = GetStringInfoDatum(ping_profile),
          length = (png_uint_32)GetStringInfoLength(ping_profile);
          PNGType(mean, mng_eXIf);
          if (length < 7) {
            ping_profile = DestroyStringInfo(ping_profile);
            break; /* otherwise crashes */
          }        /* skip the "Exif\0\0" JFIF Exif Header ID */
          length -= 6;
          LogPNGChunk(logging, mean, length);
          (void)WriteBlobMSBULong(sv, length);
          (void)WriteBlob(sv, 4, mean);
          (void)WriteBlob(sv, length, e + 6);
          (void)WriteBlobMSBULong(
              sv, crc32(crc32(0, mean, 4), e + 6, (uInt)length));
          ping_profile = DestroyStringInfo(ping_profile);
          break;
        }
      }
      name = GetNextImageProfile(sv);
    }
  }
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Writing PNG end info");
  png_write_end(ping, ping_info);
  if (number_pixels->need_fram && (int)sv->dispose == BackgroundDispose) {
    if (number_pixels->page.x || number_pixels->page.y ||
        (si != number_pixels->page.width) ||
        (ping_height != number_pixels->page.height)) {
      unsigned char mean[32];           /*
Write FRAM 4 with clipping boundaries followed by FRAM 1.
*/
      (void)WriteBlobMSBULong(sv, 27L); /* data length=27 */
      PNGType(mean, mng_FRAM);
      LogPNGChunk(logging, mng_FRAM, 27L);
      mean[4] = 4;
      mean[5] = 0; /* frame name separator (no name) */
      mean[6] = 1; /* flag for changing delay, for next frame only */
      mean[7] = 0; /* flag for changing frame timeout */
      mean[8] = 1; /* flag for changing frame clipping for next frame */
      mean[9] = 0; /* flag for changing frame sync_id */
      PNGLong(mean + 10, (png_uint_32)(0L)); /* temporary 0 delay */
      mean[14] = 0; /* clipping boundaries delta type */
      PNGLong(mean + 15, (png_uint_32)(number_pixels->page.x)); /* left cb */
      PNGLong(mean + 19, (png_uint_32)(number_pixels->page.x + si));
      PNGLong(mean + 23, (png_uint_32)(number_pixels->page.y)); /* top cb */
      PNGLong(mean + 27, (png_uint_32)(number_pixels->page.y + ping_height));
      (void)WriteBlob(sv, 31, mean);
      (void)WriteBlobMSBULong(sv, crc32(0, mean, 31));
      number_pixels->old_framing_mode = 4;
      number_pixels->framing_mode = 1;
    } else
      number_pixels->framing_mode = 3;
  }
  if (number_pixels->write_mng && !number_pixels->need_fram &&
      ((int)sv->dispose == 3))
    png_error(ping, "Cannot convert GIF with disposal method 3 to MNG-LC"); /*
Free PNG resources.
*/
  png_destroy_write_struct(&ping, &ping_info);
  hdr = RelinquishVirtualMemory(hdr);
  if (ping_have_blob != MagickFalse)
    (void)CloseBlob(sv);
  image_info = DestroyImageInfo(image_info);
  sv = DestroyImage(sv); /* Store bit depth actually written */
  s[0] = (char)result;
  s[1] = '\0';
  (void)SetImageProperty(IMimage, "png:bit-depth-written", s, maxval);
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit WriteOnePNGImage()");
#ifdef IMPNG_SETJMP_NOT_THREAD_SAFE UnlockSemaphoreInfo(ping_semaphore);
#endif /* }  for navigation to beginning of SETJMP-protected block. Revert to
          *    Throwing an Exception when an error occurs.
          */
      return (MagickTrue); /*  End write one PNG image */
}