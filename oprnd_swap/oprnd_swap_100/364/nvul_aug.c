static Image *ReadOneMNGImage(MngInfo *mng_info, const ImageInfo *image_info,
                              ExceptionInfo *exception) {
  char page_geometry[MaxTextExtent];
  Image *image;
  MagickBooleanType logging;
  volatile int first_mng_object, object_id, term_chunk_found, skip_to_iend;
  volatile ssize_t image_count = 0;
  MagickBooleanType status;
  MagickOffsetType offset;
  MngBox default_fb, fb, previous_fb;
#if defined(MNG_INSERT_LAYERS) PixelPacket mng_background_color;
#endif register unsigned char *p;
  register ssize_t i;
  size_t count;
  ssize_t loop_level;
  volatile short skipping_loop;
#if defined(MNG_INSERT_LAYERS) unsigned int mandatory_back = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS
      mng_background_object = 0,
      #endif mng_type = 0; /* 0: PNG or JNG; 1: MNG; 2: MNG-LC; 3: MNG-VLC */
  size_t default_frame_timeout, frame_timeout,
      #if defined (MNG_INSERT_LAYERS) image_height, image_width,
      #endif length; /* These delays are all measured in image ticks_per_second,
                      * not in MNG ticks_per_second
                      */
  volatile size_t default_frame_delay, final_delay, final_image_delay,
      frame_delay, #if defined (MNG_INSERT_LAYERS) insert_layers,
      #endif mng_iterations = 1, simplicity = 0, subframe_height = 0,
             subframe_width = 0;
  previous_fb.top = 0;
  previous_fb.bottom = 0;
  previous_fb.left = 0;
  previous_fb.right = 0;
  default_fb.top = 0;
  default_fb.bottom = 0;
  default_fb.left = 0;
  default_fb.right = 0;
  logging = LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Enter ReadOneMNGImage()");
  image = mng_info->image;
  if (0 == LocaleCompare(image_info->magick, "MNG")) {
    char magic_number[MaxTextExtent]; /* Verify MNG signature.  */
    count = (size_t)ReadBlob(image, 8, (unsigned char *)magic_number);
    if (0 != memcmp(magic_number, "\212MNG\r\n\032\n", 8))
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* Initialize some nonzero members of the
                                     MngInfo structure.  */
    for (i = 0; MNG_MAX_OBJECTS > i; i++) {
      mng_info->object_clip[i].right = (ssize_t)PNG_UINT_31_MAX;
      mng_info->object_clip[i].bottom = (ssize_t)PNG_UINT_31_MAX;
    }
    mng_info->exists[0] = MagickTrue;
  }
  skipping_loop = (-1);
  first_mng_object = MagickTrue;
  mng_type = 0;
#if defined(MNG_INSERT_LAYERS) insert_layers =
      MagickFalse; /* should be False when converting or mogrifying */
#endif default_frame_delay = 0;
  default_frame_timeout = 0;
  frame_delay = 0;
  final_delay = 1;
  mng_info->ticks_per_second = 1UL * image->ticks_per_second;
  object_id = 0;
  skip_to_iend = MagickFalse;
  term_chunk_found = MagickFalse;
  mng_info->framing_mode = 1;
#if defined(MNG_INSERT_LAYERS) mandatory_back = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) mng_background_color =
      image->background_color;
#endif default_fb = mng_info->frame;
  previous_fb = mng_info->frame;
  do {
    char type[MaxTextExtent];
    if (0 == LocaleCompare(image_info->magick, "MNG")) {
      unsigned char *chunk; /*
Read a new chunk.
*/
      type[0] = '   \ 0 ';
      (void)ConcatenateMagickString(type, "errr", MaxTextExtent);
      length = ReadBlobMSBLong(image);
      count = (size_t)ReadBlob(image, 4, (unsigned char *)type);
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             type[0], type[1], type[2], type[3],
                             (double)length);
      if (PNG_UINT_31_MAX < length) {
        status = MagickFalse;
        break;
      }
      if (0 == count)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      p = NULL;
      chunk = (unsigned char *)NULL;
      if (0 != length) {
        chunk = (unsigned char *)AcquireQuantumMemory(length + MagickPathExtent,
                                                      sizeof(*chunk));
        if ((unsigned char *)NULL == chunk)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (i = 0; (ssize_t)length > i; i++) {
          int c;
          c = ReadBlobByte(image);
          if (EOF == c)
            break;
          chunk[i] = (unsigned char)c;
        }
        p = chunk;
      }
      (void)ReadBlobMSBLong(image); /* read crc word */
#if !defined(JNG_SUPPORTED) if (0 == memcmp(type, mng_JHDR, 4)) {
        skip_to_iend = MagickTrue;
        if (0 == mng_info->jhdr_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", image->filename);
        mng_info->jhdr_warning++;
      }
#endif if (0 == memcmp(type, mng_DHDR, 4)) {
        skip_to_iend = MagickTrue;
        if (0 == mng_info->dhdr_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     image->filename);
        mng_info->dhdr_warning++;
      }
      if (0 == memcmp(type, mng_MEND, 4))
        break;
      if (skip_to_iend) {
        if (0 == memcmp(type, mng_IEND, 4))
          skip_to_iend = MagickFalse;
        if (0 != length)
          chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (0 == memcmp(type, mng_MHDR, 4)) {
        if (28 != length) {
          chunk = (unsigned char *)RelinquishMagickMemory(chunk);
          ThrowReaderException(CorruptImageError, "CorruptImage");
        }
        mng_info->mng_width =
            (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
        mng_info->mng_height =
            (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
        if (MagickFalse != logging) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG width: %.20g",
                               (double)mng_info->mng_width);
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG height: %.20g",
                               (double)mng_info->mng_height);
        }
        p += 8;
        mng_info->ticks_per_second = (size_t)mng_get_long(p);
        if (0 == mng_info->ticks_per_second)
          default_frame_delay = 0;
        else
          default_frame_delay =
              1UL * image->ticks_per_second / mng_info->ticks_per_second;
        frame_delay = default_frame_delay;
        simplicity =
            0; /* Skip nominal layer count, frame count, and play time */
        p += 16;
        simplicity = (size_t)mng_get_long(p);
        mng_type = 1; /* Full MNG */
        if ((0 != simplicity) && (11 == (simplicity | 11)))
          mng_type = 2; /* LC */
        if ((0 != simplicity) && (9 == (simplicity | 9)))
          mng_type = 3; /* VLC */
#if defined(MNG_INSERT_LAYERS) if (3 != mng_type) insert_layers =
            MagickTrue;
#endif if ((PixelPacket *)NULL !=
                   GetAuthenticPixelQueue(
                       image)) { /* Allocate next image structure.  */
          AcquireNextImage(image_info, image);
          if ((Image *)NULL == GetNextImageInList(image))
            return (DestroyImageList(image));
          image = SyncNextImageInList(image);
          mng_info->image = image;
        }
        if ((65535L < mng_info->mng_width) || (65535L < mng_info->mng_height)) {
          chunk = (unsigned char *)RelinquishMagickMemory(chunk);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(page_geometry, MaxTextExtent,
                                 "%.20gx%.20g+0+0", (double)mng_info->mng_width,
                                 (double)mng_info->mng_height);
        mng_info->frame.left = 0;
        mng_info->frame.right = (ssize_t)mng_info->mng_width;
        mng_info->frame.top = 0;
        mng_info->frame.bottom = (ssize_t)mng_info->mng_height;
        mng_info->clip = default_fb = previous_fb = mng_info->frame;
        for (i = 0; MNG_MAX_OBJECTS > i; i++)
          mng_info->object_clip[i] = mng_info->frame;
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_TERM, 4)) {
        int repeat = 0;
        if (0 != length)
          repeat = p[0];
        if (3 == repeat && 8 < length) {
          final_delay = (png_uint_32)mng_get_long(&p[2]);
          mng_iterations = (png_uint_32)mng_get_long(&p[6]);
          if (PNG_UINT_31_MAX == mng_iterations)
            mng_iterations = 0;
          image->iterations = mng_iterations;
          term_chunk_found = MagickTrue;
        }
        if (MagickFalse != logging) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", repeat,
              (double)final_delay, (double)image->iterations);
        }
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_DEFI, 4)) {
        if (3 == mng_type)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError,
                                     "DEFI chunk found in MNG-VLC datastream",
                                     "`%s'", image->filename);
        if (1 < length) {
          object_id = (p[0] << 8) | p[1];
          if (2 == mng_type && 0 != object_id)
            (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", image->filename);
          if (MNG_MAX_OBJECTS < object_id) { /*
Instead of using a warning we should allocate a larger
MngInfo structure and continue.
*/
            (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", image->filename);
            object_id = MNG_MAX_OBJECTS;
          }
          if (mng_info->exists[object_id])
            if (mng_info->frozen[object_id]) {
              chunk = (unsigned char *)RelinquishMagickMemory(chunk);
              (void)ThrowMagickException(
                  &image->exception, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  image->filename);
              continue;
            }
          mng_info->exists[object_id] = MagickTrue;
          if (2 < length)
            mng_info->invisible[object_id] = p[2]; /*
Extract object offset info.
*/
          if (11 < length) {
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
          if (27 < length)
            mng_info->object_clip[object_id] =
                mng_read_box(mng_info->frame, 0, &p[12]);
        }
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_bKGD, 4)) {
        mng_info->have_global_bkgd = MagickFalse;
        if (5 < length) {
          mng_info->mng_global_bkgd.red =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_info->mng_global_bkgd.green =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_info->mng_global_bkgd.blue =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_info->have_global_bkgd = MagickTrue;
        }
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_BACK, 4)) {
#if defined(MNG_INSERT_LAYERS) if (6 < length) mandatory_back = p[6];
        else mandatory_back = 0;
        if (mandatory_back && 5 < length) {
          mng_background_color.red =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_background_color.green =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_background_color.blue =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_background_color.opacity = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (8 < length) mng_background_object =
            (p[7] << 8) | p[8];
#endif #endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_PLTE, 4)) { /* Read global PLTE.  */
        if (length && (769 > length)) {
          if ((png_colorp)NULL == mng_info->global_plte)
            mng_info->global_plte = (png_colorp)AcquireQuantumMemory(
                256, sizeof(*mng_info->global_plte));
          for (i = 0; (ssize_t)(length / 3) > i; i++) {
            mng_info->global_plte[i].red = p[3 * i];
            mng_info->global_plte[i].green = p[3 * i + 1];
            mng_info->global_plte[i].blue = p[3 * i + 2];
          }
          mng_info->global_plte_length = (unsigned int)(length / 3);
        }
#ifdef MNG_LOOSE for (; 256 > i; i++) {
          mng_info->global_plte[i].red = i;
          mng_info->global_plte[i].green = i;
          mng_info->global_plte[i].blue = i;
        }
        if (0 != length)
          mng_info->global_plte_length = 256;
#endif else mng_info - > global_plte_length = 0;
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_tRNS, 4)) { /* read global tRNS */
        if (0 < length && 257 > length)
          for (i = 0; (ssize_t)length > i; i++)
            mng_info->global_trns[i] = p[i];
#ifdef MNG_LOOSE for (; 256 > i; i++) mng_info->global_trns[i] = 255;
#endif mng_info->global_trns_length = (unsigned int)length;
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_gAMA, 4)) {
        if (4 == length) {
          ssize_t igamma;
          igamma = mng_get_long(p);
          mng_info->global_gamma = ((float)igamma) * 0.00001;
          mng_info->have_global_gama = MagickTrue;
        } else
          mng_info->have_global_gama = MagickFalse;
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_cHRM, 4)) { /* Read global cHRM */
        if (32 == length) {
          mng_info->global_chrm.white_point.x = 0.00001 * mng_get_long(p);
          mng_info->global_chrm.white_point.y = 0.00001 * mng_get_long(&p[4]);
          mng_info->global_chrm.red_primary.x = 0.00001 * mng_get_long(&p[8]);
          mng_info->global_chrm.red_primary.y = 0.00001 * mng_get_long(&p[12]);
          mng_info->global_chrm.green_primary.x =
              0.00001 * mng_get_long(&p[16]);
          mng_info->global_chrm.green_primary.y =
              0.00001 * mng_get_long(&p[20]);
          mng_info->global_chrm.blue_primary.x = 0.00001 * mng_get_long(&p[24]);
          mng_info->global_chrm.blue_primary.y = 0.00001 * mng_get_long(&p[28]);
          mng_info->have_global_chrm = MagickTrue;
        } else
          mng_info->have_global_chrm = MagickFalse;
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_sRGB, 4)) { /*
Read global sRGB.
*/
        if (0 != length) {
          mng_info->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(p[0]);
          mng_info->have_global_srgb = MagickTrue;
        } else
          mng_info->have_global_srgb = MagickFalse;
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_iCCP, 4)) { /* To do: */ /*
Read global iCCP.
*/
        if (0 != length)
          chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_FRAM, 4)) {
        if (3 == mng_type)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError,
                                     "FRAM chunk found in MNG-VLC datastream",
                                     "`%s'", image->filename);
        if ((2 == mng_info->framing_mode) || (4 == mng_info->framing_mode))
          image->delay = frame_delay;
        frame_delay = default_frame_delay;
        frame_timeout = default_frame_timeout;
        fb = default_fb;
        if (0 < length)
          if (p[0])
            mng_info->framing_mode = p[0];
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", mng_info->framing_mode);
        if (6 < length) { /* Note the delay and frame clipping boundaries.  */
          p++;            /* framing mode */
          while (*p && ((p - chunk) < (ssize_t)length))
            p++; /* frame name */
          p++;   /* frame name terminator */
          if ((ssize_t)(length - 4) > (p - chunk)) {
            int change_delay, change_timeout, change_clipping;
            change_delay = (*p++);
            change_timeout = (*p++);
            change_clipping = (*p++);
            p++; /* change_sync */
            if (change_delay && (ssize_t)(length - 4) > (p - chunk)) {
              frame_delay = 1UL * image->ticks_per_second * mng_get_long(p);
              if (0 != mng_info->ticks_per_second)
                frame_delay /= mng_info->ticks_per_second;
              else
                frame_delay = PNG_UINT_31_MAX;
              if (2 == change_delay)
                default_frame_delay = frame_delay;
              p += 4;
              if (MagickFalse != logging)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g",
                                     (double)frame_delay);
            }
            if (change_timeout && (ssize_t)(length - 4) > (p - chunk)) {
              frame_timeout = 1UL * image->ticks_per_second * mng_get_long(p);
              if (0 != mng_info->ticks_per_second)
                frame_timeout /= mng_info->ticks_per_second;
              else
                frame_timeout = PNG_UINT_31_MAX;
              if (2 == change_timeout)
                default_frame_timeout = frame_timeout;
              p += 4;
              if (MagickFalse != logging)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g",
                                     (double)frame_timeout);
            }
            if (change_clipping && (ssize_t)(length - 17) > (p - chunk)) {
              fb = mng_read_box(previous_fb, (char)p[0], &p[1]);
              p += 17;
              previous_fb = fb;
              if (MagickFalse != logging)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)fb.left, (double)fb.right, (double)fb.top,
                    (double)fb.bottom);
              if (2 == change_clipping)
                default_fb = fb;
            }
          }
        }
        mng_info->clip = fb;
        mng_info->clip = mng_minimum_box(fb, mng_info->frame);
        subframe_width = (size_t)(mng_info->clip.right - mng_info->clip.left);
        subframe_height =
            (size_t)(mng_info->clip.bottom - mng_info->clip.top); /*
Insert a background layer behind the frame if framing_mode is 4.
*/
#if defined(MNG_INSERT_LAYERS) if (MagickFalse != logging)(void)
            LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   subframe_width=%.20g, subframe_height=%.20g",
                           (double)subframe_width, (double)subframe_height);
        if (insert_layers && (mng_info->framing_mode == 4) &&
            (subframe_width) &
                &(subframe_height)) { /* Allocate next image structure.  */
          if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) {
            AcquireNextImage(image_info, image);
            if ((Image *)NULL == GetNextImageInList(image))
              return (DestroyImageList(image));
            image = SyncNextImageInList(image);
          }
          mng_info->image = image;
          if (term_chunk_found) {
            image->start_loop = MagickTrue;
            image->iterations = mng_iterations;
            term_chunk_found = MagickFalse;
          } else
            image->start_loop = MagickFalse;
          image->columns = subframe_width;
          image->rows = subframe_height;
          image->page.width = subframe_width;
          image->page.height = subframe_height;
          image->page.x = mng_info->clip.left;
          image->page.y = mng_info->clip.top;
          image->background_color = mng_background_color;
          image->matte = MagickFalse;
          image->delay = 0;
          (void)SetImageBackgroundColor(image);
          if (MagickFalse != logging)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)mng_info->clip.left, (double)mng_info->clip.right,
                (double)mng_info->clip.top, (double)mng_info->clip.bottom);
        }
#endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_CLIP, 4)) {
        unsigned int first_object, last_object; /*
Read CLIP.
*/
        if (3 < length) {
          first_object = (p[0] << 8) | p[1];
          last_object = (p[2] << 8) | p[3];
          p += 4;
          for (i = (int)first_object; (int)last_object >= i; i++) {
            if (mng_info->exists[i] && !mng_info->frozen[i]) {
              MngBox box;
              box = mng_info->object_clip[i];
              if ((ssize_t)(length - 17) > (p - chunk))
                mng_info->object_clip[i] = mng_read_box(box, (char)p[0], &p[1]);
            }
          }
        }
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_SAVE, 4)) {
        for (i = 1; MNG_MAX_OBJECTS > i; i++)
          if (mng_info->exists[i]) {
            mng_info->frozen[i] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if ((MngBuffer *)NULL != mng_info->ob[i])
                mng_info->ob[i]->frozen = MagickTrue;
#endif
          }
        if (0 != length)
          chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if ((0 == memcmp(type, mng_DISC, 4)) ||
          (0 == memcmp(type, mng_SEEK, 4))) { /* Read DISC or SEEK.  */
        if ((0 == length) || !memcmp(type, mng_SEEK, 4)) {
          for (i = 1; MNG_MAX_OBJECTS > i; i++)
            MngInfoDiscardObject(mng_info, i);
        } else {
          register ssize_t j;
          for (j = 1; (ssize_t)length > j; j += 2) {
            i = p[j - 1] << 8 | p[j];
            MngInfoDiscardObject(mng_info, i);
          }
        }
        if (0 != length)
          chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_MOVE, 4)) {
        size_t first_object, last_object; /* read MOVE */
        if (3 < length) {
          first_object = (p[0] << 8) | p[1];
          last_object = (p[2] << 8) | p[3];
          p += 4;
          for (i = (ssize_t)first_object; (ssize_t)last_object >= i; i++) {
            if ((0 > i) || (MNG_MAX_OBJECTS <= i))
              continue;
            if (mng_info->exists[i] && !mng_info->frozen[i] &&
                (ssize_t)(length - 8) > (p - chunk)) {
              MngPair new_pair;
              MngPair old_pair;
              old_pair.a = mng_info->x_off[i];
              old_pair.b = mng_info->y_off[i];
              new_pair = mng_read_pair(old_pair, (int)p[0], &p[1]);
              mng_info->x_off[i] = new_pair.a;
              mng_info->y_off[i] = new_pair.b;
            }
          }
        }
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_LOOP, 4)) {
        ssize_t loop_iters = 1;
        if (4 < length) {
          loop_level = chunk[0];
          mng_info->loop_active[loop_level] = 1;
              /* mark loop active */ /* Record starting point.  */
          loop_iters = mng_get_long(&chunk[1]);
          if (MagickFalse != logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)loop_level, (double)loop_iters);
          if (0 == loop_iters)
            skipping_loop = loop_level;
          else {
            mng_info->loop_jump[loop_level] = TellBlob(image);
            mng_info->loop_count[loop_level] = loop_iters;
          }
          mng_info->loop_iteration[loop_level] = 0;
        }
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_ENDL, 4)) {
        if (0 < length) {
          loop_level = chunk[0];
          if (0 < skipping_loop) {
            if (loop_level == skipping_loop) { /*
Found end of zero-iteration loop.
*/
              skipping_loop = (-1);
              mng_info->loop_active[loop_level] = 0;
            }
          } else {
            if (1 == mng_info->loop_active[loop_level]) {
              mng_info->loop_count[loop_level]--;
              mng_info->loop_iteration[loop_level]++;
              if (MagickFalse != logging)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)loop_level,
                    (double)mng_info->loop_count[loop_level]);
              if (0 != mng_info->loop_count[loop_level]) {
                offset =
                    SeekBlob(image, mng_info->loop_jump[loop_level], SEEK_SET);
                if (0 > offset) {
                  chunk = (unsigned char *)RelinquishMagickMemory(chunk);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short last_level; /*
Finished loop.
*/
                mng_info->loop_active[loop_level] = 0;
                last_level = (-1);
                for (i = 0; loop_level > i; i++)
                  if (mng_info->loop_active[i] == 1)
                    last_level = (short)i;
                loop_level = last_level;
              }
            }
          }
        }
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (0 == memcmp(type, mng_CLON, 4)) {
        if (0 == mng_info->clon_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->clon_warning++;
      }
      if (0 == memcmp(type, mng_MAGN, 4)) {
        png_uint_16 magn_first, magn_last, magn_mb, magn_ml, magn_mr, magn_mt,
            magn_mx, magn_my, magn_methx, magn_methy;
        if (1 < length)
          magn_first = (p[0] << 8) | p[1];
        else
          magn_first = 0;
        if (3 < length)
          magn_last = (p[2] << 8) | p[3];
        else
          magn_last = magn_first;
#ifndef MNG_OBJECT_BUFFERS if (magn_first ||
                                       magn_last) if (0 ==
                                                      mng_info->magn_warning) {
          (void)ThrowMagickException(
              &image->exception, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              image->filename);
          mng_info->magn_warning++;
        }
#endif if (4 < length) magn_methx = p[4];
        else magn_methx = 0;
        if (6 < length)
          magn_mx = (p[5] << 8) | p[6];
        else
          magn_mx = 1;
        if (0 == magn_mx)
          magn_mx = 1;
        if (8 < length)
          magn_my = (p[7] << 8) | p[8];
        else
          magn_my = magn_mx;
        if (0 == magn_my)
          magn_my = 1;
        if (10 < length)
          magn_ml = (p[9] << 8) | p[10];
        else
          magn_ml = magn_mx;
        if (0 == magn_ml)
          magn_ml = 1;
        if (12 < length)
          magn_mr = (p[11] << 8) | p[12];
        else
          magn_mr = magn_mx;
        if (0 == magn_mr)
          magn_mr = 1;
        if (14 < length)
          magn_mt = (p[13] << 8) | p[14];
        else
          magn_mt = magn_my;
        if (0 == magn_mt)
          magn_mt = 1;
        if (16 < length)
          magn_mb = (p[15] << 8) | p[16];
        else
          magn_mb = magn_my;
        if (0 == magn_mb)
          magn_mb = 1;
        if (17 < length)
          magn_methy = p[17];
        else
          magn_methy = magn_methx;
        if (5 < magn_methx || 5 < magn_methy)
          if (0 == mng_info->magn_warning) {
            (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", image->filename);
            mng_info->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS /* Magnify existing objects in the range
                                     magn_first to magn_last */
            #endif if (0 == magn_first ||
                       0 == magn_last) { /* Save the magnification factors for
                                            object 0 */
          mng_info->magn_mb = magn_mb;
          mng_info->magn_ml = magn_ml;
          mng_info->magn_mr = magn_mr;
          mng_info->magn_mt = magn_mt;
          mng_info->magn_mx = magn_mx;
          mng_info->magn_my = magn_my;
          mng_info->magn_methx = magn_methx;
          mng_info->magn_methy = magn_methy;
        }
      }
      if (0 == memcmp(type, mng_PAST, 4)) {
        if (0 == mng_info->past_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->past_warning++;
      }
      if (0 == memcmp(type, mng_SHOW, 4)) {
        if (0 == mng_info->show_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->show_warning++;
      }
      if (0 == memcmp(type, mng_sBIT, 4)) {
        if (4 > length)
          mng_info->have_global_sbit = MagickFalse;
        else {
          mng_info->global_sbit.gray = p[0];
          mng_info->global_sbit.red = p[0];
          mng_info->global_sbit.green = p[1];
          mng_info->global_sbit.blue = p[2];
          mng_info->global_sbit.alpha = p[3];
          mng_info->have_global_sbit = MagickTrue;
        }
      }
      if (0 == memcmp(type, mng_pHYs, 4)) {
        if (8 < length) {
          mng_info->global_x_pixels_per_unit = (size_t)mng_get_long(p);
          mng_info->global_y_pixels_per_unit = (size_t)mng_get_long(&p[4]);
          mng_info->global_phys_unit_type = p[8];
          mng_info->have_global_phys = MagickTrue;
        } else
          mng_info->have_global_phys = MagickFalse;
      }
      if (0 == memcmp(type, mng_pHYg, 4)) {
        if (0 == mng_info->phyg_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", image->filename);
        mng_info->phyg_warning++;
      }
      if (0 == memcmp(type, mng_BASI, 4)) {
        skip_to_iend = MagickTrue;
        if (0 == mng_info->basi_warning)
          (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (11 < length) {
          basi_width =
              (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
          basi_height =
              (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
          basi_color_type = p[8];
          basi_compression_method = p[9];
          basi_filter_type = p[10];
          basi_interlace_method = p[11];
        }
        if (13 < length)
          basi_red = (p[12] << 8) & p[13];
        else
          basi_red = 0;
        if (15 < length)
          basi_green = (p[14] << 8) & p[15];
        else
          basi_green = 0;
        if (17 < length)
          basi_blue = (p[16] << 8) & p[17];
        else
          basi_blue = 0;
        if (19 < length)
          basi_alpha = (p[18] << 8) & p[19];
        else {
          if (16 == basi_sample_depth)
            basi_alpha = 65535L;
          else
            basi_alpha = 255;
        }
        if (20 < length)
          basi_viewable = p[20];
        else
          basi_viewable = 0;
#endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (memcmp(type, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(type, mng_JHDR, 4) #endif) { /* Not an IHDR or JHDR chunk */
        if (0 != length)
          chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      } /* Process IHDR */
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", type[0], type[1],
                             type[2], type[3]);
      mng_info->exists[object_id] = MagickTrue;
      mng_info->viewable[object_id] = MagickTrue;
      if (mng_info->invisible[object_id]) {
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        skip_to_iend = MagickTrue;
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (8 > length) {
        chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      image_width = (size_t)mng_get_long(p);
      image_height = (size_t)mng_get_long(&p[4]);
#endif chunk = (unsigned char *)RelinquishMagickMemory(chunk); /*
Insert a transparent background layer behind the entire animation
if it is not full screen.
*/
#if defined(MNG_INSERT_LAYERS) if (insert_layers && mng_type &&
                                         first_mng_object) {
        if ((0 < mng_info->clip.left) || (0 < mng_info->clip.top) ||
            (mng_info->mng_width > image_width) ||
            ((ssize_t)mng_info->mng_width > mng_info->clip.right) ||
            (mng_info->mng_height > image_height) ||
            ((ssize_t)mng_info->mng_height > mng_info->clip.bottom)) {
          if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) { /*
Allocate next image structure.
*/
            AcquireNextImage(image_info, image);
            if ((Image *)NULL == GetNextImageInList(image))
              return (DestroyImageList(image));
            image = SyncNextImageInList(image);
          }
          mng_info->image = image;
          if (term_chunk_found) {
            image->start_loop = MagickTrue;
            image->iterations = mng_iterations;
            term_chunk_found = MagickFalse;
          } else
            image->start_loop = MagickFalse; /* Make a background rectangle.  */
          image->delay = 0;
          image->columns = mng_info->mng_width;
          image->rows = mng_info->mng_height;
          image->page.width = mng_info->mng_width;
          image->page.height = mng_info->mng_height;
          image->page.x = 0;
          image->page.y = 0;
          image->background_color = mng_background_color;
          (void)SetImageBackgroundColor(image);
          if (MagickFalse != logging)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Inserted transparent background layer, W=%.20g, H=%.20g",
                (double)mng_info->mng_width, (double)mng_info->mng_height);
        }
      } /*
Insert a background layer behind the upcoming image if
framing_mode is 3, and we haven't already inserted one.
*/
      if (insert_layers && (3 == mng_info->framing_mode) &&
          (subframe_width) & &(subframe_height) &&
          (0 == simplicity || (simplicity & 0x08))) {
        if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) { /*
Allocate next image structure.
*/
          AcquireNextImage(image_info, image);
          if ((Image *)NULL == GetNextImageInList(image))
            return (DestroyImageList(image));
          image = SyncNextImageInList(image);
        }
        mng_info->image = image;
        if (term_chunk_found) {
          image->start_loop = MagickTrue;
          image->iterations = mng_iterations;
          term_chunk_found = MagickFalse;
        } else
          image->start_loop = MagickFalse;
        image->delay = 0;
        image->columns = subframe_width;
        image->rows = subframe_height;
        image->page.width = subframe_width;
        image->page.height = subframe_height;
        image->page.x = mng_info->clip.left;
        image->page.y = mng_info->clip.top;
        image->background_color = mng_background_color;
        image->matte = MagickFalse;
        (void)SetImageBackgroundColor(image);
        if (MagickFalse != logging)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Insert background layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
              (double)mng_info->clip.left, (double)mng_info->clip.right,
              (double)mng_info->clip.top, (double)mng_info->clip.bottom);
      }
#endif /* MNG_INSERT_LAYERS */ first_mng_object = MagickFalse;
      if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) { /*
Allocate next image structure.
*/
        AcquireNextImage(image_info, image);
        if ((Image *)NULL == GetNextImageInList(image))
          return (DestroyImageList(image));
        image = SyncNextImageInList(image);
      }
      mng_info->image = image;
      status = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                GetBlobSize(image));
      if (MagickFalse == status)
        break;
      if (term_chunk_found) {
        image->start_loop = MagickTrue;
        term_chunk_found = MagickFalse;
      } else
        image->start_loop = MagickFalse;
      if (1 == mng_info->framing_mode || 3 == mng_info->framing_mode) {
        image->delay = frame_delay;
        frame_delay = default_frame_delay;
      } else
        image->delay = 0;
      image->page.width = mng_info->mng_width;
      image->page.height = mng_info->mng_height;
      image->page.x = mng_info->x_off[object_id];
      image->page.y = mng_info->y_off[object_id];
      image->iterations = mng_iterations; /*
Seek back to the beginning of the IHDR or JHDR chunk's length field.
*/
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Seeking back to beginning of %c%c%c%c chunk",
                             type[0], type[1], type[2], type[3]);
      offset = SeekBlob(image, -((ssize_t)length + 12), SEEK_CUR);
      if (0 > offset)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    mng_info->image = image;
    mng_info->mng_type = mng_type;
    mng_info->object_id = object_id;
    if (0 == memcmp(type, mng_IHDR, 4))
      image = ReadOnePNGImage(mng_info, image_info, exception);
#if defined(JNG_SUPPORTED) else image =
        ReadOneJNGImage(mng_info, image_info, exception);
#endif if ((Image *)NULL == image) {
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "exit ReadJNGImage() with error");
      return ((Image *)NULL);
    }
    if (0 == image->columns || 0 == image->rows) {
      (void)CloseBlob(image);
      return (DestroyImageList(image));
    }
    mng_info->image = image;
    if (mng_type) {
      MngBox crop_box;
      if (mng_info->magn_methx || mng_info->magn_methy) {
        png_uint_32 magnified_height, magnified_width;
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Processing MNG MAGN chunk");
        if (1 == mng_info->magn_methx) {
          magnified_width = mng_info->magn_ml;
          if (1 < image->columns)
            magnified_width += mng_info->magn_mr;
          if (2 < image->columns)
            magnified_width +=
                (png_uint_32)((image->columns - 2) * (mng_info->magn_mx));
        } else {
          magnified_width = (png_uint_32)image->columns;
          if (1 < image->columns)
            magnified_width += mng_info->magn_ml - 1;
          if (2 < image->columns)
            magnified_width += mng_info->magn_mr - 1;
          if (3 < image->columns)
            magnified_width +=
                (png_uint_32)((image->columns - 3) * (mng_info->magn_mx - 1));
        }
        if (1 == mng_info->magn_methy) {
          magnified_height = mng_info->magn_mt;
          if (1 < image->rows)
            magnified_height += mng_info->magn_mb;
          if (2 < image->rows)
            magnified_height +=
                (png_uint_32)((image->rows - 2) * (mng_info->magn_my));
        } else {
          magnified_height = (png_uint_32)image->rows;
          if (1 < image->rows)
            magnified_height += mng_info->magn_mt - 1;
          if (2 < image->rows)
            magnified_height += mng_info->magn_mb - 1;
          if (3 < image->rows)
            magnified_height +=
                (png_uint_32)((image->rows - 3) * (mng_info->magn_my - 1));
        }
        if (image->rows < magnified_height ||
            image->columns < magnified_width) {
          Image *large_image;
          int yy;
          ssize_t m, y;
          register ssize_t x;
          register PixelPacket *n, *q;
          PixelPacket *next, *prev;
          png_uint_16 magn_methx,
              magn_methy; /* Allocate next image structure.  */
          if (MagickFalse != logging)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Allocate magnified image");
          AcquireNextImage(image_info, image);
          if ((Image *)NULL == GetNextImageInList(image))
            return (DestroyImageList(image));
          large_image = SyncNextImageInList(image);
          large_image->columns = magnified_width;
          large_image->rows = magnified_height;
          magn_methx = mng_info->magn_methx;
          magn_methy = mng_info->magn_methy;
#if (16 < MAGICKCORE_QUANTUM_DEPTH)
#define QM                                                                              \
  unsigned short if (magn_methx != 1 || magn_methy != 1) { /*                           \
Scale pixels to unsigned shorts to prevent                                              \
overflow of intermediate values of interpolations                                       \
*/                                                                                      \
    for (y = 0; y < (ssize_t)image->rows; y++) {                                        \
      q = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);                \
      for (x = (ssize_t)image->columns - 1; 0 <= x; x--) {                              \
        SetPixelRed(q, ScaleQuantumToShort(GetPixelRed(q)));                            \
        SetPixelGreen(q, ScaleQuantumToShort(GetPixelGreen(q)));                        \
        SetPixelBlue(q, ScaleQuantumToShort(GetPixelBlue(q)));                          \
        SetPixelOpacity(q, ScaleQuantumToShort(GetPixelOpacity(q)));                    \
        q++;                                                                            \
      }                                                                                 \
      if (MagickFalse == SyncAuthenticPixels(image, exception))                         \
        break;                                                                          \
    }                                                                                   \
  }                                                                                     \
  #else #define QM Quantum #endif if (image->matte != MagickFalse)(void)                \
      SetImageBackgroundColor(large_image);                                             \
  else {                                                                                \
    large_image->background_color.opacity = OpaqueOpacity;                              \
    (void)SetImageBackgroundColor(large_image);                                         \
    if (magn_methx == 4)                                                                \
      magn_methx = 2;                                                                   \
    if (magn_methx == 5)                                                                \
      magn_methx = 3;                                                                   \
    if (magn_methy == 4)                                                                \
      magn_methy = 2;                                                                   \
    if (magn_methy == 5)                                                                \
      magn_methy = 3;                                                                   \
  } /* magnify the rows into the right side of the large image */                       \
  if (MagickFalse != logging)                                                           \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                                 \
                         "    Magnify the rows to %.20g",                               \
                         (double)large_image->rows);                                    \
  m = (ssize_t)mng_info->magn_mt;                                                       \
  yy = 0;                                                                               \
  length = (size_t)image->columns;                                                      \
  next = (PixelPacket *)AcquireQuantumMemory(length, sizeof(*next));                    \
  prev = (PixelPacket *)AcquireQuantumMemory(length, sizeof(*prev));                    \
  if ((prev == (PixelPacket *)NULL) || (next == (PixelPacket *)NULL)) {                 \
    image = DestroyImageList(image);                                                    \
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");                 \
  }                                                                                     \
  n = GetAuthenticPixels(image, 0, 0, image->columns, 1, exception);                    \
  (void)CopyMagickMemory(next, n, length);                                              \
  for (y = 0; (ssize_t)image->rows > y; y++) {                                          \
    if (y == 0)                                                                         \
      m = (ssize_t)mng_info->magn_mt;                                                   \
    else if (1 < magn_methy && (ssize_t)image->rows - 2 == y)                           \
      m = (ssize_t)mng_info->magn_mb;                                                   \
    else if (1 >= magn_methy && y == (ssize_t)image->rows - 1)                          \
      m = (ssize_t)mng_info->magn_mb;                                                   \
    else if (magn_methy > 1 && (ssize_t)image->rows - 1 == y)                           \
      m = 1;                                                                            \
    else                                                                                \
      m = (ssize_t)mng_info->magn_my;                                                   \
    n = prev;                                                                           \
    prev = next;                                                                        \
    next = n;                                                                           \
    if (y < (ssize_t)image->rows - 1) {                                                 \
      n = GetAuthenticPixels(image, 0, y + 1, image->columns, 1, exception);            \
      (void)CopyMagickMemory(next, n, length);                                          \
    }                                                                                   \
    for (i = 0; i < m; i++, yy++) {                                                     \
      register PixelPacket *pixels;                                                     \
      assert((ssize_t)large_image->rows > yy);                                          \
      pixels = prev;                                                                    \
      n = next;                                                                         \
      q = GetAuthenticPixels(large_image, 0, yy, large_image->columns, 1,               \
                             exception);                                                \
      q += (large_image->columns - image->columns);                                     \
      for (x = (ssize_t)image->columns - 1; 0 <= x;                                     \
           x--) { /* To do: get color as function of indexes[x] */ /*                   \
if (image->storage_class == PseudoClass)                                                \
{                                                                                       \
}                                                                                       \
*/                                                                                      \
        if (1 >= magn_methy) { /* replicate previous */                                 \
          SetPixelRGBO(q, (pixels));                                                    \
        } else if (2 == magn_methy || 4 == magn_methy) {                                \
          if (0 == i) {                                                                 \
            SetPixelRGBO(q, (pixels));                                                  \
          } else { /* Interpolate */                                                    \
            SetPixelRed(                                                                \
                q,                                                                      \
                ((QM)(((ssize_t)(2 * i *                                                \
                                 (GetPixelRed(n) - GetPixelRed(pixels) + m)) /          \
                           ((ssize_t)(m * 2)) +                                         \
                       GetPixelRed(pixels)))));                                         \
            SetPixelGreen(q, ((QM)(((ssize_t)(2 * i *                                   \
                                              (GetPixelGreen(n) -                       \
                                               GetPixelGreen(pixels) + m)) /            \
                                        ((ssize_t)(m * 2)) +                            \
                                    GetPixelGreen(pixels)))));                          \
            SetPixelBlue(q, ((QM)(((ssize_t)(2 * i *                                    \
                                             (GetPixelBlue(n) -                         \
                                              GetPixelBlue(pixels) + m)) /              \
                                       ((ssize_t)(m * 2)) +                             \
                                   GetPixelBlue(pixels)))));                            \
            if (MagickFalse != image->matte)                                            \
              SetPixelOpacity(                                                          \
                  q, ((QM)(((ssize_t)(2 * i *                                           \
                                      (GetPixelOpacity(n) -                             \
                                       GetPixelOpacity(pixels) + m)) /                  \
                                ((ssize_t)(m * 2)) +                                    \
                            GetPixelOpacity(pixels)))));                                \
          }                                                                             \
          if (4 == magn_methy) { /* Replicate nearest */                                \
            if (((m + 1) << 1) >= i)                                                    \
              SetPixelOpacity(q, (*pixels).opacity + 0);                                \
            else                                                                        \
              SetPixelOpacity(q, (*n).opacity + 0);                                     \
          }                                                                             \
        } else /* if (magn_methy == 3 || magn_methy == 5) */ { /* Replicate             \
                                                                  nearest */            \
          if (((m + 1) << 1) >= i) {                                                    \
            SetPixelRGBO(q, (pixels));                                                  \
          } else {                                                                      \
            SetPixelRGBO(q, (n));                                                       \
          }                                                                             \
          if (5 == magn_methy) {                                                        \
            SetPixelOpacity(q, (QM)(((ssize_t)(2 * i *                                  \
                                                   (GetPixelOpacity(n) -                \
                                                    GetPixelOpacity(pixels)) +          \
                                               m)) /                                    \
                                        ((ssize_t)(m * 2)) +                            \
                                    GetPixelOpacity(pixels)));                          \
          }                                                                             \
        }                                                                               \
        n++;                                                                            \
        q++;                                                                            \
        pixels++;                                                                       \
      } /* x */                                                                         \
      if (0 == SyncAuthenticPixels(large_image, exception))                             \
        break;                                                                          \
    } /* i */                                                                           \
  }   /* y */                                                                           \
  prev = (PixelPacket *)RelinquishMagickMemory(prev);                                   \
  next = (PixelPacket *)RelinquishMagickMemory(next);                                   \
  length = image->columns;                                                              \
  if (MagickFalse != logging)                                                           \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                                 \
                         "    Delete original image");                                  \
  DeleteImageFromList(&image);                                                          \
  image = large_image;                                                                  \
  mng_info->image = image; /* magnify the columns */                                    \
  if (MagickFalse != logging)                                                           \
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),                                 \
                         "    Magnify the columns to %.20g",                            \
                         (double)image->columns);                                       \
  for (y = 0; (ssize_t)image->rows > y; y++) {                                          \
    register PixelPacket *pixels;                                                       \
    q = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);                  \
    pixels = q + (image->columns - length);                                             \
    n = pixels + 1;                                                                     \
    for (x = (ssize_t)(image->columns - length); x < (ssize_t)image->columns;           \
         x++) { /* To do: Rewrite using Get/Set***PixelComponent() */                   \
      if ((ssize_t)(image->columns - length) == x)                                      \
        m = (ssize_t)mng_info->magn_ml;                                                 \
      else if (magn_methx > 1 && x == (ssize_t)image->columns - 2)                      \
        m = (ssize_t)mng_info->magn_mr;                                                 \
      else if (1 >= magn_methx && (ssize_t)image->columns - 1 == x)                     \
        m = (ssize_t)mng_info->magn_mr;                                                 \
      else if (1 < magn_methx && (ssize_t)image->columns - 1 == x)                      \
        m = 1;                                                                          \
      else                                                                              \
        m = (ssize_t)mng_info->magn_mx;                                                 \
      for (i = 0; m > i; i++) {                                                         \
        if (1 >= magn_methx) { /* replicate previous */                                 \
          SetPixelRGBO(q, (pixels));                                                    \
        } else if (2 == magn_methx || 4 == magn_methx) {                                \
          if (0 == i) {                                                                 \
            SetPixelRGBO(q, (pixels));                                                  \
          } /* To do: Rewrite using Get/Set***PixelComponent() */ else { /* Interpolate \
                                                                          */            \
            SetPixelRed(                                                                \
                q, (QM)((2 * i * (GetPixelRed(n) - GetPixelRed(pixels)) + m) /          \
                            ((ssize_t)(m * 2)) +                                        \
                        GetPixelRed(pixels)));                                          \
            SetPixelGreen(                                                              \
                q, (QM)((2 * i * (GetPixelGreen(n) - GetPixelGreen(pixels)) +           \
                         m) /                                                           \
                            ((ssize_t)(m * 2)) +                                        \
                        GetPixelGreen(pixels)));                                        \
            SetPixelBlue(                                                               \
                q,                                                                      \
                (QM)((2 * i * (GetPixelBlue(n) - GetPixelBlue(pixels)) + m) /           \
                         ((ssize_t)(m * 2)) +                                           \
                     GetPixelBlue(pixels)));                                            \
            if (MagickFalse != image->matte)                                            \
              SetPixelOpacity(q, (QM)((2 * i *                                          \
                                           (GetPixelOpacity(n) -                        \
                                            GetPixelOpacity(pixels)) +                  \
                                       m) /                                             \
                                          ((ssize_t)(m * 2)) +                          \
                                      GetPixelOpacity(pixels)));                        \
          }                                                                             \
          if (4 == magn_methx) { /* Replicate nearest */                                \
            if (((m + 1) << 1) >= i) {                                                  \
              SetPixelOpacity(q, GetPixelOpacity(pixels) + 0);                          \
            } else {                                                                    \
              SetPixelOpacity(q, GetPixelOpacity(n) + 0);                               \
            }                                                                           \
          }                                                                             \
        } else /* if (magn_methx == 3 || magn_methx == 5) */ { /* Replicate             \
                                                                  nearest */            \
          if (((m + 1) << 1) >= i) {                                                    \
            SetPixelRGBO(q, (pixels));                                                  \
          } else {                                                                      \
            SetPixelRGBO(q, (n));                                                       \
          }                                                                             \
          if (5 == magn_methx) { /* Interpolate */                                      \
            SetPixelOpacity(                                                            \
                q,                                                                      \
                (QM)((2 * i * (GetPixelOpacity(n) - GetPixelOpacity(pixels)) +          \
                      m) /                                                              \
                         ((ssize_t)(m * 2)) +                                           \
                     GetPixelOpacity(pixels)));                                         \
          }                                                                             \
        }                                                                               \
        q++;                                                                            \
      }                                                                                 \
      n++;                                                                              \
    }                                                                                   \
    if (SyncAuthenticPixels(image, exception) == MagickFalse)                           \
      break;                                                                            \
  }                                                                                     \
  #if (16 < MAGICKCORE_QUANTUM_DEPTH)
              if (magn_methx != 1 || magn_methy != 1) { /*
                              Rescale pixels to Quantum
                           */
            for (y = 0; y < (ssize_t)image->rows; y++) {
              q = GetAuthenticPixels(image, 0, y, image->columns, 1, exception);
              for (x = (ssize_t)image->columns - 1; 0 <= x; x--) {
                SetPixelRed(q, ScaleShortToQuantum(GetPixelRed(q)));
                SetPixelGreen(q, ScaleShortToQuantum(GetPixelGreen(q)));
                SetPixelBlue(q, ScaleShortToQuantum(GetPixelBlue(q)));
                SetPixelOpacity(q, ScaleShortToQuantum(GetPixelOpacity(q)));
                q++;
              }
              if (MagickFalse == SyncAuthenticPixels(image, exception))
                break;
            }
          }
#endif if (MagickFalse != logging)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      } /*
Crop_box is with respect to the upper left corner of the MNG.
*/
      crop_box.left = mng_info->image_box.left + mng_info->x_off[object_id];
      crop_box.right = mng_info->image_box.right + mng_info->x_off[object_id];
      crop_box.top = mng_info->image_box.top + mng_info->y_off[object_id];
      crop_box.bottom = mng_info->image_box.bottom + mng_info->y_off[object_id];
      crop_box = mng_minimum_box(crop_box, mng_info->clip);
      crop_box = mng_minimum_box(crop_box, mng_info->frame);
      crop_box = mng_minimum_box(crop_box, mng_info->object_clip[object_id]);
      if (((mng_info->image_box.left + mng_info->x_off[object_id]) !=
           crop_box.left) ||
          ((mng_info->image_box.right + mng_info->x_off[object_id]) !=
           crop_box.right) ||
          ((mng_info->image_box.top + mng_info->y_off[object_id]) !=
           crop_box.top) ||
          ((mng_info->image_box.bottom + mng_info->y_off[object_id]) !=
           crop_box.bottom)) {
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((crop_box.right > crop_box.left) &&
            (crop_box.bottom > crop_box.top)) {
          Image *im;
          RectangleInfo crop_info; /*
Crop_info is with respect to the upper left corner of
the image.
*/
          crop_info.x = (crop_box.left - mng_info->x_off[object_id]);
          crop_info.y = (crop_box.top - mng_info->y_off[object_id]);
          crop_info.width = (size_t)(crop_box.right - crop_box.left);
          crop_info.height = (size_t)(crop_box.bottom - crop_box.top);
          image->page.width = image->columns;
          image->page.height = image->rows;
          image->page.x = 0;
          image->page.y = 0;
          im = CropImage(image, &crop_info, exception);
          if ((Image *)NULL != im) {
            image->columns = im->columns;
            image->rows = im->rows;
            im = DestroyImage(im);
            image->page.width = image->columns;
            image->page.height = image->rows;
            image->page.x = crop_box.left;
            image->page.y = crop_box.top;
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
          image->page.width = 1;
          image->page.height = 1;
          image->page.x = 0;
          image->page.y = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED image = mng_info->image;
#endif
    }
#if (16 < MAGICKCORE_QUANTUM_DEPTH) /* PNG does not handle depths greater
                                         * than 16 so reduce it even if lossy,
                                         * and promote any depths > 8 to 16.
                                         */
        if (16 < image - > depth) image->depth = 16;
#endif #if (8 <
                MAGICKCORE_QUANTUM_DEPTH) if (8 <
                                              image
                                                  ->depth) { /* To do: fill low
                                                                byte properly */
      image->depth = 16;
    }
    if (MagickFalse != LosslessReduceDepthOK(image))
      image->depth = 8;
#endif GetImageException(image, exception);
    if (0 != image_info->number_scenes) {
      if ((ssize_t)(image_info->first_scene + image_info->number_scenes) <
          mng_info->scenes_found)
        break;
    }
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           " Finished reading image datastream . ");
  } while (0 == LocaleCompare(image_info->magick, "MNG"));
  (void)CloseBlob(image);
  if (MagickFalse != logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Finished reading all image datastreams.");
#if defined(MNG_INSERT_LAYERS) if (insert_layers && !mng_info->image_found &&
                                     (mng_info->mng_width) &&
                                     (mng_info->mng_height)) { /*
Insert a background layer if nothing else was found.
*/
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No images found.  Inserting a background layer.");
    if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) { /*
Allocate next image structure.
*/
      AcquireNextImage(image_info, image);
      if ((Image *)NULL == GetNextImageInList(image)) {
        if (MagickFalse != logging)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Allocation failed, returning NULL.");
        return (DestroyImageList(image));
      }
      image = SyncNextImageInList(image);
    }
    image->columns = mng_info->mng_width;
    image->rows = mng_info->mng_height;
    image->page.width = mng_info->mng_width;
    image->page.height = mng_info->mng_height;
    image->page.x = 0;
    image->page.y = 0;
    image->background_color = mng_background_color;
    image->matte = MagickFalse;
    if (MagickFalse == image_info->ping)
      (void)SetImageBackgroundColor(image);
    mng_info->image_found++;
  }
#endif image->iterations = mng_iterations;
  if (1 == mng_iterations)
    image->start_loop = MagickTrue;
  while ((Image *)NULL != GetPreviousImageInList(image)) {
    image_count++;
    if (10 * mng_info->image_found < image_count) {
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
      (void)ThrowMagickException(
          &image->exception, GetMagickModule(), CoderError,
          "Linked list is corrupted, beginning of list not found", "`%s'",
          image_info->filename);
      return (DestroyImageList(image));
    }
    image = GetPreviousImageInList(image);
    if ((Image *)NULL == GetNextImageInList(image)) {
      if (MagickFalse != logging)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
      (void)ThrowMagickException(&image->exception, GetMagickModule(),
                                 CoderError,
                                 "Linked list is corrupted; next_image is NULL",
                                 "`%s'", image_info->filename);
    }
  }
  if (mng_info->ticks_per_second && 1 < mng_info->image_found &&
      (Image *)NULL == GetNextImageInList(image)) {
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
    (void)ThrowMagickException(
        &image->exception, GetMagickModule(), CoderError,
        "image->next for first image is NULL but shouldn't be.", "`%s'",
        image_info->filename);
  }
  if (0 == mng_info->image_found) {
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No visible images found.");
    (void)ThrowMagickException(&image->exception, GetMagickModule(), CoderError,
                               "No visible images in file", "`%s'",
                               image_info->filename);
    return (DestroyImageList(image));
  }
  if (mng_info->ticks_per_second)
    final_delay = 1UL * MagickMax(image->ticks_per_second, 1L) * final_delay /
                  mng_info->ticks_per_second;
  else
    image->start_loop = MagickTrue; /* Find final nonzero image delay */
  final_image_delay = 0;
  while ((Image *)NULL != GetNextImageInList(image)) {
    if (image->delay)
      final_image_delay = image->delay;
    image = GetNextImageInList(image);
  }
  if (final_image_delay > final_delay)
    final_delay = final_image_delay;
  image->delay = final_delay;
  if (MagickFalse != logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  image->delay=%.20g, final_delay=%.20g",
                         (double)image->delay, (double)final_delay);
  if (MagickFalse != logging) {
    int scene;
    scene = 0;
    image = GetFirstImageInList(image);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g", (double)image->delay);
    while ((Image *)NULL != GetNextImageInList(image)) {
      image = GetNextImageInList(image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g", (double)scene++,
                           (double)image->delay);
    }
  }
  image = GetFirstImageInList(image);
#ifdef MNG_COALESCE_LAYERS if (insert_layers) {
    Image *next_image, *next;
    size_t scene;
    if (MagickFalse != logging)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
    scene = image->scene;
    next_image = CoalesceImages(image, &image->exception);
    if ((Image *)NULL == next_image)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    image = DestroyImageList(image);
    image = next_image;
    for (next = image; (Image *)NULL != next; next = next_image) {
      next->page.width = mng_info->mng_width;
      next->page.height = mng_info->mng_height;
      next->page.x = 0;
      next->page.y = 0;
      next->scene = scene++;
      next_image = GetNextImageInList(next);
      if ((Image *)NULL == next_image)
        break;
      if (0 == next->delay) {
        scene--;
        next_image->previous = GetPreviousImageInList(next);
        if ((Image *)NULL == GetPreviousImageInList(next))
          image = next_image;
        else
          next->previous->next = next_image;
        next = DestroyImage(next);
      }
    }
  }
#endif while ((Image *)NULL != GetNextImageInList(image)) image =
      GetNextImageInList(image);
  image->dispose = BackgroundDispose;
  if (MagickFalse != logging) {
    int scene;
    scene = 0;
    image = GetFirstImageInList(image);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g dispose=%.20g",
                         (double)image->delay, (double)image->dispose);
    while ((Image *)NULL != GetNextImageInList(image)) {
      image = GetNextImageInList(image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g dispose=%.20g",
                           (double)scene++, (double)image->delay,
                           (double)image->dispose);
    }
  }
  if (MagickFalse != logging)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit ReadOneJNGImage();");
  return (image);
}