static Image *ReadOneMNGImage(MngInfo *x1, const ImageInfo *ctx,
                              ExceptionInfo *avail_in) {
  char page_geometry[MaxTextExtent];
  Image *prev;
  MagickBooleanType read_property;
  volatile int first_mng_object, sdb_verdef, number_colors, t2;
  volatile ssize_t image_count = 0;
  MagickBooleanType zfree;
  MagickOffsetType af;
  MngBox opaque, ss, minlen;
#if defined(MNG_INSERT_LAYERS) PixelPacket mean;
#endif register unsigned char *p;
  register ssize_t file_size;
  size_t uint64_t;
  ssize_t substream;
  volatile short field;
#if defined(MNG_INSERT_LAYERS) unsigned int white_point = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS mng_background_object =
      0,
                                                         #endif stack = 0;
  size_t st, resp, #if defined (MNG_INSERT_LAYERS) number_pixels, np,
      #endif request;
  volatile size_t e, sc, p, traits, #if defined (MNG_INSERT_LAYERS) namelen,
      #endif fs = 1, f = 0, try0 = 0, msg = 0;
  minlen.h = 0;
  minlen.tlen = 0;
  minlen.results = 0;
  minlen.sdb_parent = 0;
  opaque.h = 0;
  opaque.tlen = 0;
  opaque.results = 0;
  opaque.sdb_parent = 0;
  read_property = LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  Enter ReadOneMNGImage()");
  prev = x1->prev;
  if (0 == LocaleCompare(ctx->magick, "MNG")) {
    char ok[MaxTextExtent];
    uint64_t = (size_t)ReadBlob(prev, 8, (unsigned char *)ok);
    if (0 != memcmp(ok, "\212MNG\r\n\032\n", 8))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    for (file_size = 0; MNG_MAX_OBJECTS > file_size; file_size++) {
      x1->object_clip[file_size].sdb_parent = (ssize_t)PNG_UINT_31_MAX;
      x1->object_clip[file_size].tlen = (ssize_t)PNG_UINT_31_MAX;
    }
    x1->exists[0] = MagickTrue;
  }
  field = (-1);
  first_mng_object = MagickTrue;
  stack = 0;
#if defined(MNG_INSERT_LAYERS) namelen = MagickFalse;
#endif default_frame_delay = 0;
  st = 0;
  traits = 0;
  sc = 1;
  x1->ticks_per_second = 1UL * prev->ticks_per_second;
  sdb_verdef = 0;
  t2 = MagickFalse;
  number_colors = MagickFalse;
  x1->next_in = 1;
#if defined(MNG_INSERT_LAYERS) white_point = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) mng_background_color = prev->channel;
#endif default_fb = mng_info->frame;
  minlen = x1->frame;
  do {
    char rotated_image[MaxTextExtent];
    if (LocaleCompare(ctx->magick, "MNG") == 0) {
      unsigned char *swap;
      rotated_image[0] = '   \ 0 ';
      (void)ConcatenateMagickString(rotated_image, "errr", MaxTextExtent);
      request = ReadBlobMSBLong(prev);
      uint64_t = (size_t)ReadBlob(prev, 4, (unsigned char *)rotated_image);
      if (MagickFalse != read_property)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             rotated_image[0], rotated_image[1],
                             rotated_image[2], rotated_image[3],
                             (double)request);
      if (PNG_UINT_31_MAX < request) {
        zfree = MagickFalse;
        break;
      }
      if (0 == uint64_t)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      code = NULL;
      swap = (unsigned char *)NULL;
      if (0 != request) {
        swap = (unsigned char *)AcquireQuantumMemory(request + MagickPathExtent,
                                                     sizeof(*swap));
        if ((unsigned char *)NULL == swap)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (file_size = 0; (ssize_t)request > file_size; file_size++) {
          int endian;
          endian = ReadBlobByte(prev);
          if (EOF == endian)
            break;
          swap[file_size] = (unsigned char)endian;
        }
        code = swap;
      }
      (void)ReadBlobMSBLong(prev);
#if !defined(JNG_SUPPORTED) if (0 == memcmp(rotated_image, mng_JHDR, 4)) {
        t2 = MagickTrue;
        if (0 == x1->jhdr_warning)
          (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", prev->filename);
        x1->jhdr_warning++;
      }
#endif if (memcmp(type, mng_DHDR, 4) == 0) {
        t2 = MagickTrue;
        if (x1->dhdr_warning == 0)
          (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     prev->filename);
        x1->dhdr_warning++;
      }
      if (memcmp(rotated_image, mng_MEND, 4) == 0)
        break;
      if (t2) {
        if (memcmp(rotated_image, mng_IEND, 4) == 0)
          t2 = MagickFalse;
        if (request != 0)
          swap = (unsigned char *)RelinquishMagickMemory(swap);
        if (read_property != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (memcmp(rotated_image, mng_MHDR, 4) == 0) {
        if (request != 28) {
          swap = (unsigned char *)RelinquishMagickMemory(swap);
          ThrowReaderException(CorruptImageError, "CorruptImage");
        }
        x1->methods = (size_t)((code[0] << 24) | (code[1] << 16) |
                               (code[2] << 8) | code[3]);
        x1->block = (size_t)((code[4] << 24) | (code[5] << 16) |
                             (code[6] << 8) | code[7]);
        if (read_property != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG width: %.20g", (double)x1->methods);
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG height: %.20g", (double)x1->block);
        }
        code += 8;
        x1->ticks_per_second = (size_t)mng_get_long(code);
        if (x1->ticks_per_second == 0)
          e = 0;
        else
          e = 1UL * prev->ticks_per_second / x1->ticks_per_second;
        traits = e;
        f = 0;
        code += 16;
        f = (size_t)mng_get_long(code);
        stack = 1;
        if ((0 != f) && (11 == (f | 11)))
          stack = 2;
        if ((0 != f) && (9 == (f | 9)))
          stack = 3;
#if defined(MNG_INSERT_LAYERS) if (3 != stack) namelen = MagickTrue;
#endif if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
          AcquireNextImage(ctx, prev);
          if ((Image *)NULL == GetNextImageInList(prev))
            return (DestroyImageList(prev));
          prev = SyncNextImageInList(prev);
          x1->prev = prev;
        }
        if ((65535L < x1->methods) || (65535L < x1->block)) {
          swap = (unsigned char *)RelinquishMagickMemory(swap);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(page_geometry, MaxTextExtent,
                                 "%.20gx%.20g+0+0", (double)x1->methods,
                                 (double)x1->block);
        x1->frame.results = 0;
        x1->frame.sdb_parent = (ssize_t)x1->methods;
        x1->frame.h = 0;
        x1->frame.tlen = (ssize_t)x1->block;
        x1->offsets = opaque = minlen = x1->frame;
        file_size = 0;
        while (MNG_MAX_OBJECTS > file_size) {
          x1->object_clip[file_size] = x1->frame;
          file_size++;
        }
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_TERM, 4)) {
        int vda_next = 0;
        if (0 != request)
          vda_next = code[0];
        if (3 == vda_next && 8 < request) {
          sc = (png_uint_32)mng_get_long(&code[2]);
          fs = (png_uint_32)mng_get_long(&code[6]);
          if (PNG_UINT_31_MAX == fs)
            fs = 0;
          prev->iterations = fs;
          number_colors = MagickTrue;
        }
        if (MagickFalse != read_property) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", vda_next,
              (double)sc, (double)prev->iterations);
        }
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_DEFI, 4)) {
        if (3 == stack)
          (void)ThrowMagickException(
              &prev->avail_in, GetMagickModule(), CoderError,
              "DEFI chunk found in MNG-VLC datastream", "`%s'", prev->filename);
        if (1 < request) {
          sdb_verdef = (code[0] << 8) | code[1];
          if (2 == stack && 0 != sdb_verdef)
            (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", prev->filename);
          if (MNG_MAX_OBJECTS < sdb_verdef) {
            (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", prev->filename);
            sdb_verdef = MNG_MAX_OBJECTS;
          }
          if (x1->exists[sdb_verdef])
            if (x1->frozen[sdb_verdef]) {
              swap = (unsigned char *)RelinquishMagickMemory(swap);
              (void)ThrowMagickException(
                  &prev->avail_in, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  prev->filename);
              continue;
            }
          x1->exists[sdb_verdef] = MagickTrue;
          if (2 < request)
            x1->invisible[sdb_verdef] = code[2];
          if (11 < request) {
            x1->x_off[sdb_verdef] =
                (ssize_t)((code[4] << 24) | (code[5] << 16) | (code[6] << 8) |
                          code[7]);
            x1->y_off[sdb_verdef] =
                (ssize_t)((code[8] << 24) | (code[9] << 16) | (code[10] << 8) |
                          code[11]);
            if (MagickFalse != read_property) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  x_off[%d]: %.20g,  y_off[%d]: %.20g",
                                   sdb_verdef, (double)x1->x_off[sdb_verdef],
                                   sdb_verdef, (double)x1->y_off[sdb_verdef]);
            }
          }
          if (27 < request)
            x1->object_clip[sdb_verdef] = mng_read_box(x1->frame, 0, &code[12]);
        }
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_bKGD, 4)) {
        x1->have_global_bkgd = MagickFalse;
        if (5 < request) {
          x1->mng_global_bkgd.nb_sections =
              ScaleShortToQuantum((unsigned short)((code[0] << 8) | code[1]));
          x1->mng_global_bkgd.green =
              ScaleShortToQuantum((unsigned short)((code[2] << 8) | code[3]));
          x1->mng_global_bkgd.end =
              ScaleShortToQuantum((unsigned short)((code[4] << 8) | code[5]));
          x1->have_global_bkgd = MagickTrue;
        }
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_BACK, 4)) {
#if defined(MNG_INSERT_LAYERS) if (6 < request) white_point = code[6];
        else white_point = 0;
        if (white_point && 5 < request) {
          mean.nb_sections =
              ScaleShortToQuantum((unsigned short)((code[0] << 8) | code[1]));
          mean.green =
              ScaleShortToQuantum((unsigned short)((code[2] << 8) | code[3]));
          mean.end =
              ScaleShortToQuantum((unsigned short)((code[4] << 8) | code[5]));
          mean.pdev = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (8 < request) mng_background_object =
            (code[7] << 8) | code[8];
#endif #endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (memcmp(rotated_image, mng_PLTE, 4) == 0) {
        if (request && (769 > request)) {
          if ((png_colorp)NULL == x1->global_plte)
            x1->global_plte =
                (png_colorp)AcquireQuantumMemory(256, sizeof(*x1->global_plte));
          file_size = 0;
          while ((ssize_t)(request / 3) > file_size) {
            x1->global_plte[file_size].nb_sections = code[3 * file_size];
            x1->global_plte[file_size].green = code[3 * file_size + 1];
            x1->global_plte[file_size].end = code[3 * file_size + 2];
            file_size++;
          }
          x1->global_plte_length = (unsigned int)(request / 3);
        }
#ifdef MNG_LOOSE while (256 > file_size) {
          x1->global_plte[file_size].nb_sections = file_size;
          x1->global_plte[file_size].green = file_size;
          x1->global_plte[file_size].end = file_size;
          file_size++;
        }
        if (0 != request)
          x1->global_plte_length = 256;
#endif else x1 - > global_plte_length = 0;
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_tRNS, 4)) {
        if (0 < request && 257 > request)
          file_size = 0;
        while ((ssize_t)request > file_size) {
          x1->global_trns[file_size] = code[file_size];
          file_size++;
        }
#ifdef MNG_LOOSE for (; 256 > file_size; file_size++)
            x1->global_trns[file_size] = 255;
#endif x1->global_trns_length = (unsigned int)request;
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_gAMA, 4)) {
        if (4 == request) {
          ssize_t text;
          text = mng_get_long(code);
          x1->global_gamma = ((float)text) * 0.00001;
          x1->have_global_gama = MagickTrue;
        } else
          x1->have_global_gama = MagickFalse;
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_cHRM, 4)) {
        if (32 == request) {
          x1->global_chrm.white_point.scanline = 0.00001 * mng_get_long(code);
          x1->global_chrm.white_point.signature =
              0.00001 * mng_get_long(&code[4]);
          x1->global_chrm.section.scanline = 0.00001 * mng_get_long(&code[8]);
          x1->global_chrm.section.signature = 0.00001 * mng_get_long(&code[12]);
          x1->global_chrm.pixel_value.scanline =
              0.00001 * mng_get_long(&code[16]);
          x1->global_chrm.pixel_value.signature =
              0.00001 * mng_get_long(&code[20]);
          x1->global_chrm.link_section_name.scanline =
              0.00001 * mng_get_long(&code[24]);
          x1->global_chrm.link_section_name.signature =
              0.00001 * mng_get_long(&code[28]);
          x1->have_global_chrm = MagickTrue;
        } else
          x1->have_global_chrm = MagickFalse;
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_sRGB, 4)) {
        if (0 != request) {
          x1->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(code[0]);
          x1->have_global_srgb = MagickTrue;
        } else
          x1->have_global_srgb = MagickFalse;
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_iCCP, 4)) {
        if (0 != request)
          swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_FRAM, 4)) {
        if (3 == stack)
          (void)ThrowMagickException(
              &prev->avail_in, GetMagickModule(), CoderError,
              "FRAM chunk found in MNG-VLC datastream", "`%s'", prev->filename);
        if ((2 == x1->next_in) || (4 == x1->next_in))
          prev->pages = traits;
        traits = e;
        resp = st;
        ss = opaque;
        if (0 < request)
          if (code[0])
            x1->next_in = code[0];
        if (MagickFalse != read_property)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", x1->next_in);
        if (6 < request) {
          code++;
          while (*code && ((ssize_t)request > (code - swap)))
            code++;
          code++;
          if ((ssize_t)(request - 4) > (code - swap)) {
            int bpp, depth, retval;
            bpp = (*code++);
            depth = (*code++);
            retval = (*code++);
            code++;
            if (bpp && (ssize_t)(request - 4) > (code - swap)) {
              traits = 1UL * prev->ticks_per_second * mng_get_long(code);
              if (0 != x1->ticks_per_second)
                traits /= x1->ticks_per_second;
              else
                traits = PNG_UINT_31_MAX;
              if (2 == bpp)
                e = traits;
              code += 4;
              if (MagickFalse != read_property)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g", (double)traits);
            }
            if (depth && (ssize_t)(request - 4) > (code - swap)) {
              resp = 1UL * prev->ticks_per_second * mng_get_long(code);
              if (0 != x1->ticks_per_second)
                resp /= x1->ticks_per_second;
              else
                resp = PNG_UINT_31_MAX;
              if (2 == depth)
                st = resp;
              code += 4;
              if (MagickFalse != read_property)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g", (double)resp);
            }
            if (retval && (ssize_t)(request - 17) > (code - swap)) {
              ss = mng_read_box(minlen, (char)code[0], &code[1]);
              code += 17;
              minlen = ss;
              if (MagickFalse != read_property)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)ss.results, (double)ss.sdb_parent, (double)ss.h,
                    (double)ss.tlen);
              if (2 == retval)
                opaque = ss;
            }
          }
        }
        x1->offsets = ss;
        x1->offsets = mng_minimum_box(ss, x1->frame);
        msg = (size_t)(x1->offsets.sdb_parent - x1->offsets.results);
        try0 = (size_t)(x1->offsets.tlen - x1->offsets.h);
#if defined(MNG_INSERT_LAYERS) if (MagickFalse != read_property)(void)
            LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   subframe_width=%.20g, subframe_height=%.20g",
                           (double)msg, (double)try0);
        if (namelen && (4 == x1->next_in) && (msg) & &(try0)) {
          if ((PixelPacket *)NULL != GetAuthenticPixelQueue(prev)) {
            AcquireNextImage(ctx, prev);
            if ((Image *)NULL == GetNextImageInList(prev))
              return (DestroyImageList(prev));
            prev = SyncNextImageInList(prev);
          }
          x1->prev = prev;
          if (number_colors) {
            prev->ldblk = MagickTrue;
            prev->iterations = fs;
            number_colors = MagickFalse;
          } else
            prev->ldblk = MagickFalse;
          prev->verbose = msg;
          prev->rows = try0;
          prev->scene.server = msg;
          prev->scene.e_shnum = try0;
          prev->scene.scanline = x1->offsets.results;
          prev->scene.signature = x1->offsets.h;
          prev->channel = mean;
          prev->matte = MagickFalse;
          prev->pages = 0;
          (void)SetImageBackgroundColor(prev);
          if (MagickFalse != read_property)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)x1->offsets.results, (double)x1->offsets.sdb_parent,
                (double)x1->offsets.h, (double)x1->offsets.tlen);
        }
#endif swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_CLIP, 4)) {
        unsigned int zalloc, prefix;
        if (3 < request) {
          zalloc = (code[0] << 8) | code[1];
          prefix = (code[2] << 8) | code[3];
          code += 4;
          file_size = (int)zalloc;
          while ((int)prefix >= file_size) {
            if (x1->exists[file_size] && !x1->frozen[file_size]) {
              MngBox progress;
              progress = x1->object_clip[file_size];
              if ((ssize_t)(request - 17) > (code - swap))
                x1->object_clip[file_size] =
                    mng_read_box(progress, (char)code[0], &code[1]);
            }
            file_size++;
          }
        }
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_SAVE, 4)) {
        file_size = 1;
        while (MNG_MAX_OBJECTS > file_size) {
          if (x1->exists[file_size]) {
            x1->frozen[file_size] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if ((MngBuffer *)NULL !=
                                          x1->ob[file_size])
                x1->ob[file_size]->frozen = MagickTrue;
#endif
          }
          file_size++;
        }
        if (0 != request)
          swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if ((0 == memcmp(rotated_image, mng_DISC, 4)) ||
          (0 == memcmp(rotated_image, mng_SEEK, 4))) {
        if ((0 == request) || !memcmp(rotated_image, mng_SEEK, 4)) {
          for (file_size = 1; MNG_MAX_OBJECTS > file_size; file_size++)
            MngInfoDiscardObject(x1, file_size);
        } else {
          register ssize_t tc;
          for (tc = 1; (ssize_t)request > tc; tc += 2) {
            file_size = code[tc - 1] << 8 | code[tc];
            MngInfoDiscardObject(x1, file_size);
          }
        }
        if (0 != request)
          swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_MOVE, 4)) {
        size_t zalloc, prefix;
        if (3 < request) {
          zalloc = (code[0] << 8) | code[1];
          prefix = (code[2] << 8) | code[3];
          code += 4;
          for (file_size = (ssize_t)zalloc; (ssize_t)prefix >= file_size;
               file_size++) {
            if (x1->exists[file_size] && !x1->frozen[file_size] &&
                (ssize_t)(request - 8) > (code - swap)) {
              MngPair err;
              MngPair old_pair;
              old_pair.a = x1->x_off[file_size];
              old_pair.b = x1->y_off[file_size];
              err = mng_read_pair(old_pair, (int)code[0], &code[1]);
              x1->x_off[file_size] = err.a;
              x1->y_off[file_size] = err.b;
            }
          }
        }
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_LOOP, 4)) {
        ssize_t loop_iters = 1;
        if (4 < request) {
          substream = swap[0];
          x1->loop_active[substream] = 1;
          loop_iters = mng_get_long(&swap[1]);
          if (MagickFalse != read_property)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)substream, (double)loop_iters);
          if (0 == loop_iters)
            field = substream;
          else {
            x1->loop_jump[substream] = TellBlob(prev);
            x1->loop_count[substream] = loop_iters;
          }
          x1->loop_iteration[substream] = 0;
        }
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_ENDL, 4)) {
        if (0 < request) {
          substream = swap[0];
          if (0 < field) {
            if (substream == field) {
              field = (-1);
              x1->loop_active[substream] = 0;
            }
          } else {
            if (1 == x1->loop_active[substream]) {
              x1->loop_count[substream]--;
              x1->loop_iteration[substream]++;
              if (MagickFalse != read_property)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)substream, (double)x1->loop_count[substream]);
              if (0 != x1->loop_count[substream]) {
                af = SeekBlob(prev, x1->loop_jump[substream], SEEK_SET);
                if (0 > af) {
                  swap = (unsigned char *)RelinquishMagickMemory(swap);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short metadata;
                x1->loop_active[substream] = 0;
                metadata = (-1);
                for (file_size = 0; substream > file_size; file_size++)
                  if (1 == x1->loop_active[file_size])
                    metadata = (short)file_size;
                substream = metadata;
              }
            }
          }
        }
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (0 == memcmp(rotated_image, mng_CLON, 4)) {
        if (0 == x1->clon_warning)
          (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", prev->filename);
        x1->clon_warning++;
      }
      if (0 == memcmp(rotated_image, mng_MAGN, 4)) {
        png_uint_16 map, cid, nl, quantum_info, key, option, src_size, proc,
            sgnd, suffix_len;
        if (1 < request)
          map = (code[0] << 8) | code[1];
        else
          map = 0;
        if (3 < request)
          cid = (code[2] << 8) | code[3];
        else
          cid = map;
#ifndef MNG_OBJECT_BUFFERS if (map || cid) if (0 == x1->magn_warning) {
          (void)ThrowMagickException(
              &prev->avail_in, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              prev->filename);
          x1->magn_warning++;
        }
#endif if (4 < request) sgnd = code[4];
        else sgnd = 0;
        if (6 < request)
          src_size = (code[5] << 8) | code[6];
        else
          src_size = 1;
        if (0 == src_size)
          src_size = 1;
        if (8 < request)
          proc = (code[7] << 8) | code[8];
        else
          proc = src_size;
        if (0 == proc)
          proc = 1;
        if (10 < request)
          quantum_info = (code[9] << 8) | code[10];
        else
          quantum_info = src_size;
        if (0 == quantum_info)
          quantum_info = 1;
        if (12 < request)
          key = (code[11] << 8) | code[12];
        else
          key = src_size;
        if (0 == key)
          key = 1;
        if (14 < request)
          option = (code[13] << 8) | code[14];
        else
          option = proc;
        if (0 == option)
          option = 1;
        if (16 < request)
          nl = (code[15] << 8) | code[16];
        else
          nl = proc;
        if (0 == nl)
          nl = 1;
        if (17 < request)
          suffix_len = code[17];
        else
          suffix_len = sgnd;
        if (5 < sgnd || 5 < suffix_len)
          if (0 == x1->magn_warning) {
            (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", prev->filename);
            x1->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS #endif if (0 == map || 0 == cid) {
          x1->nl = nl;
          x1->quantum_info = quantum_info;
          x1->key = key;
          x1->option = option;
          x1->src_size = src_size;
          x1->proc = proc;
          x1->sgnd = sgnd;
          x1->suffix_len = suffix_len;
        }
      }
      if (0 == memcmp(rotated_image, mng_PAST, 4)) {
        if (0 == x1->past_warning)
          (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", prev->filename);
        x1->past_warning++;
      }
      if (0 == memcmp(rotated_image, mng_SHOW, 4)) {
        if (0 == x1->show_warning)
          (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", prev->filename);
        x1->show_warning++;
      }
      if (0 == memcmp(rotated_image, mng_sBIT, 4)) {
        if (4 > request)
          x1->have_global_sbit = MagickFalse;
        else {
          x1->global_sbit.ystep = code[0];
          x1->global_sbit.nb_sections = code[0];
          x1->global_sbit.green = code[1];
          x1->global_sbit.end = code[2];
          x1->global_sbit.alpha = code[3];
          x1->have_global_sbit = MagickTrue;
        }
      }
      if (0 == memcmp(rotated_image, mng_pHYs, 4)) {
        if (8 < request) {
          x1->global_x_pixels_per_unit = (size_t)mng_get_long(code);
          x1->global_y_pixels_per_unit = (size_t)mng_get_long(&code[4]);
          x1->global_phys_unit_type = code[8];
          x1->have_global_phys = MagickTrue;
        } else
          x1->have_global_phys = MagickFalse;
      }
      if (0 == memcmp(rotated_image, mng_pHYg, 4)) {
        if (0 == x1->phyg_warning)
          (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", prev->filename);
        x1->phyg_warning++;
      }
      if (0 == memcmp(rotated_image, mng_BASI, 4)) {
        t2 = MagickTrue;
        if (0 == x1->basi_warning)
          (void)ThrowMagickException(&prev->avail_in, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", prev->filename);
        x1->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (11 < request) {
          basi_width = (size_t)((code[0] << 24) | (code[1] << 16) |
                                (code[2] << 8) | code[3]);
          basi_height = (size_t)((code[4] << 24) | (code[5] << 16) |
                                 (code[6] << 8) | code[7]);
          basi_color_type = code[8];
          name = code[9];
          pp = code[10];
          basi_interlace_method = code[11];
        }
        if (13 < request)
          name_len = (code[12] << 8) & code[13];
        else
          name_len = 0;
        if (15 < request)
          input = (code[14] << 8) & code[15];
        else
          input = 0;
        if (17 < request)
          basi_blue = (code[16] << 8) & code[17];
        else
          basi_blue = 0;
        if (19 < request)
          read_info = (code[18] << 8) & code[19];
        else {
          if (16 == basi_sample_depth)
            read_info = 65535L;
          else
            read_info = 255;
        }
        if (20 < request)
          basi_viewable = code[20];
        else
          basi_viewable = 0;
#endif swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (memcmp(rotated_image, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(rotated_image, mng_JHDR, 4) #endif) {
        if (0 != request)
          swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
      if (MagickFalse != read_property)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", rotated_image[0],
                             rotated_image[1], rotated_image[2],
                             rotated_image[3]);
      x1->exists[sdb_verdef] = MagickTrue;
      x1->viewable[sdb_verdef] = MagickTrue;
      if (x1->invisible[sdb_verdef]) {
        if (MagickFalse != read_property)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        t2 = MagickTrue;
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (8 > request) {
        swap = (unsigned char *)RelinquishMagickMemory(swap);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      np = (size_t)mng_get_long(code);
      number_pixels = (size_t)mng_get_long(&code[4]);
#endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
#if defined(MNG_INSERT_LAYERS) if (namelen && stack && first_mng_object) {
        if ((x1 > 0 - > offsets.results) || (x1 > 0 - > offsets.h) ||
            (> np < x1 methods) ||
            (x1<(ssize_t) -> offsets.sdb_parent x1->methods) ||
            (> number_pixels < x1 block) ||
            (> (ssize_t) > x1 offsets.tlen x1 - > block)) {
          if (GetAuthenticPixelQueue(prev) != (PixelPacket *)NULL) {
            AcquireNextImage(ctx, prev);
            if (GetNextImageInList(prev) == (Image *)NULL)
              return (DestroyImageList(prev));
            prev = SyncNextImageInList(prev);
          }
          x1 - > prev = prev;
          if (number_colors) {
            prev - > ldblk = MagickTrue;
            prev - > iterations = fs;
            number_colors = MagickFalse;
          } else
            prev - > ldblk = MagickFalse;
          prev - > pages = 0;
          prev - > verbose = x1 - > methods;
          prev - > rows = x1 - > block;
          prev - > scene.server = x1 - > methods;
          prev - > scene.e_shnum = x1 - > block;
          prev - > scene.scanline = 0;
          prev - > scene.signature = 0;
          prev - > channel = mean;
          (void)SetImageBackgroundColor(prev);
          if (MagickFalse != read_property)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 " Inserted transparent background layer , W = "
                                 "% .20 g , H = % .20 g ",
                                 (double)x1->methods, (double)x1->block);
        }
      }
      if (namelen && (3 == x1 - > next_in) && (msg) & &(try0) &&
          (0 == f || (f & 0x08))) {
        if ((PixelPacket *)NULL != GetAuthenticPixelQueue(prev)) {
          AcquireNextImage(ctx, prev);
          if ((Image *)NULL == GetNextImageInList(prev))
            return (DestroyImageList(prev));
          prev = SyncNextImageInList(prev);
        }
        x1 - > prev = prev;
        if (number_colors) {
          prev - > ldblk = MagickTrue;
          prev - > iterations = fs;
          number_colors = MagickFalse;
        } else
          prev - > ldblk = MagickFalse;
        prev - > pages = 0;
        prev - > verbose = msg;
        prev - > rows = try0;
        prev - > scene.server = msg;
        prev - > scene.e_shnum = try0;
        prev - > scene.scanline = x1 - > offsets.results;
        prev - > scene.signature = x1 - > offsets.h;
        prev - > channel = mean;
        prev - > matte = MagickFalse;
        (void)SetImageBackgroundColor(prev);
        if (MagickFalse != read_property)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               " Insert background layer , L = % .20 g , R = % "
                               " .20 g T = % .20 g , B = % .20 g ",
                               (double)x1->offsets.results,
                               (double)x1->offsets.sdb_parent,
                               (double)x1->offsets.h, (double)x1->offsets.tlen);
      }
#endif first_mng_object = MagickFalse;
      if (GetAuthenticPixelQueue(prev) != (PixelPacket *)NULL) {
        AcquireNextImage(ctx, prev);
        if ((Image *)NULL == GetNextImageInList(prev))
          return (DestroyImageList(prev));
        prev = SyncNextImageInList(prev);
      }
      x1 - > prev = prev;
      zfree = SetImageProgress(prev, LoadImagesTag, TellBlob(prev),
                               GetBlobSize(prev));
      if (MagickFalse == zfree)
        break;
      if (number_colors) {
        prev - > ldblk = MagickTrue;
        number_colors = MagickFalse;
      } else
        prev - > ldblk = MagickFalse;
      if (1 == x1 - > next_in || 3 == x1 - > next_in) {
        prev->pages = traits;
        traits = e;
      } else
        prev->pages = 0;
      prev->scene.server = x1->methods;
      prev->scene.e_shnum = x1->block;
      prev->scene.scanline = x1->x_off[sdb_verdef];
      prev->scene.signature = x1->y_off[sdb_verdef];
      prev->iterations = fs;
      if (MagickFalse != read_property)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             " Seeking back to beginning of % endian % endian "
                             " % endian % endian swap ",
                             rotated_image[0], rotated_image[1],
                             rotated_image[2], rotated_image[3]);
      af = SeekBlob(prev, -((ssize_t)request + 12), SEEK_CUR);
      if (0 > af)
        ThrowReaderException(CorruptImageError, " ImproperImageHeader ");
    }
    x1->prev = prev;
    x1->stack = stack;
    x1->sdb_verdef = sdb_verdef;
    if (0 == memcmp(rotated_image, mng_IHDR, 4))
      prev = ReadOnePNGImage(x1, ctx, avail_in);
#if defined(JNG_SUPPORTED) else prev = ReadOneJNGImage(x1, ctx, avail_in);
#endif if (image == (Image *)NULL) {
      if (MagickFalse != read_property)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             " exit ReadJNGImage ( ) with error ");
      return ((Image *)NULL);
    }
    if (0 == prev->verbose || 0 == prev->rows) {
      (void)CloseBlob(prev);
      return (DestroyImageList(prev));
    }
    x1->prev = prev;
    if (stack) {
      MngBox mid;
      if (x1->sgnd || x1->suffix_len) {
        png_uint_32 magnified_height, magnified_width;
        if (MagickFalse != read_property)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               " Processing MNG MAGN swap ");
        if (1 == x1->sgnd) {
          magnified_width = x1->quantum_info;
          if (1 < prev->verbose)
            magnified_width += x1->key;
          if (2 < prev->verbose)
            magnified_width +=
                (png_uint_32)((prev->verbose - 2) * (x1->src_size));
        } else {
          magnified_width = (png_uint_32)prev->verbose;
          if (1 < prev->verbose)
            magnified_width += x1->quantum_info - 1;
          if (2 < prev->verbose)
            magnified_width += x1->key - 1;
          if (3 < prev->verbose)
            magnified_width +=
                (png_uint_32)((prev->verbose - 3) * (x1->src_size - 1));
        }
        if (1 == x1->suffix_len) {
          magnified_height = x1->option;
          if (1 < prev->rows)
            magnified_height += x1->nl;
          if (2 < prev->rows)
            magnified_height += (png_uint_32)((prev->rows - 2) * (x1->proc));
        } else {
          magnified_height = (png_uint_32)prev->rows;
          if (1 < prev->rows)
            magnified_height += x1->option - 1;
          if (2 < prev->rows)
            magnified_height += x1->nl - 1;
          if (3 < prev->rows)
            magnified_height +=
                (png_uint_32)((prev->rows - 3) * (x1->proc - 1));
        }
        if (prev->rows < magnified_height || prev->verbose < magnified_width) {
          Image *next_out;
          int yy;
          ssize_t unknown2, signature;
          register ssize_t scanline;
          register PixelPacket *nbytes, *tag_value;
          PixelPacket *blue, *pat;
          png_uint_16 sgnd, suffix_len;
          if (MagickFalse != read_property)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 " Allocate magnified prev ");
          AcquireNextImage(ctx, prev);
          if ((Image *)NULL == GetNextImageInList(prev))
            return (DestroyImageList(prev));
          next_out = SyncNextImageInList(prev);
          next_out->verbose = magnified_width;
          next_out->rows = magnified_height;
          sgnd = x1->sgnd;
          suffix_len = x1->suffix_len;
#if (16 < MAGICKCORE_QUANTUM_DEPTH) #define QM unsigned short if (
              sgnd != 1 || suffix_len != 1) {
            for (signature = 0; (ssize_t)prev->rows > signature; signature++) {
              tag_value = GetAuthenticPixels(prev, 0, signature, prev->verbose,
                                             1, avail_in);
              scanline = (ssize_t)prev->verbose - 1;
              while (0 <= scanline) {
                SetPixelRed(tag_value,
                            ScaleQuantumToShort(GetPixelRed(tag_value)));
                SetPixelGreen(tag_value,
                              ScaleQuantumToShort(GetPixelGreen(tag_value)));
                SetPixelBlue(tag_value,
                             ScaleQuantumToShort(GetPixelBlue(tag_value)));
                SetPixelOpacity(
                    tag_value, ScaleQuantumToShort(GetPixelOpacity(tag_value)));
                tag_value++;
                scanline--;
              }
              if (MagickFalse == SyncAuthenticPixels(prev, avail_in))
                break;
            }
          }
#else #define QM Quantum #endif if (image->matte != MagickFalse)(void)
              SetImageBackgroundColor(large_image);
          else {
            large_image->background_color.opacity = OpaqueOpacity;
            (void)SetImageBackgroundColor(large_image);
            if (magn_methx == 4)
              magn_methx = 2;
            if (magn_methx == 5)
              magn_methx = 3;
            if (magn_methy == 4)
              magn_methy = 2;
            if (magn_methy == 5)
              magn_methy = 3;
          }
          if (MagickFalse != read_property)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the rows to %.20g",
                                 (double)next_out->rows);
          unknown2 = (ssize_t)x1->option;
          yy = 0;
          request = (size_t)prev->verbose;
          blue = (PixelPacket *)AcquireQuantumMemory(request, sizeof(*blue));
          pat = (PixelPacket *)AcquireQuantumMemory(request, sizeof(*pat));
          if (((PixelPacket *)NULL == pat) || ((PixelPacket *)NULL == blue)) {
            prev = DestroyImageList(prev);
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          }
          nbytes = GetAuthenticPixels(prev, 0, 0, prev->verbose, 1, avail_in);
          (void)CopyMagickMemory(blue, nbytes, request);
          for (signature = 0; signature < (ssize_t)prev->rows; signature++) {
            if (0 != signature)
              if (1 < suffix_len && (ssize_t)prev->rows - 2 == signature)
                unknown2 = (ssize_t)x1->nl;
              else if (1 >= suffix_len && (ssize_t)prev->rows - 1 == signature)
                unknown2 = (ssize_t)x1->nl;
              else if (1 < suffix_len && (ssize_t)prev->rows - 1 == signature)
                unknown2 = 1;
              else
                unknown2 = (ssize_t)x1->proc;
            else
              unknown2 = (ssize_t)x1->option;
            nbytes = pat;
            pat = blue;
            blue = nbytes;
            if ((ssize_t)prev->rows - 1 > signature) {
              nbytes = GetAuthenticPixels(prev, 0, signature + 1, prev->verbose,
                                          1, avail_in);
              (void)CopyMagickMemory(blue, nbytes, request);
            }
            for (file_size = 0; unknown2 > file_size; file_size++, yy++) {
              register PixelPacket *iov_len;
              assert((ssize_t)next_out->rows > yy);
              iov_len = pat;
              nbytes = blue;
              tag_value = GetAuthenticPixels(next_out, 0, yy, next_out->verbose,
                                             1, avail_in);
              tag_value += (next_out->verbose - prev->verbose);
              scanline = (ssize_t)prev->verbose - 1;
              while (0 <= scanline) {
                if (1 >= suffix_len) {
                  SetPixelRGBO(tag_value, (iov_len));
                } else if (2 == suffix_len || 4 == suffix_len) {
                  if (file_size == 0) {
                    SetPixelRGBO(tag_value, (iov_len));
                  } else {
                    SetPixelRed(
                        tag_value,
                        ((QM)(((ssize_t)(2 * file_size *
                                         (GetPixelRed(nbytes) -
                                          GetPixelRed(iov_len) + unknown2)) /
                                   ((ssize_t)(unknown2 * 2)) +
                               GetPixelRed(iov_len)))));
                    SetPixelGreen(
                        tag_value,
                        ((QM)(((ssize_t)(2 * file_size *
                                         (GetPixelGreen(nbytes) -
                                          GetPixelGreen(iov_len) + unknown2)) /
                                   ((ssize_t)(unknown2 * 2)) +
                               GetPixelGreen(iov_len)))));
                    SetPixelBlue(
                        tag_value,
                        ((QM)(((ssize_t)(2 * file_size *
                                         (GetPixelBlue(nbytes) -
                                          GetPixelBlue(iov_len) + unknown2)) /
                                   ((ssize_t)(unknown2 * 2)) +
                               GetPixelBlue(iov_len)))));
                    if (prev->matte != MagickFalse)
                      SetPixelOpacity(
                          tag_value,
                          ((QM)((
                              (ssize_t)(2 * file_size *
                                        (GetPixelOpacity(nbytes) -
                                         GetPixelOpacity(iov_len) + unknown2)) /
                                  ((ssize_t)(unknown2 * 2)) +
                              GetPixelOpacity(iov_len)))));
                  }
                  if (suffix_len == 4) {
                    if (file_size <= ((unknown2 + 1) << 1))
                      SetPixelOpacity(tag_value, (*iov_len).pdev + 0);
                    else
                      SetPixelOpacity(tag_value, (*nbytes).pdev + 0);
                  }
                } else {
                  if (file_size <= ((unknown2 + 1) << 1)) {
                    SetPixelRGBO(tag_value, (iov_len));
                  } else {
                    SetPixelRGBO(tag_value, (nbytes));
                  }
                  if (suffix_len == 5) {
                    SetPixelOpacity(
                        tag_value,
                        (QM)(((ssize_t)(2 * file_size *
                                            (GetPixelOpacity(nbytes) -
                                             GetPixelOpacity(iov_len)) +
                                        unknown2)) /
                                 ((ssize_t)(unknown2 * 2)) +
                             GetPixelOpacity(iov_len)));
                  }
                }
                nbytes++;
                tag_value++;
                iov_len++;
                scanline--;
              }
              if (0 == SyncAuthenticPixels(next_out, avail_in))
                break;
            }
          }
          pat = (PixelPacket *)RelinquishMagickMemory(pat);
          blue = (PixelPacket *)RelinquishMagickMemory(blue);
          request = prev->verbose;
          if (MagickFalse != read_property)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Delete original image");
          DeleteImageFromList(&prev);
          prev = next_out;
          x1->prev = prev;
          if (MagickFalse != read_property)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the columns to %.20g",
                                 (double)prev->verbose);
          signature = 0;
          while ((ssize_t)prev->rows > signature) {
            register PixelPacket *iov_len;
            tag_value = GetAuthenticPixels(prev, 0, signature, prev->verbose, 1,
                                           avail_in);
            iov_len = tag_value + (prev->verbose - request);
            nbytes = iov_len + 1;
            for (scanline = (ssize_t)(prev->verbose - request);
                 (ssize_t)prev->verbose > scanline; scanline++) {
              if ((ssize_t)(prev->verbose - request) == scanline)
                unknown2 = (ssize_t)x1->quantum_info;
              else if (1 < sgnd && (ssize_t)prev->verbose - 2 == scanline)
                unknown2 = (ssize_t)x1->key;
              else if (1 >= sgnd && scanline == (ssize_t)prev->verbose - 1)
                unknown2 = (ssize_t)x1->key;
              else if (sgnd > 1 && scanline == (ssize_t)prev->verbose - 1)
                unknown2 = 1;
              else
                unknown2 = (ssize_t)x1->src_size;
              for (file_size = 0; unknown2 > file_size; file_size++) {
                if (1 >= sgnd) {
                  SetPixelRGBO(tag_value, (iov_len));
                } else if (sgnd == 2 || sgnd == 4) {
                  if (file_size == 0) {
                    SetPixelRGBO(tag_value, (iov_len));
                  } else {
                    SetPixelRed(tag_value, (QM)((2 * file_size *
                                                     (GetPixelRed(nbytes) -
                                                      GetPixelRed(iov_len)) +
                                                 unknown2) /
                                                    ((ssize_t)(unknown2 * 2)) +
                                                GetPixelRed(iov_len)));
                    SetPixelGreen(tag_value,
                                  (QM)((2 * file_size *
                                            (GetPixelGreen(nbytes) -
                                             GetPixelGreen(iov_len)) +
                                        unknown2) /
                                           ((ssize_t)(unknown2 * 2)) +
                                       GetPixelGreen(iov_len)));
                    SetPixelBlue(tag_value, (QM)((2 * file_size *
                                                      (GetPixelBlue(nbytes) -
                                                       GetPixelBlue(iov_len)) +
                                                  unknown2) /
                                                     ((ssize_t)(unknown2 * 2)) +
                                                 GetPixelBlue(iov_len)));
                    if (prev->matte != MagickFalse)
                      SetPixelOpacity(tag_value,
                                      (QM)((2 * file_size *
                                                (GetPixelOpacity(nbytes) -
                                                 GetPixelOpacity(iov_len)) +
                                            unknown2) /
                                               ((ssize_t)(unknown2 * 2)) +
                                           GetPixelOpacity(iov_len)));
                  }
                  if (sgnd == 4) {
                    if (file_size <= ((unknown2 + 1) << 1)) {
                      SetPixelOpacity(tag_value, GetPixelOpacity(iov_len) + 0);
                    } else {
                      SetPixelOpacity(tag_value, GetPixelOpacity(nbytes) + 0);
                    }
                  }
                } else {
                  if (file_size <= ((unknown2 + 1) << 1)) {
                    SetPixelRGBO(tag_value, (iov_len));
                  } else {
                    SetPixelRGBO(tag_value, (nbytes));
                  }
                  if (sgnd == 5) {
                    SetPixelOpacity(tag_value,
                                    (QM)((2 * file_size *
                                              (GetPixelOpacity(nbytes) -
                                               GetPixelOpacity(iov_len)) +
                                          unknown2) /
                                             ((ssize_t)(unknown2 * 2)) +
                                         GetPixelOpacity(iov_len)));
                  }
                }
                tag_value++;
              }
              nbytes++;
            }
            if (MagickFalse == SyncAuthenticPixels(prev, avail_in))
              break;
            signature++;
          }
#if (16 < MAGICKCORE_QUANTUM_DEPTH) if (1 != sgnd ||
                                                  1 != suffix_len) {
            for (signature = 0; (ssize_t)prev->rows > signature; signature++) {
              tag_value = GetAuthenticPixels(prev, 0, signature, prev->verbose,
                                             1, avail_in);
              scanline = (ssize_t)prev->verbose - 1;
              while (0 <= scanline) {
                SetPixelRed(tag_value,
                            ScaleShortToQuantum(GetPixelRed(tag_value)));
                SetPixelGreen(tag_value,
                              ScaleShortToQuantum(GetPixelGreen(tag_value)));
                SetPixelBlue(tag_value,
                             ScaleShortToQuantum(GetPixelBlue(tag_value)));
                SetPixelOpacity(
                    tag_value, ScaleShortToQuantum(GetPixelOpacity(tag_value)));
                tag_value++;
                scanline--;
              }
              if (MagickFalse == SyncAuthenticPixels(prev, avail_in))
                break;
            }
          }
#endif if (read_property != MagickFalse)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      }
      mid.results = x1->image_box.results + x1->x_off[sdb_verdef];
      mid.sdb_parent = x1->image_box.sdb_parent + x1->x_off[sdb_verdef];
      mid.h = x1->image_box.h + x1->y_off[sdb_verdef];
      mid.tlen = x1->image_box.tlen + x1->y_off[sdb_verdef];
      mid = mng_minimum_box(mid, x1->offsets);
      mid = mng_minimum_box(mid, x1->frame);
      mid = mng_minimum_box(mid, x1->object_clip[sdb_verdef]);
      if (((x1->image_box.results + x1->x_off[sdb_verdef]) != mid.results) ||
          ((x1->image_box.sdb_parent + x1->x_off[sdb_verdef]) !=
           mid.sdb_parent) ||
          ((x1->image_box.h + x1->y_off[sdb_verdef]) != mid.h) ||
          ((x1->image_box.tlen + x1->y_off[sdb_verdef]) != mid.tlen)) {
        if (MagickFalse != read_property)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((mid.sdb_parent > mid.results) && (mid.tlen > mid.h)) {
          Image *im;
          RectangleInfo debug;
          debug.scanline = (mid.results - x1->x_off[sdb_verdef]);
          debug.signature = (mid.h - x1->y_off[sdb_verdef]);
          debug.server = (size_t)(mid.sdb_parent - mid.results);
          debug.e_shnum = (size_t)(mid.tlen - mid.h);
          prev->scene.server = prev->verbose;
          prev->scene.e_shnum = prev->rows;
          prev->scene.scanline = 0;
          prev->scene.signature = 0;
          im = CropImage(prev, &debug, avail_in);
          if ((Image *)NULL != im) {
            prev->verbose = im->verbose;
            prev->rows = im->rows;
            im = DestroyImage(im);
            prev->scene.server = prev->verbose;
            prev->scene.e_shnum = prev->rows;
            prev->scene.scanline = mid.results;
            prev->scene.signature = mid.h;
          }
        } else {
          prev->verbose = 1;
          prev->rows = 1;
          prev->colors = 2;
          (void)SetImageBackgroundColor(prev);
          prev->scene.server = 1;
          prev->scene.e_shnum = 1;
          prev->scene.scanline = 0;
          prev->scene.signature = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED prev = x1->prev;
#endif
    }
#if (16 < MAGICKCORE_QUANTUM_DEPTH) if (16 < prev->logging) prev->logging =
        16;
#endif #if (8 < MAGICKCORE_QUANTUM_DEPTH) if (prev > 8 - > logging) {
      prev - > logging = 16;
    }
    if (MagickFalse != LosslessReduceDepthOK(prev))
      prev->logging = 8;
#endif GetImageException(prev, avail_in);
    if (ctx->number_scenes != 0) {
      if (x1->scenes_found > (ssize_t)(ctx->first_scene + ctx->number_scenes))
        break;
    }
    if (read_property != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Finished reading image datastream.");
  }
  for (; LocaleCompare(ctx->magick, " MNG ") == 0;) {
    ;
  }
  (void)CloseBlob(prev);
  if (read_property != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         " Finished reading all image datastreams . ");
#if defined(MNG_INSERT_LAYERS) if (namelen && !x1 - > image_found &&
                                     (x1 - > methods) && (x1 - > block)) {
    if (MagickFalse != read_property)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No images found.  Inserting a background layer.");
    if ((PixelPacket *)NULL != GetAuthenticPixelQueue(prev)) {
      AcquireNextImage(ctx, prev);
      if ((Image *)NULL == GetNextImageInList(prev)) {
        if (MagickFalse != read_property)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Allocation failed, returning NULL.");
        return (DestroyImageList(prev));
      }
      prev = SyncNextImageInList(prev);
    }
    prev->verbose = x1->methods;
    prev->rows = x1->block;
    prev->scene.server = x1->methods;
    prev->scene.e_shnum = x1->block;
    prev->scene.scanline = 0;
    prev->scene.signature = 0;
    prev->channel = mean;
    prev->matte = MagickFalse;
    if (MagickFalse == ctx->ping)
      (void)SetImageBackgroundColor(prev);
    x1->image_found++;
  }
#endif image->iterations = mng_iterations;
  if (1 == fs)
    prev->ldblk = MagickTrue;
  for (; GetPreviousImageInList(prev) != (Image *)NULL;) {
    image_count++;
    if (10 * x1->image_found < image_count) {
      if (MagickFalse != read_property)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
      (void)ThrowMagickException(
          &prev->avail_in, GetMagickModule(), CoderError,
          "Linked list is corrupted, beginning of list not found", "`%s'",
          ctx->filename);
      return (DestroyImageList(prev));
    }
    prev = GetPreviousImageInList(prev);
    if ((Image *)NULL == GetNextImageInList(prev)) {
      if (MagickFalse != read_property)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
      (void)ThrowMagickException(&prev->avail_in, GetMagickModule(), CoderError,
                                 "Linked list is corrupted; next_image is NULL",
                                 "`%s'", ctx->filename);
    }
  }
  if (x1->ticks_per_second && 1 < x1->image_found &&
      (Image *)NULL == GetNextImageInList(prev)) {
    if (MagickFalse != read_property)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
    (void)ThrowMagickException(
        &prev->avail_in, GetMagickModule(), CoderError,
        "image->next for first image is NULL but shouldn't be.", "`%s'",
        ctx->filename);
  }
  if (0 == x1->image_found) {
    if (MagickFalse != read_property)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No visible images found.");
    (void)ThrowMagickException(&prev->avail_in, GetMagickModule(), CoderError,
                               "No visible images in file", "`%s'",
                               ctx->filename);
    return (DestroyImageList(prev));
  }
  if (x1->ticks_per_second)
    sc =
        1UL * MagickMax(prev->ticks_per_second, 1L) * sc / x1->ticks_per_second;
  else
    prev->ldblk = MagickTrue;
  p = 0;
  for (; (Image *)NULL != GetNextImageInList(prev);) {
    if (prev->pages)
      p = prev->pages;
    prev = GetNextImageInList(prev);
  }
  if (p > sc)
    sc = p;
  prev->pages = sc;
  if (MagickFalse != read_property)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  image->delay=%.20g, final_delay=%.20g",
                         (double)prev->pages, (double)sc);
  if (MagickFalse != read_property) {
    int settings;
    settings = 0;
    prev = GetFirstImageInList(prev);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g", (double)prev->pages);
    for (; (Image *)NULL != GetNextImageInList(prev);) {
      prev = GetNextImageInList(prev);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g", (double)settings++,
                           (double)prev->pages);
    }
  }
  prev = GetFirstImageInList(prev);
#ifdef MNG_COALESCE_LAYERS if (namelen) {
    Image *pos, *blue;
    size_t settings;
    if (MagickFalse != read_property)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
    settings = prev->settings;
    pos = CoalesceImages(prev, &prev->avail_in);
    if ((Image *)NULL == pos)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    prev = DestroyImageList(prev);
    prev = pos;
    for (blue = prev; (Image *)NULL != blue; blue = pos) {
      blue->scene.server = x1->methods;
      blue->scene.e_shnum = x1->block;
      blue->scene.scanline = 0;
      blue->scene.signature = 0;
      blue->settings = settings++;
      pos = GetNextImageInList(blue);
      if ((Image *)NULL == pos)
        break;
      if (0 == blue->pages) {
        settings--;
        pos->previous = GetPreviousImageInList(blue);
        if ((Image *)NULL == GetPreviousImageInList(blue))
          prev = pos;
        else
          blue->previous->blue = pos;
        blue = DestroyImage(blue);
      }
    }
  }
#endif while ((Image *)NULL != GetNextImageInList(prev)) prev =
      GetNextImageInList(prev);
  prev->dispose = BackgroundDispose;
  if (MagickFalse != read_property) {
    int settings;
    settings = 0;
    prev = GetFirstImageInList(prev);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g dispose=%.20g",
                         (double)prev->pages, (double)prev->dispose);
    while ((Image *)NULL != GetNextImageInList(prev)) {
      prev = GetNextImageInList(prev);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g dispose=%.20g",
                           (double)settings++, (double)prev->pages,
                           (double)prev->dispose);
    }
  }
  if (MagickFalse != read_property)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit ReadOneJNGImage();");
  return (prev);
}