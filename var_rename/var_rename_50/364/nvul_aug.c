static Image *ReadOneMNGImage(MngInfo *mng_info, const ImageInfo *cid,
                              ExceptionInfo *port) {
  char found[MaxTextExtent];
  Image *str_start;
  MagickBooleanType logging;
  volatile int rt, object_id, term_chunk_found, skip_to_iend;
  volatile ssize_t cur = 0;
  MagickBooleanType status;
  MagickOffsetType pp;
  MngBox default_fb, fb, previous_fb;
#if defined(MNG_INSERT_LAYERS) PixelPacket mng_background_color;
#endif register unsigned char *p;
  register ssize_t i;
  size_t nibble;
  ssize_t loop_level;
  volatile short link_shdr;
#if defined(MNG_INSERT_LAYERS) unsigned int mandatory_back = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS
      mng_background_object = 0,
      #endif mng_type = 0; /* 0: PNG or JNG; 1: MNG; 2: MNG-LC; 3: MNG-VLC */
  size_t substream, isum, #if defined (MNG_INSERT_LAYERS) image_height,
      image_width,
      #endif length; /* These delays are all measured in image ticks_per_second,
                      * not in MNG ticks_per_second
                      */
  volatile size_t default_frame_delay, stride, final_image_delay, y,
      #if defined (MNG_INSERT_LAYERS) config, #endif buffer = 1, simplicity = 0,
                                                     node = 0, o = 0;
  previous_fb.top = 0;
  previous_fb.fs = 0;
  previous_fb.left = 0;
  previous_fb.iov_base = 0;
  default_fb.top = 0;
  default_fb.fs = 0;
  default_fb.left = 0;
  default_fb.iov_base = 0;
  logging = LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Enter ReadOneMNGImage()");
  str_start = mng_info->str_start;
  if (LocaleCompare(cid->magick, "MNG") == 0) {
    char magic_number[MaxTextExtent]; /* Verify MNG signature.  */
    nibble = (size_t)ReadBlob(str_start, 8, (unsigned char *)magic_number);
    if (memcmp(magic_number, "\212MNG\r\n\032\n", 8) != 0)
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* Initialize some nonzero members of the
                                     MngInfo structure.  */
    for (i = 0; i < MNG_MAX_OBJECTS; i++) {
      mng_info->object_clip[i].iov_base = (ssize_t)PNG_UINT_31_MAX;
      mng_info->object_clip[i].fs = (ssize_t)PNG_UINT_31_MAX;
    }
    mng_info->exists[0] = MagickTrue;
  }
  link_shdr = (-1);
  rt = MagickTrue;
  mng_type = 0;
#if defined(MNG_INSERT_LAYERS) config =
      MagickFalse; /* should be False when converting or mogrifying */
#endif default_frame_delay = 0;
  substream = 0;
  y = 0;
  stride = 1;
  mng_info->ticks_per_second = 1UL * str_start->ticks_per_second;
  object_id = 0;
  skip_to_iend = MagickFalse;
  term_chunk_found = MagickFalse;
  mng_info->framing_mode = 1;
#if defined(MNG_INSERT_LAYERS) mandatory_back = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) mng_background_color =
      str_start->background_color;
#endif default_fb = mng_info->frame;
  previous_fb = mng_info->frame;
  do {
    char type[MaxTextExtent];
    if (LocaleCompare(cid->magick, "MNG") == 0) {
      unsigned char *verbose; /*
Read a new chunk.
*/
      type[0] = '\0';
      (void)ConcatenateMagickString(type, "errr", MaxTextExtent);
      length = ReadBlobMSBLong(str_start);
      nibble = (size_t)ReadBlob(str_start, 4, (unsigned char *)type);
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             type[0], type[1], type[2], type[3],
                             (double)length);
      if (length > PNG_UINT_31_MAX) {
        status = MagickFalse;
        break;
      }
      if (nibble == 0)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      p = NULL;
      verbose = (unsigned char *)NULL;
      if (length != 0) {
        verbose = (unsigned char *)AcquireQuantumMemory(
            length + MagickPathExtent, sizeof(*verbose));
        if (verbose == (unsigned char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (i = 0; i < (ssize_t)length; i++) {
          int c;
          c = ReadBlobByte(str_start);
          if (c == EOF)
            break;
          verbose[i] = (unsigned char)c;
        }
        p = verbose;
      }
      (void)ReadBlobMSBLong(str_start); /* read crc word */
#if !defined(JNG_SUPPORTED) if (memcmp(type, mng_JHDR, 4) == 0) {
        skip_to_iend = MagickTrue;
        if (mng_info->jhdr_warning == 0)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", str_start->filename);
        mng_info->jhdr_warning++;
      }
#endif if (memcmp(type, mng_DHDR, 4) == 0) {
        skip_to_iend = MagickTrue;
        if (mng_info->dhdr_warning == 0)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     str_start->filename);
        mng_info->dhdr_warning++;
      }
      if (memcmp(type, mng_MEND, 4) == 0)
        break;
      if (skip_to_iend) {
        if (memcmp(type, mng_IEND, 4) == 0)
          skip_to_iend = MagickFalse;
        if (length != 0)
          verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (memcmp(type, mng_MHDR, 4) == 0) {
        if (length != 28) {
          verbose = (unsigned char *)RelinquishMagickMemory(verbose);
          ThrowReaderException(CorruptImageError, "CorruptImage");
        }
        mng_info->mng_width =
            (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
        mng_info->mng_height =
            (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
        if (logging != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG width: %.20g",
                               (double)mng_info->mng_width);
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG height: %.20g",
                               (double)mng_info->mng_height);
        }
        p += 8;
        mng_info->ticks_per_second = (size_t)mng_get_long(p);
        if (mng_info->ticks_per_second == 0)
          default_frame_delay = 0;
        else
          default_frame_delay =
              1UL * str_start->ticks_per_second / mng_info->ticks_per_second;
        y = default_frame_delay;
        simplicity =
            0; /* Skip nominal layer count, frame count, and play time */
        p += 16;
        simplicity = (size_t)mng_get_long(p);
        mng_type = 1; /* Full MNG */
        if ((simplicity != 0) && ((simplicity | 11) == 11))
          mng_type = 2; /* LC */
        if ((simplicity != 0) && ((simplicity | 9) == 9))
          mng_type = 3; /* VLC */
#if defined(MNG_INSERT_LAYERS) if (mng_type != 3) config = MagickTrue;
#endif if (GetAuthenticPixelQueue(str_start) !=
                   (PixelPacket *)NULL) { /* Allocate next image structure.  */
          AcquireNextImage(cid, str_start);
          if (GetNextImageInList(str_start) == (Image *)NULL)
            return (DestroyImageList(str_start));
          str_start = SyncNextImageInList(str_start);
          mng_info->str_start = str_start;
        }
        if ((mng_info->mng_width > 65535L) || (mng_info->mng_height > 65535L)) {
          verbose = (unsigned char *)RelinquishMagickMemory(verbose);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(found, MaxTextExtent, "%.20gx%.20g+0+0",
                                 (double)mng_info->mng_width,
                                 (double)mng_info->mng_height);
        mng_info->frame.left = 0;
        mng_info->frame.iov_base = (ssize_t)mng_info->mng_width;
        mng_info->frame.top = 0;
        mng_info->frame.fs = (ssize_t)mng_info->mng_height;
        mng_info->clip = default_fb = previous_fb = mng_info->frame;
        for (i = 0; i < MNG_MAX_OBJECTS; i++)
          mng_info->object_clip[i] = mng_info->frame;
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_TERM, 4) == 0) {
        int d = 0;
        if (length != 0)
          d = p[0];
        if (d == 3 && length > 8) {
          stride = (png_uint_32)mng_get_long(&p[2]);
          buffer = (png_uint_32)mng_get_long(&p[6]);
          if (buffer == PNG_UINT_31_MAX)
            buffer = 0;
          str_start->iterations = buffer;
          term_chunk_found = MagickTrue;
        }
        if (logging != MagickFalse) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", d,
              (double)stride, (double)str_start->iterations);
        }
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_DEFI, 4) == 0) {
        if (mng_type == 3)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError,
                                     "DEFI chunk found in MNG-VLC datastream",
                                     "`%s'", str_start->filename);
        if (length > 1) {
          object_id = (p[0] << 8) | p[1];
          if (mng_type == 2 && object_id != 0)
            (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", str_start->filename);
          if (object_id > MNG_MAX_OBJECTS) { /*
Instead of using a warning we should allocate a larger
MngInfo structure and continue.
*/
            (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", str_start->filename);
            object_id = MNG_MAX_OBJECTS;
          }
          if (mng_info->exists[object_id])
            if (mng_info->frozen[object_id]) {
              verbose = (unsigned char *)RelinquishMagickMemory(verbose);
              (void)ThrowMagickException(
                  &str_start->port, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  str_start->filename);
              continue;
            }
          mng_info->exists[object_id] = MagickTrue;
          if (length > 2)
            mng_info->invisible[object_id] = p[2]; /*
Extract object offset info.
*/
          if (length > 11) {
            mng_info->x_off[object_id] =
                (ssize_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
            mng_info->y_off[object_id] =
                (ssize_t)((p[8] << 24) | (p[9] << 16) | (p[10] << 8) | p[11]);
            if (logging != MagickFalse) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  x_off[%d]: %.20g,  y_off[%d]: %.20g", object_id,
                  (double)mng_info->x_off[object_id], object_id,
                  (double)mng_info->y_off[object_id]);
            }
          } /*
Extract object clipping info.
*/
          if (length > 27)
            mng_info->object_clip[object_id] =
                mng_read_box(mng_info->frame, 0, &p[12]);
        }
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_bKGD, 4) == 0) {
        mng_info->have_global_bkgd = MagickFalse;
        if (length > 5) {
          mng_info->mng_global_bkgd.red =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_info->mng_global_bkgd.pixel_value =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_info->mng_global_bkgd.h =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_info->have_global_bkgd = MagickTrue;
        }
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_BACK, 4) == 0) {
#if defined(MNG_INSERT_LAYERS) if (length > 6) mandatory_back = p[6];
        else mandatory_back = 0;
        if (mandatory_back && length > 5) {
          mng_background_color.red =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_background_color.pixel_value =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_background_color.h =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_background_color.bytes_per_pixel = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (length > 8) mng_background_object =
            (p[7] << 8) | p[8];
#endif #endif verbose =
            (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_PLTE, 4) == 0) { /* Read global PLTE.  */
        if (length && (length < 769)) {
          if (mng_info->global_plte == (png_colorp)NULL)
            mng_info->global_plte = (png_colorp)AcquireQuantumMemory(
                256, sizeof(*mng_info->global_plte));
          for (i = 0; i < (ssize_t)(length / 3); i++) {
            mng_info->global_plte[i].red = p[3 * i];
            mng_info->global_plte[i].pixel_value = p[3 * i + 1];
            mng_info->global_plte[i].h = p[3 * i + 2];
          }
          mng_info->unique_file = (unsigned int)(length / 3);
        }
#ifdef MNG_LOOSE for (; i < 256; i++) {
          mng_info->global_plte[i].red = i;
          mng_info->global_plte[i].pixel_value = i;
          mng_info->global_plte[i].h = i;
        }
        if (length != 0)
          mng_info->unique_file = 256;
#endif else mng_info - > unique_file = 0;
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_tRNS, 4) == 0) { /* read global tRNS */
        if (length > 0 && length < 257)
          for (i = 0; i < (ssize_t)length; i++)
            mng_info->global_trns[i] = p[i];
#ifdef MNG_LOOSE for (; i < 256; i++) mng_info->global_trns[i] = 255;
#endif mng_info->global_trns_length = (unsigned int)length;
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_gAMA, 4) == 0) {
        if (length == 4) {
          ssize_t igamma;
          igamma = mng_get_long(p);
          mng_info->global_gamma = ((float)igamma) * 0.00001;
          mng_info->have_global_gama = MagickTrue;
        } else
          mng_info->have_global_gama = MagickFalse;
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_cHRM, 4) == 0) { /* Read global cHRM */
        if (length == 32) {
          mng_info->global_chrm.ic.nb = 0.00001 * mng_get_long(p);
          mng_info->global_chrm.ic.y = 0.00001 * mng_get_long(&p[4]);
          mng_info->global_chrm.rv.nb = 0.00001 * mng_get_long(&p[8]);
          mng_info->global_chrm.rv.y = 0.00001 * mng_get_long(&p[12]);
          mng_info->global_chrm.palette.nb = 0.00001 * mng_get_long(&p[16]);
          mng_info->global_chrm.palette.y = 0.00001 * mng_get_long(&p[20]);
          mng_info->global_chrm.blue_primary.nb =
              0.00001 * mng_get_long(&p[24]);
          mng_info->global_chrm.blue_primary.y = 0.00001 * mng_get_long(&p[28]);
          mng_info->have_global_chrm = MagickTrue;
        } else
          mng_info->have_global_chrm = MagickFalse;
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_sRGB, 4) == 0) { /*
Read global sRGB.
*/
        if (length != 0) {
          mng_info->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(p[0]);
          mng_info->have_global_srgb = MagickTrue;
        } else
          mng_info->have_global_srgb = MagickFalse;
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_iCCP, 4) == 0) { /* To do: */ /*
Read global iCCP.
*/
        if (length != 0)
          verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_FRAM, 4) == 0) {
        if (mng_type == 3)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError,
                                     "FRAM chunk found in MNG-VLC datastream",
                                     "`%s'", str_start->filename);
        if ((mng_info->framing_mode == 2) || (mng_info->framing_mode == 4))
          str_start->delay = y;
        y = default_frame_delay;
        isum = substream;
        fb = default_fb;
        if (length > 0)
          if (p[0])
            mng_info->framing_mode = p[0];
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", mng_info->framing_mode);
        if (length > 6) { /* Note the delay and frame clipping boundaries.  */
          p++;            /* framing mode */
          while (*p && ((p - verbose) < (ssize_t)length))
            p++; /* frame name */
          p++;   /* frame name terminator */
          if ((p - verbose) < (ssize_t)(length - 4)) {
            int change_delay, aux, change_clipping;
            change_delay = (*p++);
            aux = (*p++);
            change_clipping = (*p++);
            p++; /* change_sync */
            if (change_delay && (p - verbose) < (ssize_t)(length - 4)) {
              y = 1UL * str_start->ticks_per_second * mng_get_long(p);
              if (mng_info->ticks_per_second != 0)
                y /= mng_info->ticks_per_second;
              else
                y = PNG_UINT_31_MAX;
              if (change_delay == 2)
                default_frame_delay = y;
              p += 4;
              if (logging != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g", (double)y);
            }
            if (aux && (p - verbose) < (ssize_t)(length - 4)) {
              isum = 1UL * str_start->ticks_per_second * mng_get_long(p);
              if (mng_info->ticks_per_second != 0)
                isum /= mng_info->ticks_per_second;
              else
                isum = PNG_UINT_31_MAX;
              if (aux == 2)
                substream = isum;
              p += 4;
              if (logging != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g", (double)isum);
            }
            if (change_clipping && (p - verbose) < (ssize_t)(length - 17)) {
              fb = mng_read_box(previous_fb, (char)p[0], &p[1]);
              p += 17;
              previous_fb = fb;
              if (logging != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)fb.left, (double)fb.iov_base, (double)fb.top,
                    (double)fb.fs);
              if (change_clipping == 2)
                default_fb = fb;
            }
          }
        }
        mng_info->clip = fb;
        mng_info->clip = mng_minimum_box(fb, mng_info->frame);
        o = (size_t)(mng_info->clip.iov_base - mng_info->clip.left);
        node = (size_t)(mng_info->clip.fs - mng_info->clip.top); /*
Insert a background layer behind the frame if framing_mode is 4.
*/
#if defined(MNG_INSERT_LAYERS) if (logging != MagickFalse)(void)
            LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   subframe_width=%.20g, subframe_height=%.20g",
                           (double)o, (double)node);
        if (config && (mng_info->framing_mode == 4) &&
            (o) & &(node)) { /* Allocate next image structure.  */
          if (GetAuthenticPixelQueue(str_start) != (PixelPacket *)NULL) {
            AcquireNextImage(cid, str_start);
            if (GetNextImageInList(str_start) == (Image *)NULL)
              return (DestroyImageList(str_start));
            str_start = SyncNextImageInList(str_start);
          }
          mng_info->str_start = str_start;
          if (term_chunk_found) {
            str_start->start_loop = MagickTrue;
            str_start->iterations = buffer;
            term_chunk_found = MagickFalse;
          } else
            str_start->start_loop = MagickFalse;
          str_start->columns = o;
          str_start->rows = node;
          str_start->page.error = o;
          str_start->page.height = node;
          str_start->page.nb = mng_info->clip.left;
          str_start->page.y = mng_info->clip.top;
          str_start->background_color = mng_background_color;
          str_start->matte = MagickFalse;
          str_start->delay = 0;
          (void)SetImageBackgroundColor(str_start);
          if (logging != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)mng_info->clip.left, (double)mng_info->clip.iov_base,
                (double)mng_info->clip.top, (double)mng_info->clip.fs);
        }
#endif verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_CLIP, 4) == 0) {
        unsigned int out_len, last_object; /*
Read CLIP.
*/
        if (length > 3) {
          out_len = (p[0] << 8) | p[1];
          last_object = (p[2] << 8) | p[3];
          p += 4;
          for (i = (int)out_len; i <= (int)last_object; i++) {
            if (mng_info->exists[i] && !mng_info->frozen[i]) {
              MngBox a;
              a = mng_info->object_clip[i];
              if ((p - verbose) < (ssize_t)(length - 17))
                mng_info->object_clip[i] = mng_read_box(a, (char)p[0], &p[1]);
            }
          }
        }
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_SAVE, 4) == 0) {
        for (i = 1; i < MNG_MAX_OBJECTS; i++)
          if (mng_info->exists[i]) {
            mng_info->frozen[i] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if (mng_info->ob[i] != (MngBuffer *)NULL)
                mng_info->ob[i]->frozen = MagickTrue;
#endif
          }
        if (length != 0)
          verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if ((memcmp(type, mng_DISC, 4) == 0) ||
          (memcmp(type, mng_SEEK, 4) == 0)) { /* Read DISC or SEEK.  */
        if ((length == 0) || !memcmp(type, mng_SEEK, 4)) {
          for (i = 1; i < MNG_MAX_OBJECTS; i++)
            MngInfoDiscardObject(mng_info, i);
        } else {
          register ssize_t key;
          for (key = 1; key < (ssize_t)length; key += 2) {
            i = p[key - 1] << 8 | p[key];
            MngInfoDiscardObject(mng_info, i);
          }
        }
        if (length != 0)
          verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_MOVE, 4) == 0) {
        size_t out_len, last_object; /* read MOVE */
        if (length > 3) {
          out_len = (p[0] << 8) | p[1];
          last_object = (p[2] << 8) | p[3];
          p += 4;
          for (i = (ssize_t)out_len; i <= (ssize_t)last_object; i++) {
            if ((i < 0) || (i >= MNG_MAX_OBJECTS))
              continue;
            if (mng_info->exists[i] && !mng_info->frozen[i] &&
                (p - verbose) < (ssize_t)(length - 8)) {
              MngPair new_pair;
              MngPair old_pair;
              old_pair.rows = mng_info->x_off[i];
              old_pair.b = mng_info->y_off[i];
              new_pair = mng_read_pair(old_pair, (int)p[0], &p[1]);
              mng_info->x_off[i] = new_pair.rows;
              mng_info->y_off[i] = new_pair.b;
            }
          }
        }
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_LOOP, 4) == 0) {
        ssize_t np = 1;
        if (length > 4) {
          loop_level = verbose[0];
          mng_info->loop_active[loop_level] = 1;
              /* mark loop active */ /* Record starting point.  */
          np = mng_get_long(&verbose[1]);
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)loop_level, (double)np);
          if (np == 0)
            link_shdr = loop_level;
          else {
            mng_info->loop_jump[loop_level] = TellBlob(str_start);
            mng_info->loop_count[loop_level] = np;
          }
          mng_info->loop_iteration[loop_level] = 0;
        }
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_ENDL, 4) == 0) {
        if (length > 0) {
          loop_level = verbose[0];
          if (link_shdr > 0) {
            if (link_shdr == loop_level) { /*
Found end of zero-iteration loop.
*/
              link_shdr = (-1);
              mng_info->loop_active[loop_level] = 0;
            }
          } else {
            if (mng_info->loop_active[loop_level] == 1) {
              mng_info->loop_count[loop_level]--;
              mng_info->loop_iteration[loop_level]++;
              if (logging != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)loop_level,
                    (double)mng_info->loop_count[loop_level]);
              if (mng_info->loop_count[loop_level] != 0) {
                pp = SeekBlob(str_start, mng_info->loop_jump[loop_level],
                              SEEK_SET);
                if (pp < 0) {
                  verbose = (unsigned char *)RelinquishMagickMemory(verbose);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short last_level; /*
Finished loop.
*/
                mng_info->loop_active[loop_level] = 0;
                last_level = (-1);
                for (i = 0; i < loop_level; i++)
                  if (mng_info->loop_active[i] == 1)
                    last_level = (short)i;
                loop_level = last_level;
              }
            }
          }
        }
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_CLON, 4) == 0) {
        if (mng_info->clon_warning == 0)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", str_start->filename);
        mng_info->clon_warning++;
      }
      if (memcmp(type, mng_MAGN, 4) == 0) {
        png_uint_16 magn_first, trx0, m, magn_ml, magn_mr, magn_mt, string,
            images, magn_methx, run;
        if (length > 1)
          magn_first = (p[0] << 8) | p[1];
        else
          magn_first = 0;
        if (length > 3)
          trx0 = (p[2] << 8) | p[3];
        else
          trx0 = magn_first;
#ifndef MNG_OBJECT_BUFFERS if (magn_first ||
                                       trx0) if (mng_info->magn_warning == 0) {
          (void)ThrowMagickException(
              &str_start->port, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              str_start->filename);
          mng_info->magn_warning++;
        }
#endif if (length > 4) magn_methx = p[4];
        else magn_methx = 0;
        if (length > 6)
          string = (p[5] << 8) | p[6];
        else
          string = 1;
        if (string == 0)
          string = 1;
        if (length > 8)
          images = (p[7] << 8) | p[8];
        else
          images = string;
        if (images == 0)
          images = 1;
        if (length > 10)
          magn_ml = (p[9] << 8) | p[10];
        else
          magn_ml = string;
        if (magn_ml == 0)
          magn_ml = 1;
        if (length > 12)
          magn_mr = (p[11] << 8) | p[12];
        else
          magn_mr = string;
        if (magn_mr == 0)
          magn_mr = 1;
        if (length > 14)
          magn_mt = (p[13] << 8) | p[14];
        else
          magn_mt = images;
        if (magn_mt == 0)
          magn_mt = 1;
        if (length > 16)
          m = (p[15] << 8) | p[16];
        else
          m = images;
        if (m == 0)
          m = 1;
        if (length > 17)
          run = p[17];
        else
          run = magn_methx;
        if (magn_methx > 5 || run > 5)
          if (mng_info->magn_warning == 0) {
            (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", str_start->filename);
            mng_info->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS /* Magnify existing objects in the range
                                     magn_first to magn_last */
            #endif if (magn_first == 0 ||
                       trx0 == 0) { /* Save the magnification factors for object
                                       0 */
          mng_info->m = m;
          mng_info->magn_ml = magn_ml;
          mng_info->magn_mr = magn_mr;
          mng_info->magn_mt = magn_mt;
          mng_info->string = string;
          mng_info->images = images;
          mng_info->magn_methx = magn_methx;
          mng_info->run = run;
        }
      }
      if (memcmp(type, mng_PAST, 4) == 0) {
        if (mng_info->past_warning == 0)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", str_start->filename);
        mng_info->past_warning++;
      }
      if (memcmp(type, mng_SHOW, 4) == 0) {
        if (mng_info->show_warning == 0)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", str_start->filename);
        mng_info->show_warning++;
      }
      if (memcmp(type, mng_sBIT, 4) == 0) {
        if (length < 4)
          mng_info->have_global_sbit = MagickFalse;
        else {
          mng_info->global_sbit.level = p[0];
          mng_info->global_sbit.red = p[0];
          mng_info->global_sbit.pixel_value = p[1];
          mng_info->global_sbit.h = p[2];
          mng_info->global_sbit.min = p[3];
          mng_info->have_global_sbit = MagickTrue;
        }
      }
      if (memcmp(type, mng_pHYs, 4) == 0) {
        if (length > 8) {
          mng_info->global_x_pixels_per_unit = (size_t)mng_get_long(p);
          mng_info->global_y_pixels_per_unit = (size_t)mng_get_long(&p[4]);
          mng_info->global_phys_unit_type = p[8];
          mng_info->have_global_phys = MagickTrue;
        } else
          mng_info->have_global_phys = MagickFalse;
      }
      if (memcmp(type, mng_pHYg, 4) == 0) {
        if (mng_info->phyg_warning == 0)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", str_start->filename);
        mng_info->phyg_warning++;
      }
      if (memcmp(type, mng_BASI, 4) == 0) {
        skip_to_iend = MagickTrue;
        if (mng_info->basi_warning == 0)
          (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", str_start->filename);
        mng_info->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (length > 11) {
          sin_port = (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
          avctx = (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
          basi_color_type = p[8];
          address = p[9];
          quantum = p[10];
          types_size = p[11];
        }
        if (length > 13)
          state = (p[12] << 8) & p[13];
        else
          state = 0;
        if (length > 15)
          basi_green = (p[14] << 8) & p[15];
        else
          basi_green = 0;
        if (length > 17)
          prog = (p[16] << 8) & p[17];
        else
          prog = 0;
        if (length > 19)
          count = (p[18] << 8) & p[19];
        else {
          if (basi_sample_depth == 16)
            count = 65535L;
          else
            count = 255;
        }
        if (length > 20)
          buff = p[20];
        else
          buff = 0;
#endif verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
      if (memcmp(type, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(type, mng_JHDR, 4) #endif) { /* Not an IHDR or JHDR chunk */
        if (length != 0)
          verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      } /* Process IHDR */
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", type[0], type[1],
                             type[2], type[3]);
      mng_info->exists[object_id] = MagickTrue;
      mng_info->viewable[object_id] = MagickTrue;
      if (mng_info->invisible[object_id]) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        skip_to_iend = MagickTrue;
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (length < 8) {
        verbose = (unsigned char *)RelinquishMagickMemory(verbose);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      image_width = (size_t)mng_get_long(p);
      image_height = (size_t)mng_get_long(&p[4]);
#endif verbose = (unsigned char *)RelinquishMagickMemory(verbose); /*
Insert a transparent background layer behind the entire animation
if it is not full screen.
*/
#if defined(MNG_INSERT_LAYERS) if (config && mng_type && rt) {
        if ((mng_info->clip.left > 0) || (mng_info->clip.top > 0) ||
            (image_width < mng_info->mng_width) ||
            (mng_info->clip.iov_base < (ssize_t)mng_info->mng_width) ||
            (image_height < mng_info->mng_height) ||
            (mng_info->clip.fs < (ssize_t)mng_info->mng_height)) {
          if (GetAuthenticPixelQueue(str_start) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
            AcquireNextImage(cid, str_start);
            if (GetNextImageInList(str_start) == (Image *)NULL)
              return (DestroyImageList(str_start));
            str_start = SyncNextImageInList(str_start);
          }
          mng_info->str_start = str_start;
          if (term_chunk_found) {
            str_start->start_loop = MagickTrue;
            str_start->iterations = buffer;
            term_chunk_found = MagickFalse;
          } else
            str_start->start_loop =
                MagickFalse; /* Make a background rectangle.  */
          str_start->delay = 0;
          str_start->columns = mng_info->mng_width;
          str_start->rows = mng_info->mng_height;
          str_start->page.error = mng_info->mng_width;
          str_start->page.height = mng_info->mng_height;
          str_start->page.nb = 0;
          str_start->page.y = 0;
          str_start->background_color = mng_background_color;
          (void)SetImageBackgroundColor(str_start);
          if (logging != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Inserted transparent background layer, W=%.20g, H=%.20g",
                (double)mng_info->mng_width, (double)mng_info->mng_height);
        }
      } /*
Insert a background layer behind the upcoming image if
framing_mode is 3, and we haven't already inserted one.
*/
      if (config && (mng_info->framing_mode == 3) && (o) & &(node) &&
          (simplicity == 0 || (simplicity & 0x08))) {
        if (GetAuthenticPixelQueue(str_start) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
          AcquireNextImage(cid, str_start);
          if (GetNextImageInList(str_start) == (Image *)NULL)
            return (DestroyImageList(str_start));
          str_start = SyncNextImageInList(str_start);
        }
        mng_info->str_start = str_start;
        if (term_chunk_found) {
          str_start->start_loop = MagickTrue;
          str_start->iterations = buffer;
          term_chunk_found = MagickFalse;
        } else
          str_start->start_loop = MagickFalse;
        str_start->delay = 0;
        str_start->columns = o;
        str_start->rows = node;
        str_start->page.error = o;
        str_start->page.height = node;
        str_start->page.nb = mng_info->clip.left;
        str_start->page.y = mng_info->clip.top;
        str_start->background_color = mng_background_color;
        str_start->matte = MagickFalse;
        (void)SetImageBackgroundColor(str_start);
        if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Insert background layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
              (double)mng_info->clip.left, (double)mng_info->clip.iov_base,
              (double)mng_info->clip.top, (double)mng_info->clip.fs);
      }
#endif /* MNG_INSERT_LAYERS */ rt = MagickFalse;
      if (GetAuthenticPixelQueue(str_start) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
        AcquireNextImage(cid, str_start);
        if (GetNextImageInList(str_start) == (Image *)NULL)
          return (DestroyImageList(str_start));
        str_start = SyncNextImageInList(str_start);
      }
      mng_info->str_start = str_start;
      status = SetImageProgress(str_start, LoadImagesTag, TellBlob(str_start),
                                GetBlobSize(str_start));
      if (status == MagickFalse)
        break;
      if (term_chunk_found) {
        str_start->start_loop = MagickTrue;
        term_chunk_found = MagickFalse;
      } else
        str_start->start_loop = MagickFalse;
      if (mng_info->framing_mode == 1 || mng_info->framing_mode == 3) {
        str_start->delay = y;
        y = default_frame_delay;
      } else
        str_start->delay = 0;
      str_start->page.error = mng_info->mng_width;
      str_start->page.height = mng_info->mng_height;
      str_start->page.nb = mng_info->x_off[object_id];
      str_start->page.y = mng_info->y_off[object_id];
      str_start->iterations = buffer; /*
Seek back to the beginning of the IHDR or JHDR chunk's length field.
*/
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Seeking back to beginning of %c%c%c%c chunk",
                             type[0], type[1], type[2], type[3]);
      pp = SeekBlob(str_start, -((ssize_t)length + 12), SEEK_CUR);
      if (pp < 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    mng_info->str_start = str_start;
    mng_info->mng_type = mng_type;
    mng_info->object_id = object_id;
    if (memcmp(type, mng_IHDR, 4) == 0)
      str_start = ReadOnePNGImage(mng_info, cid, port);
#if defined(JNG_SUPPORTED) else str_start =
        ReadOneJNGImage(mng_info, cid, port);
#endif if (str_start == (Image *)NULL) {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "exit ReadJNGImage() with error");
      return ((Image *)NULL);
    }
    if (str_start->columns == 0 || str_start->rows == 0) {
      (void)CloseBlob(str_start);
      return (DestroyImageList(str_start));
    }
    mng_info->str_start = str_start;
    if (mng_type) {
      MngBox pin;
      if (mng_info->magn_methx || mng_info->run) {
        png_uint_32 magick_restrict, magnified_width;
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Processing MNG MAGN chunk");
        if (mng_info->magn_methx == 1) {
          magnified_width = mng_info->magn_ml;
          if (str_start->columns > 1)
            magnified_width += mng_info->magn_mr;
          if (str_start->columns > 2)
            magnified_width +=
                (png_uint_32)((str_start->columns - 2) * (mng_info->string));
        } else {
          magnified_width = (png_uint_32)str_start->columns;
          if (str_start->columns > 1)
            magnified_width += mng_info->magn_ml - 1;
          if (str_start->columns > 2)
            magnified_width += mng_info->magn_mr - 1;
          if (str_start->columns > 3)
            magnified_width += (png_uint_32)((str_start->columns - 3) *
                                             (mng_info->string - 1));
        }
        if (mng_info->run == 1) {
          magick_restrict = mng_info->magn_mt;
          if (str_start->rows > 1)
            magick_restrict += mng_info->m;
          if (str_start->rows > 2)
            magick_restrict +=
                (png_uint_32)((str_start->rows - 2) * (mng_info->images));
        } else {
          magick_restrict = (png_uint_32)str_start->rows;
          if (str_start->rows > 1)
            magick_restrict += mng_info->magn_mt - 1;
          if (str_start->rows > 2)
            magick_restrict += mng_info->m - 1;
          if (str_start->rows > 3)
            magick_restrict +=
                (png_uint_32)((str_start->rows - 3) * (mng_info->images - 1));
        }
        if (magick_restrict > str_start->rows ||
            magnified_width > str_start->columns) {
          Image *large_image;
          int yy;
          ssize_t m, y;
          register ssize_t nb;
          register PixelPacket *net, *q;
          PixelPacket *next, *prev;
          png_uint_16 magn_methx, run; /* Allocate next image structure.  */
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Allocate magnified image");
          AcquireNextImage(cid, str_start);
          if (GetNextImageInList(str_start) == (Image *)NULL)
            return (DestroyImageList(str_start));
          large_image = SyncNextImageInList(str_start);
          large_image->columns = magnified_width;
          large_image->rows = magick_restrict;
          magn_methx = mng_info->magn_methx;
          run = mng_info->run;
#if (MAGICKCORE_QUANTUM_DEPTH >
               16) #define QM unsigned short if (magn_methx != 1 ||
                                                 run != 1) { /*
Scale pixels to unsigned shorts to prevent
overflow of intermediate values of interpolations
*/
            for (y = 0; y < (ssize_t)str_start->rows; y++) {
              q = GetAuthenticPixels(str_start, 0, y, str_start->columns, 1,
                                     port);
              for (nb = (ssize_t)str_start->columns - 1; nb >= 0; nb--) {
                SetPixelRed(q, ScaleQuantumToShort(GetPixelRed(q)));
                SetPixelGreen(q, ScaleQuantumToShort(GetPixelGreen(q)));
                SetPixelBlue(q, ScaleQuantumToShort(GetPixelBlue(q)));
                SetPixelOpacity(q, ScaleQuantumToShort(GetPixelOpacity(q)));
                q++;
              }
              if (SyncAuthenticPixels(str_start, port) == MagickFalse)
                break;
            }
          }
#else #define QM Quantum #endif if (str_start->matte != MagickFalse)(
              void) SetImageBackgroundColor(large_image);
          else {
            large_image->background_color.bytes_per_pixel = OpaqueOpacity;
            (void)SetImageBackgroundColor(large_image);
            if (magn_methx == 4)
              magn_methx = 2;
            if (magn_methx == 5)
              magn_methx = 3;
            if (run == 4)
              run = 2;
            if (run == 5)
              run = 3;
          } /* magnify the rows into the right side of the large image */
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the rows to %.20g",
                                 (double)large_image->rows);
          m = (ssize_t)mng_info->magn_mt;
          yy = 0;
          length = (size_t)str_start->columns;
          next = (PixelPacket *)AcquireQuantumMemory(length, sizeof(*next));
          prev = (PixelPacket *)AcquireQuantumMemory(length, sizeof(*prev));
          if ((prev == (PixelPacket *)NULL) || (next == (PixelPacket *)NULL)) {
            str_start = DestroyImageList(str_start);
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          }
          net =
              GetAuthenticPixels(str_start, 0, 0, str_start->columns, 1, port);
          (void)CopyMagickMemory(next, net, length);
          for (y = 0; y < (ssize_t)str_start->rows; y++) {
            if (y == 0)
              m = (ssize_t)mng_info->magn_mt;
            else if (run > 1 && y == (ssize_t)str_start->rows - 2)
              m = (ssize_t)mng_info->m;
            else if (run <= 1 && y == (ssize_t)str_start->rows - 1)
              m = (ssize_t)mng_info->m;
            else if (run > 1 && y == (ssize_t)str_start->rows - 1)
              m = 1;
            else
              m = (ssize_t)mng_info->images;
            net = prev;
            prev = next;
            next = net;
            if (y < (ssize_t)str_start->rows - 1) {
              net = GetAuthenticPixels(str_start, 0, y + 1, str_start->columns,
                                       1, port);
              (void)CopyMagickMemory(next, net, length);
            }
            for (i = 0; i < m; i++, yy++) {
              register PixelPacket *pixels;
              assert(yy < (ssize_t)large_image->rows);
              pixels = prev;
              net = next;
              q = GetAuthenticPixels(large_image, 0, yy, large_image->columns,
                                     1, port);
              q += (large_image->columns - str_start->columns);
              for (nb = (ssize_t)str_start->columns - 1; nb >= 0;
                   nb--) { /* To do: get color as function of indexes[x] */ /*
if (image->storage_class == PseudoClass)
{
}
*/
                if (run <= 1) { /* replicate previous */
                  SetPixelRGBO(q, (pixels));
                } else if (run == 2 || run == 4) {
                  if (i == 0) {
                    SetPixelRGBO(q, (pixels));
                  } else { /* Interpolate */
                    SetPixelRed(q, ((QM)(((ssize_t)(2 * i *
                                                    (GetPixelRed(net) -
                                                     GetPixelRed(pixels) + m)) /
                                              ((ssize_t)(m * 2)) +
                                          GetPixelRed(pixels)))));
                    SetPixelGreen(
                        q, ((QM)(((ssize_t)(2 * i *
                                            (GetPixelGreen(net) -
                                             GetPixelGreen(pixels) + m)) /
                                      ((ssize_t)(m * 2)) +
                                  GetPixelGreen(pixels)))));
                    SetPixelBlue(q,
                                 ((QM)(((ssize_t)(2 * i *
                                                  (GetPixelBlue(net) -
                                                   GetPixelBlue(pixels) + m)) /
                                            ((ssize_t)(m * 2)) +
                                        GetPixelBlue(pixels)))));
                    if (str_start->matte != MagickFalse)
                      SetPixelOpacity(
                          q, ((QM)(((ssize_t)(2 * i *
                                              (GetPixelOpacity(net) -
                                               GetPixelOpacity(pixels) + m)) /
                                        ((ssize_t)(m * 2)) +
                                    GetPixelOpacity(pixels)))));
                  }
                  if (run == 4) { /* Replicate nearest */
                    if (i <= ((m + 1) << 1))
                      SetPixelOpacity(q, (*pixels).bytes_per_pixel + 0);
                    else
                      SetPixelOpacity(q, (*net).bytes_per_pixel + 0);
                  }
                } else /* if (magn_methy == 3 || magn_methy == 5) */ { /* Replicate
                                                                          nearest
                                                                        */
                  if (i <= ((m + 1) << 1)) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRGBO(q, (net));
                  }
                  if (run == 5) {
                    SetPixelOpacity(
                        q, (QM)(((ssize_t)(2 * i *
                                               (GetPixelOpacity(net) -
                                                GetPixelOpacity(pixels)) +
                                           m)) /
                                    ((ssize_t)(m * 2)) +
                                GetPixelOpacity(pixels)));
                  }
                }
                net++;
                q++;
                pixels++;
              } /* x */
              if (SyncAuthenticPixels(large_image, port) == 0)
                break;
            } /* i */
          }   /* y */
          prev = (PixelPacket *)RelinquishMagickMemory(prev);
          next = (PixelPacket *)RelinquishMagickMemory(next);
          length = str_start->columns;
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Delete original image");
          DeleteImageFromList(&str_start);
          str_start = large_image;
          mng_info->str_start = str_start; /* magnify the columns */
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the columns to %.20g",
                                 (double)str_start->columns);
          for (y = 0; y < (ssize_t)str_start->rows; y++) {
            register PixelPacket *pixels;
            q = GetAuthenticPixels(str_start, 0, y, str_start->columns, 1,
                                   port);
            pixels = q + (str_start->columns - length);
            net = pixels + 1;
            for (nb = (ssize_t)(str_start->columns - length);
                 nb < (ssize_t)str_start->columns;
                 nb++) { /* To do: Rewrite using Get/Set***PixelComponent() */
              if (nb == (ssize_t)(str_start->columns - length))
                m = (ssize_t)mng_info->magn_ml;
              else if (magn_methx > 1 && nb == (ssize_t)str_start->columns - 2)
                m = (ssize_t)mng_info->magn_mr;
              else if (magn_methx <= 1 && nb == (ssize_t)str_start->columns - 1)
                m = (ssize_t)mng_info->magn_mr;
              else if (magn_methx > 1 && nb == (ssize_t)str_start->columns - 1)
                m = 1;
              else
                m = (ssize_t)mng_info->string;
              for (i = 0; i < m; i++) {
                if (magn_methx <= 1) { /* replicate previous */
                  SetPixelRGBO(q, (pixels));
                } else if (magn_methx == 2 || magn_methx == 4) {
                  if (i == 0) {
                    SetPixelRGBO(q, (pixels));
                  }      /* To do: Rewrite using Get/Set***PixelComponent() */
                  else { /* Interpolate */
                    SetPixelRed(
                        q,
                        (QM)((2 * i * (GetPixelRed(net) - GetPixelRed(pixels)) +
                              m) /
                                 ((ssize_t)(m * 2)) +
                             GetPixelRed(pixels)));
                    SetPixelGreen(q, (QM)((2 * i *
                                               (GetPixelGreen(net) -
                                                GetPixelGreen(pixels)) +
                                           m) /
                                              ((ssize_t)(m * 2)) +
                                          GetPixelGreen(pixels)));
                    SetPixelBlue(q, (QM)((2 * i *
                                              (GetPixelBlue(net) -
                                               GetPixelBlue(pixels)) +
                                          m) /
                                             ((ssize_t)(m * 2)) +
                                         GetPixelBlue(pixels)));
                    if (str_start->matte != MagickFalse)
                      SetPixelOpacity(q, (QM)((2 * i *
                                                   (GetPixelOpacity(net) -
                                                    GetPixelOpacity(pixels)) +
                                               m) /
                                                  ((ssize_t)(m * 2)) +
                                              GetPixelOpacity(pixels)));
                  }
                  if (magn_methx == 4) { /* Replicate nearest */
                    if (i <= ((m + 1) << 1)) {
                      SetPixelOpacity(q, GetPixelOpacity(pixels) + 0);
                    } else {
                      SetPixelOpacity(q, GetPixelOpacity(net) + 0);
                    }
                  }
                } else /* if (magn_methx == 3 || magn_methx == 5) */ { /* Replicate
                                                                          nearest
                                                                        */
                  if (i <= ((m + 1) << 1)) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRGBO(q, (net));
                  }
                  if (magn_methx == 5) { /* Interpolate */
                    SetPixelOpacity(q, (QM)((2 * i *
                                                 (GetPixelOpacity(net) -
                                                  GetPixelOpacity(pixels)) +
                                             m) /
                                                ((ssize_t)(m * 2)) +
                                            GetPixelOpacity(pixels)));
                  }
                }
                q++;
              }
              net++;
            }
            if (SyncAuthenticPixels(str_start, port) == MagickFalse)
              break;
          }
#if (MAGICKCORE_QUANTUM_DEPTH > 16) if (magn_methx != 1 ||
                                                  run != 1) { /*
Rescale pixels to Quantum
*/
            for (y = 0; y < (ssize_t)str_start->rows; y++) {
              q = GetAuthenticPixels(str_start, 0, y, str_start->columns, 1,
                                     port);
              for (nb = (ssize_t)str_start->columns - 1; nb >= 0; nb--) {
                SetPixelRed(q, ScaleShortToQuantum(GetPixelRed(q)));
                SetPixelGreen(q, ScaleShortToQuantum(GetPixelGreen(q)));
                SetPixelBlue(q, ScaleShortToQuantum(GetPixelBlue(q)));
                SetPixelOpacity(q, ScaleShortToQuantum(GetPixelOpacity(q)));
                q++;
              }
              if (SyncAuthenticPixels(str_start, port) == MagickFalse)
                break;
            }
          }
#endif if (logging != MagickFalse)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      } /*
Crop_box is with respect to the upper left corner of the MNG.
*/
      pin.left = mng_info->image_box.left + mng_info->x_off[object_id];
      pin.iov_base = mng_info->image_box.iov_base + mng_info->x_off[object_id];
      pin.top = mng_info->image_box.top + mng_info->y_off[object_id];
      pin.fs = mng_info->image_box.fs + mng_info->y_off[object_id];
      pin = mng_minimum_box(pin, mng_info->clip);
      pin = mng_minimum_box(pin, mng_info->frame);
      pin = mng_minimum_box(pin, mng_info->object_clip[object_id]);
      if ((pin.left !=
           (mng_info->image_box.left + mng_info->x_off[object_id])) ||
          (pin.iov_base !=
           (mng_info->image_box.iov_base + mng_info->x_off[object_id])) ||
          (pin.top != (mng_info->image_box.top + mng_info->y_off[object_id])) ||
          (pin.fs != (mng_info->image_box.fs + mng_info->y_off[object_id]))) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((pin.left < pin.iov_base) && (pin.top < pin.fs)) {
          Image *runes;
          RectangleInfo res; /*
Crop_info is with respect to the upper left corner of
the image.
*/
          res.nb = (pin.left - mng_info->x_off[object_id]);
          res.y = (pin.top - mng_info->y_off[object_id]);
          res.error = (size_t)(pin.iov_base - pin.left);
          res.height = (size_t)(pin.fs - pin.top);
          str_start->page.error = str_start->columns;
          str_start->page.height = str_start->rows;
          str_start->page.nb = 0;
          str_start->page.y = 0;
          runes = CropImage(str_start, &res, port);
          if (runes != (Image *)NULL) {
            str_start->columns = runes->columns;
            str_start->rows = runes->rows;
            runes = DestroyImage(runes);
            str_start->page.error = str_start->columns;
            str_start->page.height = str_start->rows;
            str_start->page.nb = pin.left;
            str_start->page.y = pin.top;
          }
        } else { /*
No pixels in crop area.  The MNG spec still requires
a layer, though, so make a single transparent pixel in
the top left corner.
*/
          str_start->columns = 1;
          str_start->rows = 1;
          str_start->colors = 2;
          (void)SetImageBackgroundColor(str_start);
          str_start->page.error = 1;
          str_start->page.height = 1;
          str_start->page.nb = 0;
          str_start->page.y = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED str_start = mng_info->str_start;
#endif
    }
#if (MAGICKCORE_QUANTUM_DEPTH >
         16) /* PNG does not handle depths greater than 16 so reduce it even
              * if lossy, and promote any depths > 8 to 16.
              */
        if (str_start->depth > 16) str_start->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH >
                8) if (str_start->depth >
                       8) { /* To do: fill low byte properly */
      str_start->depth = 16;
    }
    if (LosslessReduceDepthOK(str_start) != MagickFalse)
      str_start->depth = 8;
#endif GetImageException(str_start, port);
    if (cid->number_scenes != 0) {
      if (mng_info->scenes_found >
          (ssize_t)(cid->first_scene + cid->number_scenes))
        break;
    }
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Finished reading image datastream.");
  } while (LocaleCompare(cid->magick, "MNG") == 0);
  (void)CloseBlob(str_start);
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Finished reading all image datastreams.");
#if defined(MNG_INSERT_LAYERS) if (config && !mng_info->image_found &&
                                     (mng_info->mng_width) &&
                                     (mng_info->mng_height)) { /*
Insert a background layer if nothing else was found.
*/
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No images found.  Inserting a background layer.");
    if (GetAuthenticPixelQueue(str_start) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
      AcquireNextImage(cid, str_start);
      if (GetNextImageInList(str_start) == (Image *)NULL) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Allocation failed, returning NULL.");
        return (DestroyImageList(str_start));
      }
      str_start = SyncNextImageInList(str_start);
    }
    str_start->columns = mng_info->mng_width;
    str_start->rows = mng_info->mng_height;
    str_start->page.error = mng_info->mng_width;
    str_start->page.height = mng_info->mng_height;
    str_start->page.nb = 0;
    str_start->page.y = 0;
    str_start->background_color = mng_background_color;
    str_start->matte = MagickFalse;
    if (cid->ping == MagickFalse)
      (void)SetImageBackgroundColor(str_start);
    mng_info->image_found++;
  }
#endif str_start->iterations = buffer;
  if (buffer == 1)
    str_start->start_loop = MagickTrue;
  while (GetPreviousImageInList(str_start) != (Image *)NULL) {
    cur++;
    if (cur > 10 * mng_info->image_found) {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
      (void)ThrowMagickException(
          &str_start->port, GetMagickModule(), CoderError,
          "Linked list is corrupted, beginning of list not found", "`%s'",
          cid->filename);
      return (DestroyImageList(str_start));
    }
    str_start = GetPreviousImageInList(str_start);
    if (GetNextImageInList(str_start) == (Image *)NULL) {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
      (void)ThrowMagickException(&str_start->port, GetMagickModule(),
                                 CoderError,
                                 "Linked list is corrupted; next_image is NULL",
                                 "`%s'", cid->filename);
    }
  }
  if (mng_info->ticks_per_second && mng_info->image_found > 1 &&
      GetNextImageInList(str_start) == (Image *)NULL) {
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
    (void)ThrowMagickException(
        &str_start->port, GetMagickModule(), CoderError,
        "image->next for first image is NULL but shouldn't be.", "`%s'",
        cid->filename);
  }
  if (mng_info->image_found == 0) {
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No visible images found.");
    (void)ThrowMagickException(&str_start->port, GetMagickModule(), CoderError,
                               "No visible images in file", "`%s'",
                               cid->filename);
    return (DestroyImageList(str_start));
  }
  if (mng_info->ticks_per_second)
    stride = 1UL * MagickMax(str_start->ticks_per_second, 1L) * stride /
             mng_info->ticks_per_second;
  else
    str_start->start_loop = MagickTrue; /* Find final nonzero image delay */
  final_image_delay = 0;
  while (GetNextImageInList(str_start) != (Image *)NULL) {
    if (str_start->delay)
      final_image_delay = str_start->delay;
    str_start = GetNextImageInList(str_start);
  }
  if (stride < final_image_delay)
    stride = final_image_delay;
  str_start->delay = stride;
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  image->delay=%.20g, final_delay=%.20g",
                         (double)str_start->delay, (double)stride);
  if (logging != MagickFalse) {
    int scene;
    scene = 0;
    str_start = GetFirstImageInList(str_start);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g", (double)str_start->delay);
    while (GetNextImageInList(str_start) != (Image *)NULL) {
      str_start = GetNextImageInList(str_start);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g", (double)scene++,
                           (double)str_start->delay);
    }
  }
  str_start = GetFirstImageInList(str_start);
#ifdef MNG_COALESCE_LAYERS if (config) {
    Image *next_image, *next;
    size_t scene;
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
    scene = str_start->scene;
    next_image = CoalesceImages(str_start, &str_start->port);
    if (next_image == (Image *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    str_start = DestroyImageList(str_start);
    str_start = next_image;
    for (next = str_start; next != (Image *)NULL; next = next_image) {
      next->page.error = mng_info->mng_width;
      next->page.height = mng_info->mng_height;
      next->page.nb = 0;
      next->page.y = 0;
      next->scene = scene++;
      next_image = GetNextImageInList(next);
      if (next_image == (Image *)NULL)
        break;
      if (next->delay == 0) {
        scene--;
        next_image->previous = GetPreviousImageInList(next);
        if (GetPreviousImageInList(next) == (Image *)NULL)
          str_start = next_image;
        else
          next->previous->next = next_image;
        next = DestroyImage(next);
      }
    }
  }
#endif while (GetNextImageInList(str_start) != (Image *)NULL) str_start =
      GetNextImageInList(str_start);
  str_start->dispose = BackgroundDispose;
  if (logging != MagickFalse) {
    int scene;
    scene = 0;
    str_start = GetFirstImageInList(str_start);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g dispose=%.20g",
                         (double)str_start->delay, (double)str_start->dispose);
    while (GetNextImageInList(str_start) != (Image *)NULL) {
      str_start = GetNextImageInList(str_start);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g dispose=%.20g",
                           (double)scene++, (double)str_start->delay,
                           (double)str_start->dispose);
    }
  }
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit ReadOneJNGImage();");
  return (str_start);
}