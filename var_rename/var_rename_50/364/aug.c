static Image *ReadOneMNGImage(MngInfo *mng_info, const ImageInfo *pb,
                              ExceptionInfo *frame) {
  char page_geometry[MaxTextExtent];
  Image *image;
  MagickBooleanType logging;
  volatile int first_mng_object, object_id, name_len, pat;
  volatile ssize_t second = 0;
  MagickBooleanType mr;
  MagickOffsetType np;
  MngBox default_fb, fb, previous_fb;
#if defined(MNG_INSERT_LAYERS) PixelPacket mng_background_color;
#endif register unsigned char *p;
  register ssize_t i;
  size_t count;
  ssize_t endp;
  volatile short out_len;
#if defined(MNG_INSERT_LAYERS) unsigned int ymax = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS
      mng_background_object = 0,
      #endif reg = 0; /* 0: PNG or JNG; 1: MNG; 2: MNG-LC; 3: MNG-VLC */
  size_t section, unknown5, #if defined (MNG_INSERT_LAYERS) image_height,
      image_width,
      #endif length; /* These delays are all measured in image ticks_per_second,
                      * not in MNG ticks_per_second
                      */
  volatile size_t default_frame_delay, final_delay, bytes_per_pixel,
      frame_delay, #if defined (MNG_INSERT_LAYERS) insert_layers,
      #endif marker = 1, str = 0, request = 0, t = 0;
  previous_fb.user_data = 0;
  previous_fb.bottom = 0;
  previous_fb.left = 0;
  previous_fb.right = 0;
  default_fb.user_data = 0;
  default_fb.bottom = 0;
  default_fb.left = 0;
  default_fb.right = 0;
  logging = LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Enter ReadOneMNGImage()");
  image = mng_info->image;
  if (LocaleCompare(pb->magick, "MNG") == 0) {
    char token[MaxTextExtent]; /* Verify MNG signature.  */
    count = (size_t)ReadBlob(image, 8, (unsigned char *)token);
    if (memcmp(token, "\212MNG\r\n\032\n", 8) != 0)
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* Initialize some nonzero members of the
                                     MngInfo structure.  */
    for (i = 0; i < MNG_MAX_OBJECTS; i++) {
      mng_info->object_clip[i].right = (ssize_t)PNG_UINT_31_MAX;
      mng_info->object_clip[i].bottom = (ssize_t)PNG_UINT_31_MAX;
    }
    mng_info->exists[0] = MagickTrue;
  }
  out_len = (-1);
  first_mng_object = MagickTrue;
  reg = 0;
#if defined(MNG_INSERT_LAYERS) insert_layers =
      MagickFalse; /* should be False when converting or mogrifying */
#endif default_frame_delay = 0;
  section = 0;
  frame_delay = 0;
  final_delay = 1;
  mng_info->ticks_per_second = 1UL * image->ticks_per_second;
  object_id = 0;
  pat = MagickFalse;
  name_len = MagickFalse;
  mng_info->framing_mode = 1;
#if defined(MNG_INSERT_LAYERS) ymax = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) mng_background_color =
      image->background_color;
#endif default_fb = mng_info->frame;
  previous_fb = mng_info->frame;
  do {
    char one[MaxTextExtent];
    if (LocaleCompare(pb->magick, "MNG") == 0) {
      unsigned char *file_size; /*
Read a new chunk.
*/
      one[0] = '\0';
      (void)ConcatenateMagickString(one, "errr", MaxTextExtent);
      length = ReadBlobMSBLong(image);
      count = (size_t)ReadBlob(image, 4, (unsigned char *)one);
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             one[0], one[1], one[2], one[3], (double)length);
      if (length > PNG_UINT_31_MAX) {
        mr = MagickFalse;
        break;
      }
      if (count == 0)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      p = NULL;
      file_size = (unsigned char *)NULL;
      if (length != 0) {
        file_size = (unsigned char *)AcquireQuantumMemory(
            length + MagickPathExtent, sizeof(*file_size));
        if (file_size == (unsigned char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (i = 0; i < (ssize_t)length; i++) {
          int y;
          y = ReadBlobByte(image);
          if (y == EOF)
            break;
          file_size[i] = (unsigned char)y;
        }
        p = file_size;
      }
      (void)ReadBlobMSBLong(image); /* read crc word */
#if !defined(JNG_SUPPORTED) if (memcmp(one, mng_JHDR, 4) == 0) {
        pat = MagickTrue;
        if (mng_info->jhdr_warning == 0)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", image->filename);
        mng_info->jhdr_warning++;
      }
#endif if (memcmp(one, mng_DHDR, 4) == 0) {
        pat = MagickTrue;
        if (mng_info->dhdr_warning == 0)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     image->filename);
        mng_info->dhdr_warning++;
      }
      if (memcmp(one, mng_MEND, 4) == 0)
        break;
      if (pat) {
        if (memcmp(one, mng_IEND, 4) == 0)
          pat = MagickFalse;
        if (length != 0)
          file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (memcmp(one, mng_MHDR, 4) == 0) {
        if (length != 28) {
          file_size = (unsigned char *)RelinquishMagickMemory(file_size);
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
              1UL * image->ticks_per_second / mng_info->ticks_per_second;
        frame_delay = default_frame_delay;
        str = 0; /* Skip nominal layer count, frame count, and play time */
        p += 16;
        str = (size_t)mng_get_long(p);
        reg = 1; /* Full MNG */
        if ((str != 0) && ((str | 11) == 11))
          reg = 2; /* LC */
        if ((str != 0) && ((str | 9) == 9))
          reg = 3; /* VLC */
#if defined(MNG_INSERT_LAYERS) if (reg != 3) insert_layers = MagickTrue;
#endif if (GetAuthenticPixelQueue(image) !=
                   (PixelPacket *)NULL) { /* Allocate next image structure.  */
          AcquireNextImage(pb, image);
          if (GetNextImageInList(image) == (Image *)NULL)
            return (DestroyImageList(image));
          image = SyncNextImageInList(image);
          mng_info->image = image;
        }
        if ((mng_info->mng_width > 65535L) || (mng_info->mng_height > 65535L)) {
          file_size = (unsigned char *)RelinquishMagickMemory(file_size);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(page_geometry, MaxTextExtent,
                                 "%.20gx%.20g+0+0", (double)mng_info->mng_width,
                                 (double)mng_info->mng_height);
        mng_info->frame.left = 0;
        mng_info->frame.right = (ssize_t)mng_info->mng_width;
        mng_info->frame.user_data = 0;
        mng_info->frame.bottom = (ssize_t)mng_info->mng_height;
        mng_info->clip = default_fb = previous_fb = mng_info->frame;
        for (i = 0; i < MNG_MAX_OBJECTS; i++)
          mng_info->object_clip[i] = mng_info->frame;
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_TERM, 4) == 0) {
        int table_id = 0;
        if (length != 0)
          table_id = p[0];
        if (table_id == 3 && length > 8) {
          final_delay = (png_uint_32)mng_get_long(&p[2]);
          marker = (png_uint_32)mng_get_long(&p[6]);
          if (marker == PNG_UINT_31_MAX)
            marker = 0;
          image->iterations = marker;
          name_len = MagickTrue;
        }
        if (logging != MagickFalse) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", table_id,
              (double)final_delay, (double)image->iterations);
        }
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_DEFI, 4) == 0) {
        if (reg == 3)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError,
                                     "DEFI chunk found in MNG-VLC datastream",
                                     "`%s'", image->filename);
        if (length > 1) {
          object_id = (p[0] << 8) | p[1];
          if (reg == 2 && object_id != 0)
            (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", image->filename);
          if (object_id > MNG_MAX_OBJECTS) { /*
Instead of using a warning we should allocate a larger
MngInfo structure and continue.
*/
            (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", image->filename);
            object_id = MNG_MAX_OBJECTS;
          }
          if (mng_info->exists[object_id])
            if (mng_info->frozen[object_id]) {
              file_size = (unsigned char *)RelinquishMagickMemory(file_size);
              (void)ThrowMagickException(
                  &image->frame, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  image->filename);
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
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_bKGD, 4) == 0) {
        mng_info->have_global_bkgd = MagickFalse;
        if (length > 5) {
          mng_info->mng_global_bkgd.im =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_info->mng_global_bkgd.green =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_info->mng_global_bkgd.blue =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_info->have_global_bkgd = MagickTrue;
        }
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_BACK, 4) == 0) {
#if defined(MNG_INSERT_LAYERS) if (length > 6) ymax = p[6];
        else ymax = 0;
        if (ymax && length > 5) {
          mng_background_color.im =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_background_color.green =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_background_color.blue =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_background_color.bin = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (length > 8) mng_background_object =
            (p[7] << 8) | p[8];
#endif #endif file_size =
            (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_PLTE, 4) == 0) { /* Read global PLTE.  */
        if (length && (length < 769)) {
          if (mng_info->global_plte == (png_colorp)NULL)
            mng_info->global_plte = (png_colorp)AcquireQuantumMemory(
                256, sizeof(*mng_info->global_plte));
          for (i = 0; i < (ssize_t)(length / 3); i++) {
            mng_info->global_plte[i].im = p[3 * i];
            mng_info->global_plte[i].green = p[3 * i + 1];
            mng_info->global_plte[i].blue = p[3 * i + 2];
          }
          mng_info->exception = (unsigned int)(length / 3);
        }
#ifdef MNG_LOOSE for (; i < 256; i++) {
          mng_info->global_plte[i].im = i;
          mng_info->global_plte[i].green = i;
          mng_info->global_plte[i].blue = i;
        }
        if (length != 0)
          mng_info->exception = 256;
#endif else mng_info - > exception = 0;
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_tRNS, 4) == 0) { /* read global tRNS */
        if (length > 0 && length < 257)
          for (i = 0; i < (ssize_t)length; i++)
            mng_info->global_trns[i] = p[i];
#ifdef MNG_LOOSE for (; i < 256; i++) mng_info->global_trns[i] = 255;
#endif mng_info->global_trns_length = (unsigned int)length;
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_gAMA, 4) == 0) {
        if (length == 4) {
          ssize_t override;
          override = mng_get_long(p);
          mng_info->global_gamma = ((float) override) * 0.00001;
          mng_info->have_global_gama = MagickTrue;
        } else
          mng_info->have_global_gama = MagickFalse;
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_cHRM, 4) == 0) { /* Read global cHRM */
        if (length == 32) {
          mng_info->global_chrm.white_point.x = 0.00001 * mng_get_long(p);
          mng_info->global_chrm.white_point.y = 0.00001 * mng_get_long(&p[4]);
          mng_info->global_chrm.hdr.x = 0.00001 * mng_get_long(&p[8]);
          mng_info->global_chrm.hdr.y = 0.00001 * mng_get_long(&p[12]);
          mng_info->global_chrm.green_primary.x =
              0.00001 * mng_get_long(&p[16]);
          mng_info->global_chrm.green_primary.y =
              0.00001 * mng_get_long(&p[20]);
          mng_info->global_chrm.flags.x = 0.00001 * mng_get_long(&p[24]);
          mng_info->global_chrm.flags.y = 0.00001 * mng_get_long(&p[28]);
          mng_info->have_global_chrm = MagickTrue;
        } else
          mng_info->have_global_chrm = MagickFalse;
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_sRGB, 4) == 0) { /*
Read global sRGB.
*/
        if (length != 0) {
          mng_info->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(p[0]);
          mng_info->have_global_srgb = MagickTrue;
        } else
          mng_info->have_global_srgb = MagickFalse;
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_iCCP, 4) == 0) { /* To do: */ /*
Read global iCCP.
*/
        if (length != 0)
          file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_FRAM, 4) == 0) {
        if (reg == 3)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError,
                                     "FRAM chunk found in MNG-VLC datastream",
                                     "`%s'", image->filename);
        if ((mng_info->framing_mode == 2) || (mng_info->framing_mode == 4))
          image->delay = frame_delay;
        frame_delay = default_frame_delay;
        unknown5 = section;
        fb = default_fb;
        if (length > 0)
          if (p[0])
            mng_info->framing_mode = p[0];
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", mng_info->framing_mode);
        if (length > 6) { /* Note the delay and frame clipping boundaries.  */
          p++;            /* framing mode */
          while (*p && ((p - file_size) < (ssize_t)length))
            p++; /* frame name */
          p++;   /* frame name terminator */
          if ((p - file_size) < (ssize_t)(length - 4)) {
            int rc, change_timeout, expr;
            rc = (*p++);
            change_timeout = (*p++);
            expr = (*p++);
            p++; /* change_sync */
            if (rc && (p - file_size) < (ssize_t)(length - 4)) {
              frame_delay = 1UL * image->ticks_per_second * mng_get_long(p);
              if (mng_info->ticks_per_second != 0)
                frame_delay /= mng_info->ticks_per_second;
              else
                frame_delay = PNG_UINT_31_MAX;
              if (rc == 2)
                default_frame_delay = frame_delay;
              p += 4;
              if (logging != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g",
                                     (double)frame_delay);
            }
            if (change_timeout && (p - file_size) < (ssize_t)(length - 4)) {
              unknown5 = 1UL * image->ticks_per_second * mng_get_long(p);
              if (mng_info->ticks_per_second != 0)
                unknown5 /= mng_info->ticks_per_second;
              else
                unknown5 = PNG_UINT_31_MAX;
              if (change_timeout == 2)
                section = unknown5;
              p += 4;
              if (logging != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g",
                                     (double)unknown5);
            }
            if (expr && (p - file_size) < (ssize_t)(length - 17)) {
              fb = mng_read_box(previous_fb, (char)p[0], &p[1]);
              p += 17;
              previous_fb = fb;
              if (logging != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)fb.left, (double)fb.right, (double)fb.user_data,
                    (double)fb.bottom);
              if (expr == 2)
                default_fb = fb;
            }
          }
        }
        mng_info->clip = fb;
        mng_info->clip = mng_minimum_box(fb, mng_info->frame);
        t = (size_t)(mng_info->clip.right - mng_info->clip.left);
        request = (size_t)(mng_info->clip.bottom - mng_info->clip.user_data); /*
Insert a background layer behind the frame if framing_mode is 4.
*/
#if defined(MNG_INSERT_LAYERS) if (logging != MagickFalse)(void)
            LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   subframe_width=%.20g, subframe_height=%.20g",
                           (double)t, (double)request);
        if (insert_layers && (mng_info->framing_mode == 4) &&
            (t) & &(request)) { /* Allocate next image structure.  */
          if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
            AcquireNextImage(pb, image);
            if (GetNextImageInList(image) == (Image *)NULL)
              return (DestroyImageList(image));
            image = SyncNextImageInList(image);
          }
          mng_info->image = image;
          if (name_len) {
            image->start_loop = MagickTrue;
            image->iterations = marker;
            name_len = MagickFalse;
          } else
            image->start_loop = MagickFalse;
          image->columns = t;
          image->rows = request;
          image->page.byte = t;
          image->page.height = request;
          image->page.x = mng_info->clip.left;
          image->page.y = mng_info->clip.user_data;
          image->background_color = mng_background_color;
          image->matte = MagickFalse;
          image->delay = 0;
          (void)SetImageBackgroundColor(image);
          if (logging != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)mng_info->clip.left, (double)mng_info->clip.right,
                (double)mng_info->clip.user_data,
                (double)mng_info->clip.bottom);
        }
#endif file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_CLIP, 4) == 0) {
        unsigned int first_object, ctx; /*
Read CLIP.
*/
        if (length > 3) {
          first_object = (p[0] << 8) | p[1];
          ctx = (p[2] << 8) | p[3];
          p += 4;
          for (i = (int)first_object; i <= (int)ctx; i++) {
            if (mng_info->exists[i] && !mng_info->frozen[i]) {
              MngBox dev;
              dev = mng_info->object_clip[i];
              if ((p - file_size) < (ssize_t)(length - 17))
                mng_info->object_clip[i] = mng_read_box(dev, (char)p[0], &p[1]);
            }
          }
        }
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_SAVE, 4) == 0) {
        for (i = 1; i < MNG_MAX_OBJECTS; i++)
          if (mng_info->exists[i]) {
            mng_info->frozen[i] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if (mng_info->ob[i] != (MngBuffer *)NULL)
                mng_info->ob[i]->frozen = MagickTrue;
#endif
          }
        if (length != 0)
          file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if ((memcmp(one, mng_DISC, 4) == 0) ||
          (memcmp(one, mng_SEEK, 4) == 0)) { /* Read DISC or SEEK.  */
        if ((length == 0) || !memcmp(one, mng_SEEK, 4)) {
          for (i = 1; i < MNG_MAX_OBJECTS; i++)
            MngInfoDiscardObject(mng_info, i);
        } else {
          register ssize_t stats;
          for (stats = 1; stats < (ssize_t)length; stats += 2) {
            i = p[stats - 1] << 8 | p[stats];
            MngInfoDiscardObject(mng_info, i);
          }
        }
        if (length != 0)
          file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_MOVE, 4) == 0) {
        size_t first_object, ctx; /* read MOVE */
        if (length > 3) {
          first_object = (p[0] << 8) | p[1];
          ctx = (p[2] << 8) | p[3];
          p += 4;
          for (i = (ssize_t)first_object; i <= (ssize_t)ctx; i++) {
            if (mng_info->exists[i] && !mng_info->frozen[i] &&
                (p - file_size) < (ssize_t)(length - 8)) {
              MngPair pid;
              MngPair old_pair;
              old_pair.ssl = mng_info->x_off[i];
              old_pair.iov = mng_info->y_off[i];
              pid = mng_read_pair(old_pair, (int)p[0], &p[1]);
              mng_info->x_off[i] = pid.ssl;
              mng_info->y_off[i] = pid.iov;
            }
          }
        }
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_LOOP, 4) == 0) {
        ssize_t loop_iters = 1;
        if (length > 4) {
          endp = file_size[0];
          mng_info->loop_active[endp] = 1;
              /* mark loop active */ /* Record starting point.  */
          loop_iters = mng_get_long(&file_size[1]);
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)endp, (double)loop_iters);
          if (loop_iters == 0)
            out_len = endp;
          else {
            mng_info->loop_jump[endp] = TellBlob(image);
            mng_info->loop_count[endp] = loop_iters;
          }
          mng_info->loop_iteration[endp] = 0;
        }
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_ENDL, 4) == 0) {
        if (length > 0) {
          endp = file_size[0];
          if (out_len > 0) {
            if (out_len == endp) { /*
Found end of zero-iteration loop.
*/
              out_len = (-1);
              mng_info->loop_active[endp] = 0;
            }
          } else {
            if (mng_info->loop_active[endp] == 1) {
              mng_info->loop_count[endp]--;
              mng_info->loop_iteration[endp]++;
              if (logging != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)endp, (double)mng_info->loop_count[endp]);
              if (mng_info->loop_count[endp] != 0) {
                np = SeekBlob(image, mng_info->loop_jump[endp], SEEK_SET);
                if (np < 0) {
                  file_size =
                      (unsigned char *)RelinquishMagickMemory(file_size);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short last_level; /*
Finished loop.
*/
                mng_info->loop_active[endp] = 0;
                last_level = (-1);
                for (i = 0; i < endp; i++)
                  if (mng_info->loop_active[i] == 1)
                    last_level = (short)i;
                endp = last_level;
              }
            }
          }
        }
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_CLON, 4) == 0) {
        if (mng_info->clon_warning == 0)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->clon_warning++;
      }
      if (memcmp(one, mng_MAGN, 4) == 0) {
        png_uint_16 magn_first, magn_last, pixels, passwd, magn_mr,
            unpack_streams, green, magn_my, magn_methx, to;
        if (length > 1)
          magn_first = (p[0] << 8) | p[1];
        else
          magn_first = 0;
        if (length > 3)
          magn_last = (p[2] << 8) | p[3];
        else
          magn_last = magn_first;
#ifndef MNG_OBJECT_BUFFERS if (magn_first ||
                                       magn_last) if (mng_info->magn_warning ==
                                                      0) {
          (void)ThrowMagickException(
              &image->frame, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              image->filename);
          mng_info->magn_warning++;
        }
#endif if (length > 4) magn_methx = p[4];
        else magn_methx = 0;
        if (length > 6)
          green = (p[5] << 8) | p[6];
        else
          green = 1;
        if (green == 0)
          green = 1;
        if (length > 8)
          magn_my = (p[7] << 8) | p[8];
        else
          magn_my = green;
        if (magn_my == 0)
          magn_my = 1;
        if (length > 10)
          passwd = (p[9] << 8) | p[10];
        else
          passwd = green;
        if (passwd == 0)
          passwd = 1;
        if (length > 12)
          magn_mr = (p[11] << 8) | p[12];
        else
          magn_mr = green;
        if (magn_mr == 0)
          magn_mr = 1;
        if (length > 14)
          unpack_streams = (p[13] << 8) | p[14];
        else
          unpack_streams = magn_my;
        if (unpack_streams == 0)
          unpack_streams = 1;
        if (length > 16)
          pixels = (p[15] << 8) | p[16];
        else
          pixels = magn_my;
        if (pixels == 0)
          pixels = 1;
        if (length > 17)
          to = p[17];
        else
          to = magn_methx;
        if (magn_methx > 5 || to > 5)
          if (mng_info->magn_warning == 0) {
            (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", image->filename);
            mng_info->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS /* Magnify existing objects in the range
                                     magn_first to magn_last */
            #endif if (magn_first == 0 ||
                       magn_last == 0) { /* Save the magnification factors for
                                            object 0 */
          mng_info->pixels = pixels;
          mng_info->passwd = passwd;
          mng_info->magn_mr = magn_mr;
          mng_info->unpack_streams = unpack_streams;
          mng_info->green = green;
          mng_info->magn_my = magn_my;
          mng_info->magn_methx = magn_methx;
          mng_info->to = to;
        }
      }
      if (memcmp(one, mng_PAST, 4) == 0) {
        if (mng_info->past_warning == 0)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->past_warning++;
      }
      if (memcmp(one, mng_SHOW, 4) == 0) {
        if (mng_info->show_warning == 0)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->show_warning++;
      }
      if (memcmp(one, mng_sBIT, 4) == 0) {
        if (length < 4)
          mng_info->have_global_sbit = MagickFalse;
        else {
          mng_info->global_sbit.csum = p[0];
          mng_info->global_sbit.im = p[0];
          mng_info->global_sbit.green = p[1];
          mng_info->global_sbit.blue = p[2];
          mng_info->global_sbit.alpha = p[3];
          mng_info->have_global_sbit = MagickTrue;
        }
      }
      if (memcmp(one, mng_pHYs, 4) == 0) {
        if (length > 8) {
          mng_info->global_x_pixels_per_unit = (size_t)mng_get_long(p);
          mng_info->global_y_pixels_per_unit = (size_t)mng_get_long(&p[4]);
          mng_info->global_phys_unit_type = p[8];
          mng_info->have_global_phys = MagickTrue;
        } else
          mng_info->have_global_phys = MagickFalse;
      }
      if (memcmp(one, mng_pHYg, 4) == 0) {
        if (mng_info->phyg_warning == 0)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", image->filename);
        mng_info->phyg_warning++;
      }
      if (memcmp(one, mng_BASI, 4) == 0) {
        pat = MagickTrue;
        if (mng_info->basi_warning == 0)
          (void)ThrowMagickException(&image->frame, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (length > 11) {
          s = (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
          basi_height =
              (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
          row = p[8];
          basi_compression_method = p[9];
          uint64_t = p[10];
          basi_interlace_method = p[11];
        }
        if (length > 13)
          basi_red = (p[12] << 8) & p[13];
        else
          basi_red = 0;
        if (length > 15)
          base = (p[14] << 8) & p[15];
        else
          base = 0;
        if (length > 17)
          tag_value = (p[16] << 8) & p[17];
        else
          tag_value = 0;
        if (length > 19)
          basi_alpha = (p[18] << 8) & p[19];
        else {
          if (basi_sample_depth == 16)
            basi_alpha = 65535L;
          else
            basi_alpha = 255;
        }
        if (length > 20)
          basi_viewable = p[20];
        else
          basi_viewable = 0;
#endif file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
      if (memcmp(one, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(one, mng_JHDR, 4) #endif) { /* Not an IHDR or JHDR chunk */
        if (length != 0)
          file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      } /* Process IHDR */
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", one[0], one[1],
                             one[2], one[3]);
      mng_info->exists[object_id] = MagickTrue;
      mng_info->viewable[object_id] = MagickTrue;
      if (mng_info->invisible[object_id]) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        pat = MagickTrue;
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (length < 8) {
        file_size = (unsigned char *)RelinquishMagickMemory(file_size);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      image_width = (size_t)mng_get_long(p);
      image_height = (size_t)mng_get_long(&p[4]);
#endif file_size = (unsigned char *)RelinquishMagickMemory(file_size); /*
Insert a transparent background layer behind the entire animation
if it is not full screen.
*/
#if defined(MNG_INSERT_LAYERS) if (insert_layers && reg &&
                                         first_mng_object) {
        if ((mng_info->clip.left > 0) || (mng_info->clip.user_data > 0) ||
            (image_width < mng_info->mng_width) ||
            (mng_info->clip.right < (ssize_t)mng_info->mng_width) ||
            (image_height < mng_info->mng_height) ||
            (mng_info->clip.bottom < (ssize_t)mng_info->mng_height)) {
          if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
            AcquireNextImage(pb, image);
            if (GetNextImageInList(image) == (Image *)NULL)
              return (DestroyImageList(image));
            image = SyncNextImageInList(image);
          }
          mng_info->image = image;
          if (name_len) {
            image->start_loop = MagickTrue;
            image->iterations = marker;
            name_len = MagickFalse;
          } else
            image->start_loop = MagickFalse; /* Make a background rectangle.  */
          image->delay = 0;
          image->columns = mng_info->mng_width;
          image->rows = mng_info->mng_height;
          image->page.byte = mng_info->mng_width;
          image->page.height = mng_info->mng_height;
          image->page.x = 0;
          image->page.y = 0;
          image->background_color = mng_background_color;
          (void)SetImageBackgroundColor(image);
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
      if (insert_layers && (mng_info->framing_mode == 3) && (t) & &(request) &&
          (str == 0 || (str & 0x08))) {
        if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
          AcquireNextImage(pb, image);
          if (GetNextImageInList(image) == (Image *)NULL)
            return (DestroyImageList(image));
          image = SyncNextImageInList(image);
        }
        mng_info->image = image;
        if (name_len) {
          image->start_loop = MagickTrue;
          image->iterations = marker;
          name_len = MagickFalse;
        } else
          image->start_loop = MagickFalse;
        image->delay = 0;
        image->columns = t;
        image->rows = request;
        image->page.byte = t;
        image->page.height = request;
        image->page.x = mng_info->clip.left;
        image->page.y = mng_info->clip.user_data;
        image->background_color = mng_background_color;
        image->matte = MagickFalse;
        (void)SetImageBackgroundColor(image);
        if (logging != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Insert background layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
              (double)mng_info->clip.left, (double)mng_info->clip.right,
              (double)mng_info->clip.user_data, (double)mng_info->clip.bottom);
      }
#endif /* MNG_INSERT_LAYERS */ first_mng_object = MagickFalse;
      if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
        AcquireNextImage(pb, image);
        if (GetNextImageInList(image) == (Image *)NULL)
          return (DestroyImageList(image));
        image = SyncNextImageInList(image);
      }
      mng_info->image = image;
      mr = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                            GetBlobSize(image));
      if (mr == MagickFalse)
        break;
      if (name_len) {
        image->start_loop = MagickTrue;
        name_len = MagickFalse;
      } else
        image->start_loop = MagickFalse;
      if (mng_info->framing_mode == 1 || mng_info->framing_mode == 3) {
        image->delay = frame_delay;
        frame_delay = default_frame_delay;
      } else
        image->delay = 0;
      image->page.byte = mng_info->mng_width;
      image->page.height = mng_info->mng_height;
      image->page.x = mng_info->x_off[object_id];
      image->page.y = mng_info->y_off[object_id];
      image->iterations = marker; /*
Seek back to the beginning of the IHDR or JHDR chunk's length field.
*/
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Seeking back to beginning of %c%c%c%c chunk",
                             one[0], one[1], one[2], one[3]);
      np = SeekBlob(image, -((ssize_t)length + 12), SEEK_CUR);
      if (np < 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    mng_info->image = image;
    mng_info->reg = reg;
    mng_info->object_id = object_id;
    if (memcmp(one, mng_IHDR, 4) == 0)
      image = ReadOnePNGImage(mng_info, pb, frame);
#if defined(JNG_SUPPORTED) else image =
        ReadOneJNGImage(mng_info, pb, frame);
#endif if (image == (Image *)NULL) {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "exit ReadJNGImage() with error");
      return ((Image *)NULL);
    }
    if (image->columns == 0 || image->rows == 0) {
      (void)CloseBlob(image);
      return (DestroyImageList(image));
    }
    mng_info->image = image;
    if (reg) {
      MngBox prefix;
      if (mng_info->magn_methx || mng_info->to) {
        png_uint_32 address, sin_port;
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Processing MNG MAGN chunk");
        if (mng_info->magn_methx == 1) {
          sin_port = mng_info->passwd;
          if (image->columns > 1)
            sin_port += mng_info->magn_mr;
          if (image->columns > 2)
            sin_port += (png_uint_32)((image->columns - 2) * (mng_info->green));
        } else {
          sin_port = (png_uint_32)image->columns;
          if (image->columns > 1)
            sin_port += mng_info->passwd - 1;
          if (image->columns > 2)
            sin_port += mng_info->magn_mr - 1;
          if (image->columns > 3)
            sin_port +=
                (png_uint_32)((image->columns - 3) * (mng_info->green - 1));
        }
        if (mng_info->to == 1) {
          address = mng_info->unpack_streams;
          if (image->rows > 1)
            address += mng_info->pixels;
          if (image->rows > 2)
            address += (png_uint_32)((image->rows - 2) * (mng_info->magn_my));
        } else {
          address = (png_uint_32)image->rows;
          if (image->rows > 1)
            address += mng_info->unpack_streams - 1;
          if (image->rows > 2)
            address += mng_info->pixels - 1;
          if (image->rows > 3)
            address +=
                (png_uint_32)((image->rows - 3) * (mng_info->magn_my - 1));
        }
        if (address > image->rows || sin_port > image->columns) {
          Image *large_image;
          int yy;
          ssize_t m, y;
          register ssize_t x;
          register PixelPacket *n, *q;
          PixelPacket *ci, *priv;
          png_uint_16 magn_methx, to; /* Allocate next image structure.  */
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Allocate magnified image");
          AcquireNextImage(pb, image);
          if (GetNextImageInList(image) == (Image *)NULL)
            return (DestroyImageList(image));
          large_image = SyncNextImageInList(image);
          large_image->columns = sin_port;
          large_image->rows = address;
          magn_methx = mng_info->magn_methx;
          to = mng_info->to;
#if (MAGICKCORE_QUANTUM_DEPTH >
               16) #define QM unsigned short if (magn_methx != 1 ||
                                                 to != 1) { /*
Scale pixels to unsigned shorts to prevent
overflow of intermediate values of interpolations
*/
            for (y = 0; y < (ssize_t)image->rows; y++) {
              q = GetAuthenticPixels(image, 0, y, image->columns, 1, frame);
              for (x = (ssize_t)image->columns - 1; x >= 0; x--) {
                SetPixelRed(q, ScaleQuantumToShort(GetPixelRed(q)));
                SetPixelGreen(q, ScaleQuantumToShort(GetPixelGreen(q)));
                SetPixelBlue(q, ScaleQuantumToShort(GetPixelBlue(q)));
                SetPixelOpacity(q, ScaleQuantumToShort(GetPixelOpacity(q)));
                q++;
              }
              if (SyncAuthenticPixels(image, frame) == MagickFalse)
                break;
            }
          }
#else #define QM Quantum #endif if (image->matte != MagickFalse)(void)
              SetImageBackgroundColor(large_image);
          else {
            large_image->background_color.bin = OpaqueOpacity;
            (void)SetImageBackgroundColor(large_image);
            if (magn_methx == 4)
              magn_methx = 2;
            if (magn_methx == 5)
              magn_methx = 3;
            if (to == 4)
              to = 2;
            if (to == 5)
              to = 3;
          } /* magnify the rows into the right side of the large image */
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the rows to %.20g",
                                 (double)large_image->rows);
          m = (ssize_t)mng_info->unpack_streams;
          yy = 0;
          length = (size_t)image->columns;
          ci = (PixelPacket *)AcquireQuantumMemory(length, sizeof(*ci));
          priv = (PixelPacket *)AcquireQuantumMemory(length, sizeof(*priv));
          if ((priv == (PixelPacket *)NULL) || (ci == (PixelPacket *)NULL)) {
            image = DestroyImageList(image);
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          }
          n = GetAuthenticPixels(image, 0, 0, image->columns, 1, frame);
          (void)CopyMagickMemory(ci, n, length);
          for (y = 0; y < (ssize_t)image->rows; y++) {
            if (y == 0)
              m = (ssize_t)mng_info->unpack_streams;
            else if (to > 1 && y == (ssize_t)image->rows - 2)
              m = (ssize_t)mng_info->pixels;
            else if (to <= 1 && y == (ssize_t)image->rows - 1)
              m = (ssize_t)mng_info->pixels;
            else if (to > 1 && y == (ssize_t)image->rows - 1)
              m = 1;
            else
              m = (ssize_t)mng_info->magn_my;
            n = priv;
            priv = ci;
            ci = n;
            if (y < (ssize_t)image->rows - 1) {
              n = GetAuthenticPixels(image, 0, y + 1, image->columns, 1, frame);
              (void)CopyMagickMemory(ci, n, length);
            }
            for (i = 0; i < m; i++, yy++) {
              register PixelPacket *pixels;
              assert(yy < (ssize_t)large_image->rows);
              pixels = priv;
              n = ci;
              q = GetAuthenticPixels(large_image, 0, yy, large_image->columns,
                                     1, frame);
              q += (large_image->columns - image->columns);
              for (x = (ssize_t)image->columns - 1; x >= 0;
                   x--) { /* To do: get color as function of indexes[x] */ /*
if (image->storage_class == PseudoClass)
{
}
*/
                if (to <= 1) { /* replicate previous */
                  SetPixelRGBO(q, (pixels));
                } else if (to == 2 || to == 4) {
                  if (i == 0) {
                    SetPixelRGBO(q, (pixels));
                  } else { /* Interpolate */
                    SetPixelRed(q, ((QM)(((ssize_t)(2 * i *
                                                    (GetPixelRed(n) -
                                                     GetPixelRed(pixels) + m)) /
                                              ((ssize_t)(m * 2)) +
                                          GetPixelRed(pixels)))));
                    SetPixelGreen(
                        q, ((QM)(((ssize_t)(2 * i *
                                            (GetPixelGreen(n) -
                                             GetPixelGreen(pixels) + m)) /
                                      ((ssize_t)(m * 2)) +
                                  GetPixelGreen(pixels)))));
                    SetPixelBlue(q,
                                 ((QM)(((ssize_t)(2 * i *
                                                  (GetPixelBlue(n) -
                                                   GetPixelBlue(pixels) + m)) /
                                            ((ssize_t)(m * 2)) +
                                        GetPixelBlue(pixels)))));
                    if (image->matte != MagickFalse)
                      SetPixelOpacity(
                          q, ((QM)(((ssize_t)(2 * i *
                                              (GetPixelOpacity(n) -
                                               GetPixelOpacity(pixels) + m)) /
                                        ((ssize_t)(m * 2)) +
                                    GetPixelOpacity(pixels)))));
                  }
                  if (to == 4) { /* Replicate nearest */
                    if (i <= ((m + 1) << 1))
                      SetPixelOpacity(q, (*pixels).bin + 0);
                    else
                      SetPixelOpacity(q, (*n).bin + 0);
                  }
                } else /* if (magn_methy == 3 || magn_methy == 5) */ { /* Replicate
                                                                          nearest
                                                                        */
                  if (i <= ((m + 1) << 1)) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRGBO(q, (n));
                  }
                  if (to == 5) {
                    SetPixelOpacity(
                        q, (QM)(((ssize_t)(2 * i *
                                               (GetPixelOpacity(n) -
                                                GetPixelOpacity(pixels)) +
                                           m)) /
                                    ((ssize_t)(m * 2)) +
                                GetPixelOpacity(pixels)));
                  }
                }
                n++;
                q++;
                pixels++;
              } /* x */
              if (SyncAuthenticPixels(large_image, frame) == 0)
                break;
            } /* i */
          }   /* y */
          priv = (PixelPacket *)RelinquishMagickMemory(priv);
          ci = (PixelPacket *)RelinquishMagickMemory(ci);
          length = image->columns;
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Delete original image");
          DeleteImageFromList(&image);
          image = large_image;
          mng_info->image = image; /* magnify the columns */
          if (logging != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the columns to %.20g",
                                 (double)image->columns);
          for (y = 0; y < (ssize_t)image->rows; y++) {
            register PixelPacket *pixels;
            q = GetAuthenticPixels(image, 0, y, image->columns, 1, frame);
            pixels = q + (image->columns - length);
            n = pixels + 1;
            for (x = (ssize_t)(image->columns - length);
                 x < (ssize_t)image->columns;
                 x++) { /* To do: Rewrite using Get/Set***PixelComponent() */
              if (x == (ssize_t)(image->columns - length))
                m = (ssize_t)mng_info->passwd;
              else if (magn_methx > 1 && x == (ssize_t)image->columns - 2)
                m = (ssize_t)mng_info->magn_mr;
              else if (magn_methx <= 1 && x == (ssize_t)image->columns - 1)
                m = (ssize_t)mng_info->magn_mr;
              else if (magn_methx > 1 && x == (ssize_t)image->columns - 1)
                m = 1;
              else
                m = (ssize_t)mng_info->green;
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
                        (QM)((2 * i * (GetPixelRed(n) - GetPixelRed(pixels)) +
                              m) /
                                 ((ssize_t)(m * 2)) +
                             GetPixelRed(pixels)));
                    SetPixelGreen(q, (QM)((2 * i *
                                               (GetPixelGreen(n) -
                                                GetPixelGreen(pixels)) +
                                           m) /
                                              ((ssize_t)(m * 2)) +
                                          GetPixelGreen(pixels)));
                    SetPixelBlue(
                        q,
                        (QM)((2 * i * (GetPixelBlue(n) - GetPixelBlue(pixels)) +
                              m) /
                                 ((ssize_t)(m * 2)) +
                             GetPixelBlue(pixels)));
                    if (image->matte != MagickFalse)
                      SetPixelOpacity(q, (QM)((2 * i *
                                                   (GetPixelOpacity(n) -
                                                    GetPixelOpacity(pixels)) +
                                               m) /
                                                  ((ssize_t)(m * 2)) +
                                              GetPixelOpacity(pixels)));
                  }
                  if (magn_methx == 4) { /* Replicate nearest */
                    if (i <= ((m + 1) << 1)) {
                      SetPixelOpacity(q, GetPixelOpacity(pixels) + 0);
                    } else {
                      SetPixelOpacity(q, GetPixelOpacity(n) + 0);
                    }
                  }
                } else /* if (magn_methx == 3 || magn_methx == 5) */ { /* Replicate
                                                                          nearest
                                                                        */
                  if (i <= ((m + 1) << 1)) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRGBO(q, (n));
                  }
                  if (magn_methx == 5) { /* Interpolate */
                    SetPixelOpacity(q, (QM)((2 * i *
                                                 (GetPixelOpacity(n) -
                                                  GetPixelOpacity(pixels)) +
                                             m) /
                                                ((ssize_t)(m * 2)) +
                                            GetPixelOpacity(pixels)));
                  }
                }
                q++;
              }
              n++;
            }
            if (SyncAuthenticPixels(image, frame) == MagickFalse)
              break;
          }
#if (MAGICKCORE_QUANTUM_DEPTH > 16) if (magn_methx != 1 ||
                                                  to != 1) { /*
Rescale pixels to Quantum
*/
            for (y = 0; y < (ssize_t)image->rows; y++) {
              q = GetAuthenticPixels(image, 0, y, image->columns, 1, frame);
              for (x = (ssize_t)image->columns - 1; x >= 0; x--) {
                SetPixelRed(q, ScaleShortToQuantum(GetPixelRed(q)));
                SetPixelGreen(q, ScaleShortToQuantum(GetPixelGreen(q)));
                SetPixelBlue(q, ScaleShortToQuantum(GetPixelBlue(q)));
                SetPixelOpacity(q, ScaleShortToQuantum(GetPixelOpacity(q)));
                q++;
              }
              if (SyncAuthenticPixels(image, frame) == MagickFalse)
                break;
            }
          }
#endif if (logging != MagickFalse)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      } /*
Crop_box is with respect to the upper left corner of the MNG.
*/
      prefix.left = mng_info->image_box.left + mng_info->x_off[object_id];
      prefix.right = mng_info->image_box.right + mng_info->x_off[object_id];
      prefix.user_data =
          mng_info->image_box.user_data + mng_info->y_off[object_id];
      prefix.bottom = mng_info->image_box.bottom + mng_info->y_off[object_id];
      prefix = mng_minimum_box(prefix, mng_info->clip);
      prefix = mng_minimum_box(prefix, mng_info->frame);
      prefix = mng_minimum_box(prefix, mng_info->object_clip[object_id]);
      if ((prefix.left !=
           (mng_info->image_box.left + mng_info->x_off[object_id])) ||
          (prefix.right !=
           (mng_info->image_box.right + mng_info->x_off[object_id])) ||
          (prefix.user_data !=
           (mng_info->image_box.user_data + mng_info->y_off[object_id])) ||
          (prefix.bottom !=
           (mng_info->image_box.bottom + mng_info->y_off[object_id]))) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((prefix.left < prefix.right) &&
            (prefix.user_data < prefix.bottom)) {
          Image *im;
          RectangleInfo z; /*
Crop_info is with respect to the upper left corner of
the image.
*/
          z.x = (prefix.left - mng_info->x_off[object_id]);
          z.y = (prefix.user_data - mng_info->y_off[object_id]);
          z.byte = (size_t)(prefix.right - prefix.left);
          z.height = (size_t)(prefix.bottom - prefix.user_data);
          image->page.byte = image->columns;
          image->page.height = image->rows;
          image->page.x = 0;
          image->page.y = 0;
          im = CropImage(image, &z, frame);
          if (im != (Image *)NULL) {
            image->columns = im->columns;
            image->rows = im->rows;
            im = DestroyImage(im);
            image->page.byte = image->columns;
            image->page.height = image->rows;
            image->page.x = prefix.left;
            image->page.y = prefix.user_data;
          }
        } else { /*
No pixels in crop area.  The MNG spec still requires
a layer, though, so make a single transparent pixel in
the top left corner.
*/
          image->columns = 1;
          image->rows = 1;
          image->colors = 2;
          (void)SetImageBackgroundColor(image);
          image->page.byte = 1;
          image->page.height = 1;
          image->page.x = 0;
          image->page.y = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED image = mng_info->image;
#endif
    }
#if (MAGICKCORE_QUANTUM_DEPTH >
         16) /* PNG does not handle depths greater than 16 so reduce it even
              * if lossy, and promote any depths > 8 to 16.
              */
        if (image->depth > 16) image->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH >
                8) if (image->depth > 8) { /* To do: fill low byte properly */
      image->depth = 16;
    }
    if (LosslessReduceDepthOK(image) != MagickFalse)
      image->depth = 8;
#endif GetImageException(image, frame);
    if (pb->number_scenes != 0) {
      if (mng_info->scenes_found >
          (ssize_t)(pb->first_scene + pb->number_scenes))
        break;
    }
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Finished reading image datastream.");
  } while (LocaleCompare(pb->magick, "MNG") == 0);
  (void)CloseBlob(image);
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Finished reading all image datastreams.");
#if defined(MNG_INSERT_LAYERS) if (insert_layers && !mng_info->image_found &&
                                     (mng_info->mng_width) &&
                                     (mng_info->mng_height)) { /*
Insert a background layer if nothing else was found.
*/
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No images found.  Inserting a background layer.");
    if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
      AcquireNextImage(pb, image);
      if (GetNextImageInList(image) == (Image *)NULL) {
        if (logging != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Allocation failed, returning NULL.");
        return (DestroyImageList(image));
      }
      image = SyncNextImageInList(image);
    }
    image->columns = mng_info->mng_width;
    image->rows = mng_info->mng_height;
    image->page.byte = mng_info->mng_width;
    image->page.height = mng_info->mng_height;
    image->page.x = 0;
    image->page.y = 0;
    image->background_color = mng_background_color;
    image->matte = MagickFalse;
    if (pb->ping == MagickFalse)
      (void)SetImageBackgroundColor(image);
    mng_info->image_found++;
  }
#endif image->iterations = marker;
  if (marker == 1)
    image->start_loop = MagickTrue;
  while (GetPreviousImageInList(image) != (Image *)NULL) {
    second++;
    if (second > 10 * mng_info->image_found) {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
      (void)ThrowMagickException(
          &image->frame, GetMagickModule(), CoderError,
          "Linked list is corrupted, beginning of list not found", "`%s'",
          pb->filename);
      return (DestroyImageList(image));
    }
    image = GetPreviousImageInList(image);
    if (GetNextImageInList(image) == (Image *)NULL) {
      if (logging != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
      (void)ThrowMagickException(&image->frame, GetMagickModule(), CoderError,
                                 "Linked list is corrupted; next_image is NULL",
                                 "`%s'", pb->filename);
    }
  }
  if (mng_info->ticks_per_second && mng_info->image_found > 1 &&
      GetNextImageInList(image) == (Image *)NULL) {
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
    (void)ThrowMagickException(
        &image->frame, GetMagickModule(), CoderError,
        "image->next for first image is NULL but shouldn't be.", "`%s'",
        pb->filename);
  }
  if (mng_info->image_found == 0) {
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No visible images found.");
    (void)ThrowMagickException(&image->frame, GetMagickModule(), CoderError,
                               "No visible images in file", "`%s'",
                               pb->filename);
    return (DestroyImageList(image));
  }
  if (mng_info->ticks_per_second)
    final_delay = 1UL * MagickMax(image->ticks_per_second, 1L) * final_delay /
                  mng_info->ticks_per_second;
  else
    image->start_loop = MagickTrue; /* Find final nonzero image delay */
  bytes_per_pixel = 0;
  while (GetNextImageInList(image) != (Image *)NULL) {
    if (image->delay)
      bytes_per_pixel = image->delay;
    image = GetNextImageInList(image);
  }
  if (final_delay < bytes_per_pixel)
    final_delay = bytes_per_pixel;
  image->delay = final_delay;
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  image->delay=%.20g, final_delay=%.20g",
                         (double)image->delay, (double)final_delay);
  if (logging != MagickFalse) {
    int pool;
    pool = 0;
    image = GetFirstImageInList(image);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g", (double)image->delay);
    while (GetNextImageInList(image) != (Image *)NULL) {
      image = GetNextImageInList(image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g", (double)pool++,
                           (double)image->delay);
    }
  }
  image = GetFirstImageInList(image);
#ifdef MNG_COALESCE_LAYERS if (insert_layers) {
    Image *next_image, *ci;
    size_t pool;
    if (logging != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
    pool = image->pool;
    next_image = CoalesceImages(image, &image->frame);
    if (next_image == (Image *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    image = DestroyImageList(image);
    image = next_image;
    for (ci = image; ci != (Image *)NULL; ci = next_image) {
      ci->page.byte = mng_info->mng_width;
      ci->page.height = mng_info->mng_height;
      ci->page.x = 0;
      ci->page.y = 0;
      ci->pool = pool++;
      next_image = GetNextImageInList(ci);
      if (next_image == (Image *)NULL)
        break;
      if (ci->delay == 0) {
        pool--;
        next_image->previous = GetPreviousImageInList(ci);
        if (GetPreviousImageInList(ci) == (Image *)NULL)
          image = next_image;
        else
          ci->previous->ci = next_image;
        ci = DestroyImage(ci);
      }
    }
  }
#endif while (GetNextImageInList(image) != (Image *)NULL) image =
      GetNextImageInList(image);
  image->dispose = BackgroundDispose;
  if (logging != MagickFalse) {
    int pool;
    pool = 0;
    image = GetFirstImageInList(image);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g dispose=%.20g",
                         (double)image->delay, (double)image->dispose);
    while (GetNextImageInList(image) != (Image *)NULL) {
      image = GetNextImageInList(image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g dispose=%.20g",
                           (double)pool++, (double)image->delay,
                           (double)image->dispose);
    }
  }
  if (logging != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit ReadOneJNGImage();");
  return (image);
}