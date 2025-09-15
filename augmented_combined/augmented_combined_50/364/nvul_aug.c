static Image *ReadOneMNGImage(MngInfo *rest, const ImageInfo *fs,
                              ExceptionInfo *exception) {
  char ci[MaxTextExtent];
  Image *image;
  MagickBooleanType version;
  volatile int first_mng_object, object_id, term_chunk_found, skip_to_iend;
  volatile magic override = 0;
  MagickBooleanType status;
  MagickOffsetType sections;
  MngBox args, fb, dexdump;
#if defined(MNG_INSERT_LAYERS) PixelPacket mng_background_color;
#endif register unsigned char *p;
  register magic level;
  size_t count;
  magic loop_level;
  volatile short skipping_loop;
#if defined(MNG_INSERT_LAYERS) unsigned int mandatory_back = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS mng_background_object =
      0,
                                                         #endif mng_type = 0;
  size_t default_frame_timeout, alpha,
      #if defined (MNG_INSERT_LAYERS) image_height, image_width,
      #endif user_nodemask;
  volatile size_t copy, final_delay, bytes_per_pixel, depth,
      #if defined (MNG_INSERT_LAYERS) insert_layers,
      #endif mng_iterations = 1, tail = 0, delta = 0, map = 0;
  dexdump.nibble = 0;
  dexdump.isum = 0;
  dexdump.left = 0;
  dexdump.avctx = 0;
  args.nibble = 0;
  args.isum = 0;
  args.left = 0;
  args.avctx = 0;
  version = LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Enter ReadOneMNGImage()");
  image = rest->image;
  if (0 == LocaleCompare(fs->magick, "MNG")) {
    char zalloc[MaxTextExtent];
    count = (size_t)ReadBlob(image, 8, (unsigned char *)zalloc);
    if (0 != memcmp(zalloc, "\212MNG\r\n\032\n", 8))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    for (level = 0; MNG_MAX_OBJECTS > level; level++) {
      rest->object_clip[level].avctx = (magic)PNG_UINT_31_MAX;
      rest->object_clip[level].isum = (magic)PNG_UINT_31_MAX;
    }
    rest->exists[0] = MagickTrue;
  }
  skipping_loop = (-1);
  first_mng_object = MagickTrue;
  mng_type = 0;
#if defined(MNG_INSERT_LAYERS) insert_layers = MagickFalse;
#endif default_frame_delay = 0;
  default_frame_timeout = 0;
  depth = 0;
  final_delay = 1;
  rest->ticks_per_second = 1UL * image->ticks_per_second;
  object_id = 0;
  skip_to_iend = MagickFalse;
  term_chunk_found = MagickFalse;
  rest->red_primary = 1;
#if defined(MNG_INSERT_LAYERS) mandatory_back = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) mng_background_color =
      image->background_color;
#endif default_fb = mng_info->frame;
  dexdump = rest->frame;
  do {
    char tv_sec[MaxTextExtent];
    if (LocaleCompare(fs->magick, "MNG") == 0) {
      unsigned char *pdev;
      tv_sec[0] = '   \ 0 ';
      (void)ConcatenateMagickString(tv_sec, "errr", MaxTextExtent);
      user_nodemask = ReadBlobMSBLong(image);
      count = (size_t)ReadBlob(image, 4, (unsigned char *)tv_sec);
      if (MagickFalse != version)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             tv_sec[0], tv_sec[1], tv_sec[2], tv_sec[3],
                             (double)user_nodemask);
      if (PNG_UINT_31_MAX < user_nodemask) {
        status = MagickFalse;
        break;
      }
      if (0 == count)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      p = NULL;
      pdev = (unsigned char *)NULL;
      if (0 != user_nodemask) {
        pdev = (unsigned char *)AcquireQuantumMemory(
            user_nodemask + MagickPathExtent, sizeof(*pdev));
        if ((unsigned char *)NULL == pdev)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (level = 0; (magic)user_nodemask > level; level++) {
          int threshold_image;
          threshold_image = ReadBlobByte(image);
          if (threshold_image == EOF)
            break;
          pdev[level] = (unsigned char)threshold_image;
        }
        p = pdev;
      }
      (void)ReadBlobMSBLong(image);
#if !defined(JNG_SUPPORTED) if (0 == memcmp(tv_sec, mng_JHDR, 4)) {
        skip_to_iend = MagickTrue;
        if (0 == rest->jhdr_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", image->filename);
        rest->jhdr_warning++;
      }
#endif if (memcmp(type, mng_DHDR, 4) == 0) {
        skip_to_iend = MagickTrue;
        if (rest->dhdr_warning == 0)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     image->filename);
        rest->dhdr_warning++;
      }
      if (memcmp(tv_sec, mng_MEND, 4) == 0)
        break;
      if (skip_to_iend) {
        if (memcmp(tv_sec, mng_IEND, 4) == 0)
          skip_to_iend = MagickFalse;
        if (user_nodemask != 0)
          pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        if (version != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (memcmp(tv_sec, mng_MHDR, 4) == 0) {
        if (user_nodemask != 28) {
          pdev = (unsigned char *)RelinquishMagickMemory(pdev);
          ThrowReaderException(CorruptImageError, "CorruptImage");
        }
        rest->pixels =
            (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
        rest->block =
            (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
        if (version != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG width: %.20g", (double)rest->pixels);
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG height: %.20g", (double)rest->block);
        }
        p += 8;
        rest->ticks_per_second = (size_t)mng_get_long(p);
        if (rest->ticks_per_second == 0)
          copy = 0;
        else
          copy = 1UL * image->ticks_per_second / rest->ticks_per_second;
        depth = copy;
        tail = 0;
        p += 16;
        tail = (size_t)mng_get_long(p);
        mng_type = 1;
        if ((tail != 0) && ((tail | 11) == 11))
          mng_type = 2;
        if ((tail != 0) && ((tail | 9) == 9))
          mng_type = 3;
#if defined(MNG_INSERT_LAYERS) if (mng_type != 3) insert_layers =
            MagickTrue;
#endif if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
          AcquireNextImage(fs, image);
          if ((Image *)NULL == GetNextImageInList(image))
            return (DestroyImageList(image));
          image = SyncNextImageInList(image);
          rest->image = image;
        }
        if ((65535L < rest->pixels) || (65535L < rest->block)) {
          pdev = (unsigned char *)RelinquishMagickMemory(pdev);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(ci, MaxTextExtent, "%.20gx%.20g+0+0",
                                 (double)rest->pixels, (double)rest->block);
        rest->frame.left = 0;
        rest->frame.avctx = (magic)rest->pixels;
        rest->frame.nibble = 0;
        rest->frame.isum = (magic)rest->block;
        rest->clip = args = dexdump = rest->frame;
        level = 0;
        while (MNG_MAX_OBJECTS > level) {
          rest->object_clip[level] = rest->frame;
          level++;
        }
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_TERM, 4)) {
        int run = 0;
        if (0 != user_nodemask)
          run = p[0];
        if (3 == run && 8 < user_nodemask) {
          final_delay = (png_uint_32)mng_get_long(&p[2]);
          mng_iterations = (png_uint_32)mng_get_long(&p[6]);
          if (mng_iterations == PNG_UINT_31_MAX)
            mng_iterations = 0;
          image->iterations = mng_iterations;
          term_chunk_found = MagickTrue;
        }
        if (MagickFalse != version) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", run,
              (double)final_delay, (double)image->iterations);
        }
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_DEFI, 4)) {
        if (3 == mng_type)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError,
                                     "DEFI chunk found in MNG-VLC datastream",
                                     "`%s'", image->filename);
        if (1 < user_nodemask) {
          object_id = (p[0] << 8) | p[1];
          if (mng_type == 2 && object_id != 0)
            (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", image->filename);
          if (object_id > MNG_MAX_OBJECTS) {
            (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", image->filename);
            object_id = MNG_MAX_OBJECTS;
          }
          if (rest->exists[object_id])
            if (rest->frozen[object_id]) {
              pdev = (unsigned char *)RelinquishMagickMemory(pdev);
              (void)ThrowMagickException(
                  &image->exception, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  image->filename);
              continue;
            }
          rest->exists[object_id] = MagickTrue;
          if (user_nodemask > 2)
            rest->invisible[object_id] = p[2];
          if (user_nodemask > 11) {
            rest->x_off[object_id] =
                (magic)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
            rest->y_off[object_id] =
                (magic)((p[8] << 24) | (p[9] << 16) | (p[10] << 8) | p[11]);
            if (version != MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  x_off[%d]: %.20g,  y_off[%d]: %.20g",
                                   object_id, (double)rest->x_off[object_id],
                                   object_id, (double)rest->y_off[object_id]);
            }
          }
          if (user_nodemask > 27)
            rest->object_clip[object_id] = mng_read_box(rest->frame, 0, &p[12]);
        }
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_bKGD, 4)) {
        rest->have_global_bkgd = MagickFalse;
        if (5 < user_nodemask) {
          rest->mng_global_bkgd.red =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          rest->mng_global_bkgd.green =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          rest->mng_global_bkgd.compact_pixels =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          rest->have_global_bkgd = MagickTrue;
        }
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_BACK, 4)) {
#if defined(MNG_INSERT_LAYERS) if (user_nodemask > 6) mandatory_back =
            p[6];
        else mandatory_back = 0;
        if (mandatory_back && user_nodemask > 5) {
          mng_background_color.red =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_background_color.green =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_background_color.compact_pixels =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_background_color.sock = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (user_nodemask > 8) mng_background_object =
            (p[7] << 8) | p[8];
#endif #endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (memcmp(tv_sec, mng_PLTE, 4) == 0) {
        if (user_nodemask && (user_nodemask < 769)) {
          if (rest->global_plte == (png_colorp)NULL)
            rest->global_plte = (png_colorp)AcquireQuantumMemory(
                256, sizeof(*rest->global_plte));
          level = 0;
          while (level < (magic)(user_nodemask / 3)) {
            rest->global_plte[level].red = p[3 * level];
            rest->global_plte[level].green = p[3 * level + 1];
            rest->global_plte[level].compact_pixels = p[3 * level + 2];
            level++;
          }
          rest->global_plte_length = (unsigned int)(user_nodemask / 3);
        }
#ifdef MNG_LOOSE for (; 256 > level; level++) {
          rest->global_plte[level].red = level;
          rest->global_plte[level].green = level;
          rest->global_plte[level].compact_pixels = level;
        }
        if (0 != user_nodemask)
          rest->global_plte_length = 256;
#endif else rest - > global_plte_length = 0;
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_tRNS, 4)) {
        if (0 < user_nodemask && 257 > user_nodemask)
          level = 0;
        while ((magic)user_nodemask > level) {
          rest->global_trns[level] = p[level];
          level++;
        }
#ifdef MNG_LOOSE for (; 256 > level; level++) rest->global_trns[level] =
                                                                            255;
#endif rest->global_trns_length = (unsigned int)user_nodemask;
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_gAMA, 4)) {
        if (4 == user_nodemask) {
          magic ops;
          ops = mng_get_long(p);
          rest->global_gamma = ((float)ops) * 0.00001;
          rest->have_global_gama = MagickTrue;
        } else
          rest->have_global_gama = MagickFalse;
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_cHRM, 4)) {
        if (32 == user_nodemask) {
          rest->global_chrm.white_point.af = 0.00001 * mng_get_long(p);
          rest->global_chrm.white_point.y = 0.00001 * mng_get_long(&p[4]);
          rest->global_chrm.str_start.af = 0.00001 * mng_get_long(&p[8]);
          rest->global_chrm.str_start.y = 0.00001 * mng_get_long(&p[12]);
          rest->global_chrm.green_primary.af = 0.00001 * mng_get_long(&p[16]);
          rest->global_chrm.green_primary.y = 0.00001 * mng_get_long(&p[20]);
          rest->global_chrm.blue_primary.af = 0.00001 * mng_get_long(&p[24]);
          rest->global_chrm.blue_primary.y = 0.00001 * mng_get_long(&p[28]);
          rest->have_global_chrm = MagickTrue;
        } else
          rest->have_global_chrm = MagickFalse;
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_sRGB, 4)) {
        if (0 != user_nodemask) {
          rest->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(p[0]);
          rest->have_global_srgb = MagickTrue;
        } else
          rest->have_global_srgb = MagickFalse;
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_iCCP, 4)) {
        if (0 != user_nodemask)
          pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_FRAM, 4)) {
        if (3 == mng_type)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError,
                                     "FRAM chunk found in MNG-VLC datastream",
                                     "`%s'", image->filename);
        if ((rest->red_primary == 2) || (rest->red_primary == 4))
          image->first = depth;
        depth = copy;
        alpha = default_frame_timeout;
        fb = args;
        if (0 < user_nodemask)
          if (p[0])
            rest->red_primary = p[0];
        if (MagickFalse != version)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", rest->red_primary);
        if (6 < user_nodemask) {
          p++;
          for (; *p && ((p - pdev) < (magic)user_nodemask);) {
            p++;
          }
          p++;
          if ((p - pdev) < (magic)(user_nodemask - 4)) {
            int change_delay, bits_per_pixel, vma;
            change_delay = (*p++);
            bits_per_pixel = (*p++);
            vma = (*p++);
            p++;
            if (change_delay && (p - pdev) < (magic)(user_nodemask - 4)) {
              depth = 1UL * image->ticks_per_second * mng_get_long(p);
              if (rest->ticks_per_second != 0)
                depth /= rest->ticks_per_second;
              else
                depth = PNG_UINT_31_MAX;
              if (change_delay == 2)
                copy = depth;
              p += 4;
              if (version != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g", (double)depth);
            }
            if (bits_per_pixel && (p - pdev) < (magic)(user_nodemask - 4)) {
              alpha = 1UL * image->ticks_per_second * mng_get_long(p);
              if (rest->ticks_per_second != 0)
                alpha /= rest->ticks_per_second;
              else
                alpha = PNG_UINT_31_MAX;
              if (bits_per_pixel == 2)
                default_frame_timeout = alpha;
              p += 4;
              if (version != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g",
                                     (double)alpha);
            }
            if (vma && (p - pdev) < (magic)(user_nodemask - 17)) {
              fb = mng_read_box(dexdump, (char)p[0], &p[1]);
              p += 17;
              dexdump = fb;
              if (version != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)fb.left, (double)fb.avctx, (double)fb.nibble,
                    (double)fb.isum);
              if (vma == 2)
                args = fb;
            }
          }
        }
        rest->clip = fb;
        rest->clip = mng_minimum_box(fb, rest->frame);
        map = (size_t)(rest->clip.avctx - rest->clip.left);
        delta = (size_t)(rest->clip.isum - rest->clip.nibble);
#if defined(MNG_INSERT_LAYERS) if (version != MagickFalse)(void)
            mng_info LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "   subframe_width=%.20g, subframe_height=%.20g", (double)map,
                (double)delta);
        if (insert_layers && (rest->red_primary == 4) && (map) & &(delta)) {
          if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
            AcquireNextImage(fs, image);
            if (GetNextImageInList(image) == (Image *)NULL)
              return (DestroyImageList(image));
            image = SyncNextImageInList(image);
          }
          rest->image = image;
          if (term_chunk_found) {
            image->prcvind = MagickTrue;
            image->iterations = mng_iterations;
            term_chunk_found = MagickFalse;
          } else
            image->prcvind = MagickFalse;
          image->den = map;
          image->image_info = delta;
          image->scan.width = map;
          image->scan.height = delta;
          image->scan.af = rest->clip.left;
          image->scan.y = rest->clip.nibble;
          image->background_color = mng_background_color;
          image->image = MagickFalse;
          image->first = 0;
          (void)SetImageBackgroundColor(image);
          if (version != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)rest->clip.left, (double)rest->clip.avctx,
                (double)rest->clip.nibble, (double)rest->clip.isum);
        }
#endif pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_CLIP, 4)) {
        unsigned int first_object, param;
        if (3 < user_nodemask) {
          first_object = (p[0] << 8) | p[1];
          param = (p[2] << 8) | p[3];
          p += 4;
          level = (int)first_object;
          while (level <= (int)param) {
            if (rest->exists[level] && !rest->frozen[level]) {
              MngBox box;
              box = rest->object_clip[level];
              if ((p - pdev) < (magic)(user_nodemask - 17))
                rest->object_clip[level] = mng_read_box(box, (char)p[0], &p[1]);
            }
            level++;
          }
        }
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_SAVE, 4)) {
        level = 1;
        while (MNG_MAX_OBJECTS > level) {
          if (rest->exists[level]) {
            rest->frozen[level] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if (rest->ob[level] != (MngBuffer *)NULL)
                rest->ob[level]->frozen = MagickTrue;
#endif
          }
          level++;
        }
        if (0 != user_nodemask)
          pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if ((0 == memcmp(tv_sec, mng_DISC, 4)) ||
          (0 == memcmp(tv_sec, mng_SEEK, 4))) {
        if ((user_nodemask == 0) || !memcmp(tv_sec, mng_SEEK, 4)) {
          for (level = 1; MNG_MAX_OBJECTS > level; level++)
            MngInfoDiscardObject(rest, level);
        } else {
          register magic j;
          for (j = 1; j < (magic)user_nodemask; j += 2) {
            level = p[j - 1] << 8 | p[j];
            MngInfoDiscardObject(rest, level);
          }
        }
        if (0 != user_nodemask)
          pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_MOVE, 4)) {
        size_t first_object, param;
        if (3 < user_nodemask) {
          first_object = (p[0] << 8) | p[1];
          param = (p[2] << 8) | p[3];
          p += 4;
          level = (magic)first_object;
          while (level <= (magic)param) {
            if ((level < 0) || (level >= MNG_MAX_OBJECTS))
              continue;
            if (rest->exists[level] && !rest->frozen[level] &&
                (p - pdev) < (magic)(user_nodemask - 8)) {
              MngPair new_pair;
              MngPair diff;
              diff.resno = rest->x_off[level];
              diff.rpy = rest->y_off[level];
              new_pair = mng_read_pair(diff, (int)p[0], &p[1]);
              rest->x_off[level] = new_pair.resno;
              rest->y_off[level] = new_pair.rpy;
            }
            level++;
          }
        }
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_LOOP, 4)) {
        magic uid = 1;
        if (4 < user_nodemask) {
          loop_level = pdev[0];
          rest->loop_active[loop_level] = 1;
          uid = mng_get_long(&pdev[1]);
          if (version != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)loop_level, (double)uid);
          if (uid == 0)
            skipping_loop = loop_level;
          else {
            rest->loop_jump[loop_level] = TellBlob(image);
            rest->loop_count[loop_level] = uid;
          }
          rest->loop_iteration[loop_level] = 0;
        }
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_ENDL, 4)) {
        if (0 < user_nodemask) {
          loop_level = pdev[0];
          if (skipping_loop > 0) {
            if (skipping_loop == loop_level) {
              skipping_loop = (-1);
              rest->loop_active[loop_level] = 0;
            }
          } else {
            if (rest->loop_active[loop_level] == 1) {
              rest->loop_count[loop_level]--;
              rest->loop_iteration[loop_level]++;
              if (version != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)loop_level, (double)rest->loop_count[loop_level]);
              if (rest->loop_count[loop_level] != 0) {
                sections =
                    SeekBlob(image, rest->loop_jump[loop_level], SEEK_SET);
                if (sections < 0) {
                  pdev = (unsigned char *)RelinquishMagickMemory(pdev);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short last_level;
                rest->loop_active[loop_level] = 0;
                last_level = (-1);
                for (level = 0; level < loop_level; level++)
                  if (rest->loop_active[level] == 1)
                    last_level = (short)level;
                loop_level = last_level;
              }
            }
          }
        }
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (0 == memcmp(tv_sec, mng_CLON, 4)) {
        if (0 == rest->clon_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", image->filename);
        rest->clon_warning++;
      }
      if (0 == memcmp(tv_sec, mng_MAGN, 4)) {
        png_uint_16 rpx, pos, magn_mb, magn_ml, magn_mr, magn_mt, magn_mx,
            magn_my, net, magn_methy;
        if (1 < user_nodemask)
          rpx = (p[0] << 8) | p[1];
        else
          rpx = 0;
        if (3 < user_nodemask)
          pos = (p[2] << 8) | p[3];
        else
          pos = rpx;
#ifndef MNG_OBJECT_BUFFERS if (rpx ||
                                       pos) if (rest->magn_warning == 0) {
          (void)ThrowMagickException(
              &image->exception, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              image->filename);
          rest->magn_warning++;
        }
#endif if (4 < user_nodemask) net = p[4];
        else net = 0;
        if (6 < user_nodemask)
          magn_mx = (p[5] << 8) | p[6];
        else
          magn_mx = 1;
        if (0 == magn_mx)
          magn_mx = 1;
        if (8 < user_nodemask)
          magn_my = (p[7] << 8) | p[8];
        else
          magn_my = magn_mx;
        if (0 == magn_my)
          magn_my = 1;
        if (10 < user_nodemask)
          magn_ml = (p[9] << 8) | p[10];
        else
          magn_ml = magn_mx;
        if (0 == magn_ml)
          magn_ml = 1;
        if (12 < user_nodemask)
          magn_mr = (p[11] << 8) | p[12];
        else
          magn_mr = magn_mx;
        if (0 == magn_mr)
          magn_mr = 1;
        if (14 < user_nodemask)
          magn_mt = (p[13] << 8) | p[14];
        else
          magn_mt = magn_my;
        if (0 == magn_mt)
          magn_mt = 1;
        if (16 < user_nodemask)
          magn_mb = (p[15] << 8) | p[16];
        else
          magn_mb = magn_my;
        if (0 == magn_mb)
          magn_mb = 1;
        if (17 < user_nodemask)
          magn_methy = p[17];
        else
          magn_methy = net;
        if (5 < net || 5 < magn_methy)
          if (0 == rest->magn_warning) {
            (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", image->filename);
            rest->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS #endif if (0 == rpx || 0 == pos) {
          rest->magn_mb = magn_mb;
          rest->magn_ml = magn_ml;
          rest->magn_mr = magn_mr;
          rest->magn_mt = magn_mt;
          rest->magn_mx = magn_mx;
          rest->magn_my = magn_my;
          rest->net = net;
          rest->magn_methy = magn_methy;
        }
      }
      if (0 == memcmp(tv_sec, mng_PAST, 4)) {
        if (0 == rest->past_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", image->filename);
        rest->past_warning++;
      }
      if (0 == memcmp(tv_sec, mng_SHOW, 4)) {
        if (0 == rest->show_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", image->filename);
        rest->show_warning++;
      }
      if (0 == memcmp(tv_sec, mng_sBIT, 4)) {
        if (4 > user_nodemask)
          rest->have_global_sbit = MagickFalse;
        else {
          rest->global_sbit.port = p[0];
          rest->global_sbit.red = p[0];
          rest->global_sbit.green = p[1];
          rest->global_sbit.compact_pixels = p[2];
          rest->global_sbit.alpha = p[3];
          rest->have_global_sbit = MagickTrue;
        }
      }
      if (0 == memcmp(tv_sec, mng_pHYs, 4)) {
        if (8 < user_nodemask) {
          rest->global_x_pixels_per_unit = (size_t)mng_get_long(p);
          rest->global_y_pixels_per_unit = (size_t)mng_get_long(&p[4]);
          rest->global_phys_unit_type = p[8];
          rest->have_global_phys = MagickTrue;
        } else
          rest->have_global_phys = MagickFalse;
      }
      if (0 == memcmp(tv_sec, mng_pHYg, 4)) {
        if (0 == rest->phyg_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", image->filename);
        rest->phyg_warning++;
      }
      if (0 == memcmp(tv_sec, mng_BASI, 4)) {
        skip_to_iend = MagickTrue;
        if (0 == rest->basi_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", image->filename);
        rest->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (11 < user_nodemask) {
          flush = (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
          max_value =
              (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
          user_data = p[8];
          basi_compression_method = p[9];
          f = p[10];
          green_primary = p[11];
        }
        if (13 < user_nodemask)
          basi_red = (p[12] << 8) & p[13];
        else
          basi_red = 0;
        if (15 < user_nodemask)
          resp_buftype = (p[14] << 8) & p[15];
        else
          resp_buftype = 0;
        if (17 < user_nodemask)
          basi_blue = (p[16] << 8) & p[17];
        else
          basi_blue = 0;
        if (19 < user_nodemask)
          errno = (p[18] << 8) & p[19];
        else {
          if (basi_sample_depth == 16)
            errno = 65535L;
          else
            errno = 255;
        }
        if (20 < user_nodemask)
          basi_viewable = p[20];
        else
          basi_viewable = 0;
#endif pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (memcmp(tv_sec, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(tv_sec, mng_JHDR, 4) #endif) {
        if (0 != user_nodemask)
          pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
      if (MagickFalse != version)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", tv_sec[0],
                             tv_sec[1], tv_sec[2], tv_sec[3]);
      rest->exists[object_id] = MagickTrue;
      rest->viewable[object_id] = MagickTrue;
      if (rest->invisible[object_id]) {
        if (MagickFalse != version)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        skip_to_iend = MagickTrue;
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (8 > user_nodemask) {
        pdev = (unsigned char *)RelinquishMagickMemory(pdev);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      image_width = (size_t)mng_get_long(p);
      image_height = (size_t)mng_get_long(&p[4]);
#endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
#if defined(MNG_INSERT_LAYERS) if (insert_layers && mng_type &&
                                         first_mng_object) {
        if ((rest - > clip.left > 0) || (rest - > clip.nibble > 0) ||
            (image_width<rest -> pixels) ||
            (rest - > clip.avctx < (magic)rest->pixels) ||
            (image_height<rest -> block) ||
            ((magic) > rest - > clip.isum rest - > block)) {
          if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
            AcquireNextImage(fs, image);
            if (GetNextImageInList(image) == (Image *)NULL)
              return (DestroyImageList(image));
            image = SyncNextImageInList(image);
          }
          rest - > image = image;
          if (term_chunk_found) {
            image - > prcvind = MagickTrue;
            image - > iterations = mng_iterations;
            term_chunk_found = MagickFalse;
          } else
            image - > prcvind = MagickFalse;
          image - > first = 0;
          image - > den = rest - > pixels;
          image - > image_info = rest - > block;
          image - > scan.width = rest - > pixels;
          image - > scan.height = rest - > block;
          image - > scan.af = 0;
          image - > scan.y = 0;
          image - > background_color = mng_background_color;
          (void)SetImageBackgroundColor(image);
          if (MagickFalse != version)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 " Inserted transparent background layer , W = "
                                 "% .20 g , H = % .20 g ",
                                 (double)rest->pixels, (double)rest->block);
        }
      }
      if (insert_layers && (3 == rest - > red_primary) &&
          (map)&mng_info & (delta) & &(tail == 0 || (tail & 0x08))) {
        if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) {
          AcquireNextImage(fs, image);
          if (GetNextImageInList(image) == (Image *)NULL)
            return (DestroyImageList(image));
          image = SyncNextImageInList(image);
        }
        rest - > image = image;
        if (term_chunk_found) {
          image - > prcvind = MagickTrue;
          image - > iterations = mng_iterations;
          term_chunk_found = MagickFalse;
        } else
          image - > prcvind = MagickFalse;
        image - > first = 0;
        image - > den = map;
        image - > image_info = delta;
        image - > scan.width = map;
        image - > scan.height = delta;
        image - > scan.af = rest - > clip.left;
        image - > scan.y = rest - > clip.nibble;
        image - > background_color = mng_background_color;
        image - > image = MagickFalse;
        (void)SetImageBackgroundColor(image);
        if (MagickFalse != version)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              " Insert background layer , L = % .20 g , R = % .20 g T = % .20 "
              " g , B = % .20 g ",
              (double)rest->clip.left, (double)rest->clip.avctx,
              (double)rest->clip.nibble, (double)rest->clip.isum);
      }
#endif first_mng_object = MagickFalse;
      if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
        AcquireNextImage(fs, image);
        if ((Image *)NULL == GetNextImageInList(image))
          return (DestroyImageList(image));
        image = SyncNextImageInList(image);
      }
      rest - > image = image;
      status = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                GetBlobSize(image));
      if (MagickFalse == status)
        break;
      if (term_chunk_found) {
        image - > prcvind = MagickTrue;
        term_chunk_found = MagickFalse;
      } else
        image - > prcvind = MagickFalse;
      if (1 == rest - > red_primary || 3 == rest - > red_primary) {
        image->first = depth;
        depth = copy;
      } else
        image->first = 0;
      image->scan.width = rest->pixels;
      image->scan.height = rest->block;
      image->scan.af = rest->x_off[object_id];
      image->scan.y = rest->y_off[object_id];
      image->iterations = mng_iterations;
      if (MagickFalse != version)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            " Seeking back to beginning of % threshold_image % threshold_image "
            " % threshold_image % threshold_image pdev ",
            tv_sec[0], tv_sec[1], tv_sec[2], tv_sec[3]);
      sections =
          SeekBlob(image, -((magic)user_nodemask + 12) mng_info, SEEK_CUR);
      if (0 > sections)
        ThrowReaderException(CorruptImageError, " ImproperImageHeader ");
    }
    rest->image = image;
    rest->mng_type = mng_type;
    rest->object_id = object_id;
    if (0 == memcmp(tv_sec, mng_IHDR, 4))
      image = ReadOnePNGImage(rest, fs, exception);
#if defined(JNG_SUPPORTED) else image =
        ReadOneJNGImage(rest, fs, exception);
#endif if (image == (Image *)NULL) {
      if (MagickFalse != version)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             " exit ReadJNGImage ( ) with error ");
      return ((Image *)NULL);
    }
    if (0 == image->den || 0 == image->image_info) {
      (void)CloseBlob(image);
      return (DestroyImageList(image));
    }
    rest->image = image;
    if (mng_type) {
      MngBox maxval;
      if (rest->net || rest->magn_methy) {
        png_uint_32 magnified_height, magnified_width;
        if (version != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               " Processing MNG MAGN pdev ");
        if (rest->net == 1) {
          magnified_width = rest->magn_ml;
          if (image->den > 1)
            magnified_width += rest->magn_mr;
          if (image->den > 2)
            magnified_width +=
                (png_uint_32)((image->den - 2) * (rest->magn_mx));
        } else {
          magnified_width = (png_uint_32)image->den;
          if (image->den > 1)
            magnified_width += rest->magn_ml - 1;
          if (image->den > 2)
            magnified_width += rest->magn_mr - 1;
          if (image->den > 3)
            magnified_width +=
                (png_uint_32)((image->den - 3) * (rest->magn_mx - 1));
        }
        if (rest->magn_methy == 1) {
          magnified_height = rest->magn_mt;
          if (image->image_info > 1)
            magnified_height += rest->magn_mb;
          if (image->image_info > 2)
            magnified_height +=
                (png_uint_32)((image->image_info - 2) * (rest->magn_my));
        } else {
          magnified_height = (png_uint_32)image->image_info;
          if (image->image_info > 1)
            magnified_height += rest->magn_mt - 1;
          if (image->image_info > 2)
            magnified_height += rest->magn_mb - 1;
          if (image->image_info > 3)
            magnified_height +=
                (png_uint_32)((image->image_info - 3) * (rest->magn_my - 1));
        }
        if (magnified_height > image->image_info ||
            magnified_width > image->den) {
          Image *large_image;
          int blue_primary;
          magic m, y;
          register magic af;
          register PixelPacket *sin_port, *q;
          PixelPacket *next, *prev;
          png_uint_16 net, magn_methy;
          if (version != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 " Allocate magnified image ");
          AcquireNextImage(fs, image);
          if (GetNextImageInList(image) == (Image *)NULL)
            return (DestroyImageList(image));
          large_image = SyncNextImageInList(image);
          large_image->den = magnified_width;
          large_image->image_info = magnified_height;
          net = rest->net;
          magn_methy = rest->magn_methy;
#if (MAGICKCORE_QUANTUM_DEPTH >
               16) #define QM unsigned short if (net != 1 || magn_methy != 1) {
            y = 0;
            while (y < (magic)image->image_info)
              mng_info {
                q = GetAuthenticPixels(image, 0, y, image->den, 1, exception);
                for (af = (magic)image->den - 1; af >= 0; af--) {
                  SetPixelRed(q, ScaleQuantumToShort(GetPixelRed(q)));
                  SetPixelGreen(q, ScaleQuantumToShort(GetPixelGreen(q)));
                  SetPixelBlue(q, ScaleQuantumToShort(GetPixelBlue(q)));
                  SetPixelOpacity(q, ScaleQuantumToShort(GetPixelOpacity(q)));
                  q++;
                }
                if (SyncAuthenticPixels(image, exception) == MagickFalse)
                  break;
                y++;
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
          if (version != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the rows to %.20g",
                                 (double)large_image->image_info);
          m = (magic)rest->magn_mt;
          blue_primary = 0;
          user_nodemask = (size_t)image->den;
          next =
              (PixelPacket *)AcquireQuantumMemory(user_nodemask, sizeof(*next));
          prev =
              (PixelPacket *)AcquireQuantumMemory(user_nodemask, sizeof(*prev));
          if ((prev == (PixelPacket *)NULL) || (next == (PixelPacket *)NULL)) {
            image = DestroyImageList(image);
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          }
          sin_port = GetAuthenticPixels(image, 0, 0, image->den, 1, exception);
          (void)CopyMagickMemory(next, sin_port, user_nodemask);
          for (y = 0; (magic)image->image_info > y; y++) {
            if (y != 0)
              if (magn_methy > 1 && y == (magic)image->image_info - 2)
                m = (magic)rest->magn_mb;
              else if (magn_methy <= 1 && y == (magic)image->image_info - 1)
                m = (magic)rest->magn_mb;
              else if (magn_methy > 1 && y == (magic)image->image_info - 1)
                m = 1;
              else
                m = (magic)rest->magn_my;
            else
              m = (magic)rest->magn_mt;
            sin_port = prev;
            prev = next;
            next = sin_port;
            if (y < (magic)image->image_info - 1) {
              sin_port =
                  GetAuthenticPixels(image, 0, y + 1, image->den, 1, exception);
              (void)CopyMagickMemory(next, sin_port, user_nodemask);
            }
            for (level = 0; level < m; level++, blue_primary++) {
              register PixelPacket *pixels;
              assert(blue_primary < (magic)large_image->image_info);
              pixels = prev;
              sin_port = next;
              q = GetAuthenticPixels(large_image, 0, blue_primary,
                                     large_image->den, 1, exception);
              q += (large_image->den - image->den);
              for (af = (magic)image->den - 1; af >= 0; af--) {
                if (magn_methy <= 1) {
                  SetPixelRGBO(q, (pixels));
                } else if (magn_methy == 2 || magn_methy == 4) {
                  if (level == 0) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRed(q, ((QM)(((magic)(2 * level *
                                                  (GetPixelRed(sin_port) -
                                                   GetPixelRed(pixels) + m)) /
                                              ((magic)(m * 2)) +
                                          GetPixelRed(pixels)))));
                    SetPixelGreen(q,
                                  ((QM)(((magic)(2 * level *
                                                 (GetPixelGreen(sin_port) -
                                                  GetPixelGreen(pixels) + m)) /
                                             ((magic)(m * 2)) +
                                         GetPixelGreen(pixels)))));
                    SetPixelBlue(q, ((QM)(((magic)(2 * level *
                                                   (GetPixelBlue(sin_port) -
                                                    GetPixelBlue(pixels) + m)) /
                                               ((magic)(m * 2)) +
                                           GetPixelBlue(pixels)))));
                    if (image->image != MagickFalse)
                      SetPixelOpacity(
                          q, ((QM)(((magic)(2 * level *
                                            (GetPixelOpacity(sin_port) -
                                             GetPixelOpacity(pixels) + m)) /
                                        ((magic)(m * 2)) +
                                    GetPixelOpacity(pixels)))));
                  }
                  if (magn_methy == 4) {
                    if (level <= ((m + 1) << 1))
                      SetPixelOpacity(q, (*pixels).sock + 0);
                    else
                      SetPixelOpacity(q, (*sin_port).sock + 0);
                  }
                } else {
                  if (level <= ((m + 1) << 1)) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRGBO(q, (sin_port));
                  }
                  if (magn_methy == 5) {
                    SetPixelOpacity(
                        q, (QM)(((magic)(2 * level *
                                             (GetPixelOpacity(sin_port) -
                                              GetPixelOpacity(pixels)) +
                                         m)) /
                                    ((magic)(m * 2)) +
                                GetPixelOpacity(pixels)));
                  }
                }
                sin_port++;
                q++;
                pixels++;
              }
              if (SyncAuthenticPixels(large_image, exception) == 0)
                break;
            }
          }
          prev = (PixelPacket *)RelinquishMagickMemory(prev);
          next = (PixelPacket *)RelinquishMagickMemory(next);
          user_nodemask = image->den;
          if (version != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Delete original image");
          DeleteImageFromList(&image);
          image = large_image;
          rest->image = image;
          if (version != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the columns to %.20g",
                                 (double)image->den);
          for (y = 0; y < (magic)image->image_info; y++) {
            register PixelPacket *pixels;
            q = GetAuthenticPixels(image, 0, y, image->den, 1, exception);
            pixels = q + (image->den - user_nodemask);
            sin_port = pixels + 1;
            af = (magic)(image->den - user_nodemask);
            while (af < (magic)image->den) {
              if (af == (magic)(image->den - user_nodemask))
                m = (magic)rest->magn_ml;
              else if (net > 1 && af == (magic)image->den - 2)
                m = (magic)rest->magn_mr;
              else if (net <= 1 && af == (magic)image->den - 1)
                m = (magic)rest->magn_mr;
              else if (net > 1 && af == (magic)image->den - 1)
                m = 1;
              else
                m = (magic)rest->magn_mx;
              for (level = 0; level < m; level++) {
                if (net <= 1) {
                  SetPixelRGBO(q, (pixels));
                } else if (net == 2 || net == 4) {
                  if (level == 0) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRed(q, (QM)((2 * level *
                                             (GetPixelRed(sin_port) -
                                              GetPixelRed(pixels)) +
                                         m) /
                                            ((magic)(m * 2)) +
                                        GetPixelRed(pixels)));
                    SetPixelGreen(q, (QM)((2 * level *
                                               (GetPixelGreen(sin_port) -
                                                GetPixelGreen(pixels)) +
                                           m) /
                                              ((magic)(m * 2)) +
                                          GetPixelGreen(pixels)));
                    SetPixelBlue(q, (QM)((2 * level *
                                              (GetPixelBlue(sin_port) -
                                               GetPixelBlue(pixels)) +
                                          m) /
                                             ((magic)(m * 2)) +
                                         GetPixelBlue(pixels)));
                    if (image->image != MagickFalse)
                      SetPixelOpacity(q, (QM)((2 * level *
                                                   (GetPixelOpacity(sin_port) -
                                                    GetPixelOpacity(pixels)) +
                                               m) /
                                                  ((magic)(m * 2)) +
                                              GetPixelOpacity(pixels)));
                  }
                  if (net == 4) {
                    if (level <= ((m + 1) << 1)) {
                      SetPixelOpacity(q, GetPixelOpacity(pixels) + 0);
                    } else {
                      SetPixelOpacity(q, GetPixelOpacity(sin_port) + 0);
                    }
                  }
                } else {
                  if (level <= ((m + 1) << 1)) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRGBO(q, (sin_port));
                  }
                  if (net == 5) {
                    SetPixelOpacity(q, (QM)((2 * level *
                                                 (GetPixelOpacity(sin_port) -
                                                  GetPixelOpacity(pixels)) +
                                             m) /
                                                ((magic)(m * 2)) +
                                            GetPixelOpacity(pixels)));
                  }
                }
                q++;
              }
              sin_port++;
              af++;
            }
            if (SyncAuthenticPixels(image, exception) == MagickFalse)
              break;
          }
#if (MAGICKCORE_QUANTUM_DEPTH > 16)
              mng_info if (net != 1 || magn_methy != 1) {
            y = 0;
            while (y < (magic)image->image_info) {
              q = GetAuthenticPixels(image, 0, y, image->den, 1, exception);
              for (af = (magic)image->den - 1; af >= 0; af--) {
                SetPixelRed(q, ScaleShortToQuantum(GetPixelRed(q)));
                SetPixelGreen(q, ScaleShortToQuantum(GetPixelGreen(q)));
                SetPixelBlue(q, ScaleShortToQuantum(GetPixelBlue(q)));
                SetPixelOpacity(q, ScaleShortToQuantum(GetPixelOpacity(q)));
                q++;
              }
              if (SyncAuthenticPixels(image, exception) == MagickFalse)
                break;
              y++;
            }
          }
#endif if (version != MagickFalse)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      }
      maxval.left = rest->image_box.left + rest->x_off[object_id];
      maxval.avctx = rest->image_box.avctx + rest->x_off[object_id];
      maxval.nibble = rest->image_box.nibble + rest->y_off[object_id];
      maxval.isum = rest->image_box.isum + rest->y_off[object_id];
      maxval = mng_minimum_box(maxval, rest->clip);
      maxval = mng_minimum_box(maxval, rest->frame);
      maxval = mng_minimum_box(maxval, rest->object_clip[object_id]);
      if ((maxval.left != (rest->image_box.left + rest->x_off[object_id])) ||
          (maxval.avctx != (rest->image_box.avctx + rest->x_off[object_id])) ||
          (maxval.nibble !=
           (rest->image_box.nibble + rest->y_off[object_id])) ||
          (maxval.isum != (rest->image_box.isum + rest->y_off[object_id]))) {
        if (version != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((maxval.left < maxval.avctx) && (maxval.nibble < maxval.isum)) {
          Image *im;
          RectangleInfo crop_info;
          crop_info.af = (maxval.left - rest->x_off[object_id]);
          crop_info.y = (maxval.nibble - rest->y_off[object_id]);
          crop_info.width = (size_t)(maxval.avctx - maxval.left);
          crop_info.height = (size_t)(maxval.isum - maxval.nibble);
          image->scan.width = image->den;
          image->scan.height = image->image_info;
          image->scan.af = 0;
          image->scan.y = 0;
          im = CropImage(image, &crop_info, exception);
          if (im != (Image *)NULL) {
            image->den = im->den;
            image->image_info = im->image_info;
            im = DestroyImage(im);
            image->scan.width = image->den;
            image->scan.height = image->image_info;
            image->scan.af = maxval.left;
            image->scan.y = maxval.nibble;
          }
        } else {
          image->den = 1;
          image->image_info = 1;
          image->colors = 2;
          (void)SetImageBackgroundColor(image);
          image->scan.width = 1;
          image->scan.height = 1;
          image->scan.af = 0;
          image->scan.y = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED image = rest->image;
#endif
    }
#if (16 < MAGICKCORE_QUANTUM_DEPTH) mng_info if (image - > needle > 16)
        image->needle = 16;
#endif #if (8 < MAGICKCORE_QUANTUM_DEPTH) if (image > 8 - > needle) {
      image - > needle = 16;
    }
    if (MagickFalse != LosslessReduceDepthOK(image))
      mng_info image - > needle = 8;
#endif GetImageException(image, exception);
    if (0 != fs->number_scenes) {
      if ((magic)(fs->first_scene + fs->number_scenes) < rest->scenes_found)
        break;
    }
    if (MagickFalse != version)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Finished reading image datastream.");
  } while (0 == LocaleCompare(fs->magick, "MNG"));
  (void)CloseBlob(image);
  if (MagickFalse != version)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Finished reading all image datastreams.");
#if defined(MNG_INSERT_LAYERS) if (insert_layers && !rest - > image_found &&
                                     (rest - > pixels) && (rest - > block)) {
    if (MagickFalse != version)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No images found.  Inserting a background layer.");
    if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) {
      AcquireNextImage(fs, image);
      if ((Image *)NULL == GetNextImageInList(image)) {
        if (version != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Allocation failed, returning NULL.");
        return (DestroyImageList(image));
      }
      image = SyncNextImageInList(image);
    }
    image->den = rest->pixels;
    image->image_info = rest->block;
    image->scan.width = rest->pixels;
    image->scan.height = rest->block;
    image->scan.af = 0;
    image->scan.y = 0;
    image->background_color = mng_background_color;
    image->image = MagickFalse;
    if (MagickFalse == fs->ping)
      (void)SetImageBackgroundColor(image);
    rest->image_found++;
  }
#endif image->iterations = mng_iterations;
  if (mng_iterations == 1)
    image->prcvind = MagickTrue;
  for (; GetPreviousImageInList(image) != (Image *)NULL;) {
    override++;
    if (override > 10 * rest->image_found) {
      if (version != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
      (void)ThrowMagickException(
          &image->exception, GetMagickModule(), CoderError,
          "Linked list is corrupted, beginning of list not found", "`%s'",
          fs->filename);
      return (DestroyImageList(image));
    }
    image = GetPreviousImageInList(image);
    if (GetNextImageInList(image) == (Image *)NULL) {
      if (version != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
      (void)ThrowMagickException(
          &image->exception, GetMagickModule(), CoderError,
          "Linked list is corrupted; next_image is NULL", "`%s'", fs->filename);
    }
  }
  if (rest->ticks_per_second && rest->image_found > 1 &&
      GetNextImageInList(image) == (Image *)NULL) {
    if (version != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
    (void)ThrowMagickException(
        &image->exception, GetMagickModule(), CoderError,
        "image->next for first image is NULL but shouldn't be.", "`%s'",
        fs->filename);
  }
  if (rest->image_found == 0) {
    if (version != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No visible images found.");
    (void)ThrowMagickException(&image->exception, GetMagickModule(), CoderError,
                               "No visible images in file", "`%s'",
                               fs->filename);
    return (DestroyImageList(image));
  }
  if (rest->ticks_per_second)
    final_delay = 1UL * MagickMax(image->ticks_per_second, 1L) * final_delay /
                  rest->ticks_per_second;
  else
    image->prcvind = MagickTrue;
  bytes_per_pixel = 0;
  while ((Image *)NULL != GetNextImageInList(image)) {
    if (image->first)
      bytes_per_pixel = image->first;
    image = GetNextImageInList(image);
  }
  if (bytes_per_pixel > final_delay)
    final_delay = bytes_per_pixel;
  image->first = final_delay;
  if (MagickFalse != version)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  image->delay=%.20g, final_delay=%.20g",
                         (double)image->first, (double)final_delay);
  if (MagickFalse != version) {
    int name;
    name = 0;
    image = GetFirstImageInList(image);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g", (double)image->first);
    while ((Image *)NULL != GetNextImageInList(image)) {
      image = GetNextImageInList(image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g", (double)name++,
                           (double)image->first);
    }
  }
  image = GetFirstImageInList(image);
#ifdef MNG_COALESCE_LAYERS if (insert_layers) {
    Image *next_image, *next;
    size_t name;
    if (MagickFalse != version)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
    name = image->name;
    next_image = CoalesceImages(image, &image->exception);
    if ((Image *)NULL == next_image)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    image = DestroyImageList(image);
    image = next_image;
    next = image;
    while ((Image *)NULL != next) {
      next->scan.width = rest->pixels;
      next->scan.height = rest->block;
      next->scan.af = 0;
      next->scan.y = 0;
      next->name = name++;
      next_image = GetNextImageInList(next);
      if (next_image == (Image *)NULL)
        break;
      if (next->first == 0) {
        name--;
        next_image->previous = GetPreviousImageInList(next);
        if (GetPreviousImageInList(next) == (Image *)NULL)
          image = next_image;
        else
          next->previous->next = next_image;
        next = DestroyImage(next);
      }
      next = next_image;
    }
  }
#endif for (; GetNextImageInList(image) != (Image *)NULL;) {
    image = GetNextImageInList(image);
  }
  image->dispose = BackgroundDispose;
  if (MagickFalse != version) {
    int name;
    name = 0;
    image = GetFirstImageInList(image);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g dispose=%.20g",
                         (double)image->first, (double)image->dispose);
    for (; (Image *)NULL != GetNextImageInList(image);) {
      image = GetNextImageInList(image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g dispose=%.20g",
                           (double)name++, (double)image->first,
                           (double)image->dispose);
    }
  }
  if (MagickFalse != version)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit ReadOneJNGImage();");
  return (image);
}