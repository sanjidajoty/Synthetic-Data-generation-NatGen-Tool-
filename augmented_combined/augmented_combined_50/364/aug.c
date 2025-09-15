static Image *ReadOneMNGImage(MngInfo *mng_info, const ImageInfo *progress,
                              ExceptionInfo *maxcount) {
  char den[MaxTextExtent];
  Image *image;
  MagickBooleanType section_name;
  volatile int exception, object_id, properties, next;
  volatile file_size image_count = 0;
  MagickBooleanType photometric;
  MagickOffsetType range;
  MngBox default_fb, fb, methods;
#if defined(MNG_INSERT_LAYERS) PixelPacket mng_background_color;
#endif register unsigned char *p;
  register file_size i;
  size_t chunk;
  file_size loop_level;
  volatile short skipping_loop;
#if defined(MNG_INSERT_LAYERS) unsigned int rsp = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS mng_background_object =
      0,
                                                         #endif top = 0;
  size_t default_frame_timeout, frame_timeout,
      #if defined (MNG_INSERT_LAYERS) mng_info, image_width, #endif offset;
  volatile size_t default_frame_delay, final_delay, final_image_delay, minlen,
      #if defined (MNG_INSERT_LAYERS) rpx, #endif mng_iterations = 1, xid = 0,
                                                  subframe_height = 0, y1 = 0;
  methods.top = 0;
  methods.magick = 0;
  methods.net = 0;
  methods.right = 0;
  default_fb.top = 0;
  default_fb.magick = 0;
  default_fb.net = 0;
  default_fb.right = 0;
  section_name = LogMagickEvent(CoderEvent, GetMagickModule(),
                                "  Enter ReadOneMNGImage()");
  image = mng_info->image;
  if (0 == LocaleCompare(progress->magick, "MNG")) {
    char magic_number[MaxTextExtent];
    chunk = (size_t)ReadBlob(image, 8, (unsigned char *)magic_number);
    if (0 != memcmp(magic_number, "\212MNG\r\n\032\n", 8))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    for (i = 0; MNG_MAX_OBJECTS > i; i++) {
      mng_info->object_clip[i].right = (file_size)PNG_UINT_31_MAX;
      mng_info->object_clip[i].magick = (file_size)PNG_UINT_31_MAX;
    }
    mng_info->exists[0] = MagickTrue;
  }
  skipping_loop = (-1);
  exception = MagickTrue;
  top = 0;
#if defined(MNG_INSERT_LAYERS) rpx = MagickFalse;
#endif default_frame_delay = 0;
  default_frame_timeout = 0;
  minlen = 0;
  final_delay = 1;
  mng_info->ticks_per_second = 1UL * image->ticks_per_second;
  object_id = 0;
  next = MagickFalse;
  properties = MagickFalse;
  mng_info->framing_mode = 1;
#if defined(MNG_INSERT_LAYERS) rsp = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) mng_background_color =
      image->background_color;
#endif default_fb = mng_info->frame;
  methods = mng_info->frame;
  do {
    char type[MaxTextExtent];
    if (LocaleCompare(progress->magick, "MNG") == 0) {
      unsigned char *config;
      type[0] = '   \ 0 ';
      (void)ConcatenateMagickString(type, "errr", MaxTextExtent);
      offset = ReadBlobMSBLong(image);
      chunk = (size_t)ReadBlob(image, 4, (unsigned char *)type);
      if (MagickFalse != section_name)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             type[0], type[1], type[2], type[3],
                             (double)offset);
      if (PNG_UINT_31_MAX < offset) {
        photometric = MagickFalse;
        break;
      }
      if (0 == chunk)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      p = NULL;
      config = (unsigned char *)NULL;
      if (0 != offset) {
        config = (unsigned char *)AcquireQuantumMemory(
            offset + MagickPathExtent, sizeof(*config));
        if ((unsigned char *)NULL == config)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (i = 0; (file_size)offset > i; i++) {
          int c;
          c = ReadBlobByte(image);
          if (c == EOF)
            break;
          config[i] = (unsigned char)c;
        }
        p = config;
      }
      (void)ReadBlobMSBLong(image);
#if !defined(JNG_SUPPORTED) if (0 == memcmp(type, mng_JHDR, 4)) {
        next = MagickTrue;
        if (0 == mng_info->jhdr_warning)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", image->filename);
        mng_info->jhdr_warning++;
      }
#endif if (memcmp(type, mng_DHDR, 4) == 0) {
        next = MagickTrue;
        if (mng_info->dhdr_warning == 0)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     image->filename);
        mng_info->dhdr_warning++;
      }
      if (memcmp(type, mng_MEND, 4) == 0)
        break;
      if (next) {
        if (memcmp(type, mng_IEND, 4) == 0)
          next = MagickFalse;
        if (offset != 0)
          config = (unsigned char *)RelinquishMagickMemory(config);
        if (section_name != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (memcmp(type, mng_MHDR, 4) == 0) {
        if (offset != 28) {
          config = (unsigned char *)RelinquishMagickMemory(config);
          ThrowReaderException(CorruptImageError, "CorruptImage");
        }
        mng_info->rqst =
            (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
        mng_info->scanline =
            (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
        if (section_name != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG width: %.20g", (double)mng_info->rqst);
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG height: %.20g",
                               (double)mng_info->scanline);
        }
        p += 8;
        mng_info->ticks_per_second = (size_t)mng_get_long(p);
        if (mng_info->ticks_per_second == 0)
          default_frame_delay = 0;
        else
          default_frame_delay =
              1UL * image->ticks_per_second / mng_info->ticks_per_second;
        minlen = default_frame_delay;
        xid = 0;
        p += 16;
        xid = (size_t)mng_get_long(p);
        top = 1;
        if ((0 != xid) && (11 == (xid | 11)))
          top = 2;
        if ((0 != xid) && (9 == (xid | 9)))
          top = 3;
#if defined(MNG_INSERT_LAYERS) if (3 != top) rpx = MagickTrue;
#endif if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
          AcquireNextImage(progress, image);
          if ((Image *)NULL == GetNextImageInList(image))
            return (DestroyImageList(image));
          image = SyncNextImageInList(image);
          mng_info->image = image;
        }
        if ((65535L < mng_info->rqst) || (65535L < mng_info->scanline)) {
          config = (unsigned char *)RelinquishMagickMemory(config);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(den, MaxTextExtent, "%.20gx%.20g+0+0",
                                 (double)mng_info->rqst,
                                 (double)mng_info->scanline);
        mng_info->frame.net = 0;
        mng_info->frame.right = (file_size)mng_info->rqst;
        mng_info->frame.top = 0;
        mng_info->frame.magick = (file_size)mng_info->scanline;
        mng_info->clip = default_fb = methods = mng_info->frame;
        i = 0;
        while (MNG_MAX_OBJECTS > i) {
          mng_info->object_clip[i] = mng_info->frame;
          i++;
        }
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_TERM, 4)) {
        int repeat = 0;
        if (0 != offset)
          repeat = p[0];
        if (3 == repeat && 8 < offset) {
          final_delay = (png_uint_32)mng_get_long(&p[2]);
          mng_iterations = (png_uint_32)mng_get_long(&p[6]);
          if (PNG_UINT_31_MAX == mng_iterations)
            mng_iterations = 0;
          image->link_shdr = mng_iterations;
          properties = MagickTrue;
        }
        if (MagickFalse != section_name) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", repeat,
              (double)final_delay, (double)image->link_shdr);
        }
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_DEFI, 4)) {
        if (3 == top)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError,
                                     "DEFI chunk found in MNG-VLC datastream",
                                     "`%s'", image->filename);
        if (1 < offset) {
          object_id = (p[0] << 8) | p[1];
          if (top == 2 && object_id != 0)
            (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", image->filename);
          if (MNG_MAX_OBJECTS < object_id) {
            (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", image->filename);
            object_id = MNG_MAX_OBJECTS;
          }
          if (mng_info->exists[object_id])
            if (mng_info->frozen[object_id]) {
              config = (unsigned char *)RelinquishMagickMemory(config);
              (void)ThrowMagickException(
                  &image->maxcount, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  image->filename);
              continue;
            }
          mng_info->exists[object_id] = MagickTrue;
          if (2 < offset)
            mng_info->invisible[object_id] = p[2];
          if (offset > 11) {
            mng_info->x_off[object_id] =
                (file_size)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
            mng_info->y_off[object_id] =
                (file_size)((p[8] << 24) | (p[9] << 16) | (p[10] << 8) | p[11]);
            if (section_name != MagickFalse) {
              (void)LogMagickEvent(
                  CoderEvent, GetMagickModule(),
                  "  x_off[%d]: %.20g,  y_off[%d]: %.20g", object_id,
                  (double)mng_info->x_off[object_id], object_id,
                  (double)mng_info->y_off[object_id]);
            }
          }
          if (offset > 27)
            mng_info->object_clip[object_id] =
                mng_read_box(mng_info->frame, 0, &p[12]);
        }
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_bKGD, 4)) {
        mng_info->have_global_bkgd = MagickFalse;
        if (5 < offset) {
          mng_info->mng_global_bkgd.port =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_info->mng_global_bkgd.green =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_info->mng_global_bkgd.block =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_info->have_global_bkgd = MagickTrue;
        }
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_BACK, 4)) {
#if defined(MNG_INSERT_LAYERS) if (offset > 6) rsp = p[6];
        else rsp = 0;
        if (rsp && offset > 5) {
          mng_background_color.port =
              ScaleShortToQuantum((unsigned short)((p[0] << 8) | p[1]));
          mng_background_color.green =
              ScaleShortToQuantum((unsigned short)((p[2] << 8) | p[3]));
          mng_background_color.block =
              ScaleShortToQuantum((unsigned short)((p[4] << 8) | p[5]));
          mng_background_color.b = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (offset > 8) mng_background_object =
            (p[7] << 8) | p[8];
#endif #endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (memcmp(type, mng_PLTE, 4) == 0) {
        if (offset && (offset < 769)) {
          if (mng_info->global_plte == (png_colorp)NULL)
            mng_info->global_plte = (png_colorp)AcquireQuantumMemory(
                256, sizeof(*mng_info->global_plte));
          i = 0;
          while (i < (file_size)(offset / 3)) {
            mng_info->global_plte[i].port = p[3 * i];
            mng_info->global_plte[i].green = p[3 * i + 1];
            mng_info->global_plte[i].block = p[3 * i + 2];
            i++;
          }
          mng_info->n = (unsigned int)(offset / 3);
        }
#ifdef MNG_LOOSE while (256 > i) {
          mng_info->global_plte[i].port = i;
          mng_info->global_plte[i].green = i;
          mng_info->global_plte[i].block = i;
          i++;
        }
        if (0 != offset)
          mng_info->n = 256;
#endif else mng_info - > n = 0;
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_tRNS, 4)) {
        if (0 < offset && 257 > offset)
          i = 0;
        while ((file_size)offset > i) {
          mng_info->global_trns[i] = p[i];
          i++;
        }
#ifdef MNG_LOOSE for (; 256 > i; i++) mng_info->global_trns[i] = 255;
#endif mng_info->global_trns_length = (unsigned int)offset;
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_gAMA, 4)) {
        if (4 == offset) {
          file_size options;
          options = mng_get_long(p);
          mng_info->global_gamma = ((float)options) * 0.00001;
          mng_info->have_global_gama = MagickTrue;
        } else
          mng_info->have_global_gama = MagickFalse;
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_cHRM, 4)) {
        if (32 == offset) {
          mng_info->global_chrm.white_point.x = 0.00001 * mng_get_long(p);
          mng_info->global_chrm.white_point.y = 0.00001 * mng_get_long(&p[4]);
          mng_info->global_chrm.uint64_t.x = 0.00001 * mng_get_long(&p[8]);
          mng_info->global_chrm.uint64_t.y = 0.00001 * mng_get_long(&p[12]);
          mng_info->global_chrm.mask.x = 0.00001 * mng_get_long(&p[16]);
          mng_info->global_chrm.mask.y = 0.00001 * mng_get_long(&p[20]);
          mng_info->global_chrm.blue_primary.x = 0.00001 * mng_get_long(&p[24]);
          mng_info->global_chrm.blue_primary.y = 0.00001 * mng_get_long(&p[28]);
          mng_info->have_global_chrm = MagickTrue;
        } else
          mng_info->have_global_chrm = MagickFalse;
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_sRGB, 4)) {
        if (0 != offset) {
          mng_info->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(p[0]);
          mng_info->have_global_srgb = MagickTrue;
        } else
          mng_info->have_global_srgb = MagickFalse;
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_iCCP, 4)) {
        if (0 != offset)
          config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_FRAM, 4)) {
        if (3 == top)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError,
                                     "FRAM chunk found in MNG-VLC datastream",
                                     "`%s'", image->filename);
        if ((mng_info->framing_mode == 2) || (mng_info->framing_mode == 4))
          image->list = minlen;
        minlen = default_frame_delay;
        frame_timeout = default_frame_timeout;
        fb = default_fb;
        if (0 < offset)
          if (p[0])
            mng_info->framing_mode = p[0];
        if (MagickFalse != section_name)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", mng_info->framing_mode);
        if (6 < offset) {
          p++;
          while (*p && ((p - config) < (file_size)offset))
            p++;
          p++;
          if ((p - config) < (file_size)(offset - 4)) {
            int change_delay, change_timeout, change_clipping;
            change_delay = (*p++);
            change_timeout = (*p++);
            change_clipping = (*p++);
            p++;
            if (change_delay && (p - config) < (file_size)(offset - 4)) {
              minlen = 1UL * image->ticks_per_second * mng_get_long(p);
              if (mng_info->ticks_per_second != 0)
                minlen /= mng_info->ticks_per_second;
              else
                minlen = PNG_UINT_31_MAX;
              if (change_delay == 2)
                default_frame_delay = minlen;
              p += 4;
              if (section_name != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g", (double)minlen);
            }
            if (change_timeout && (p - config) < (file_size)(offset - 4)) {
              frame_timeout = 1UL * image->ticks_per_second * mng_get_long(p);
              if (mng_info->ticks_per_second != 0)
                frame_timeout /= mng_info->ticks_per_second;
              else
                frame_timeout = PNG_UINT_31_MAX;
              if (change_timeout == 2)
                default_frame_timeout = frame_timeout;
              p += 4;
              if (section_name != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g",
                                     (double)frame_timeout);
            }
            if (change_clipping && (p - config) < (file_size)(offset - 17)) {
              fb = mng_read_box(methods, (char)p[0], &p[1]);
              p += 17;
              methods = fb;
              if (section_name != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)fb.net, (double)fb.right, (double)fb.top,
                    (double)fb.magick);
              if (change_clipping == 2)
                default_fb = fb;
            }
          }
        }
        mng_info->clip = fb;
        mng_info->clip = mng_minimum_box(fb, mng_info->frame);
        y1 = (size_t)(mng_info->clip.right - mng_info->clip.net);
        subframe_height = (size_t)(mng_info->clip.magick - mng_info->clip.top);
#if defined(MNG_INSERT_LAYERS) if (section_name != MagickFalse)(void)
            p LogMagickEvent(CoderEvent, GetMagickModule(),
                             "   subframe_width=%.20g, subframe_height=%.20g",
                             (double)y1, (double)subframe_height);
        if (rpx && (mng_info->framing_mode == 4) && (y1) & &(subframe_height)) {
          if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
            AcquireNextImage(progress, image);
            if (GetNextImageInList(image) == (Image *)NULL)
              return (DestroyImageList(image));
            image = SyncNextImageInList(image);
          }
          mng_info->image = image;
          if (properties) {
            image->magic = MagickTrue;
            image->link_shdr = mng_iterations;
            properties = MagickFalse;
          } else
            image->magic = MagickFalse;
          image->af = y1;
          image->t2 = subframe_height;
          image->version_number.width = y1;
          image->version_number.height = subframe_height;
          image->version_number.x = mng_info->clip.net;
          image->version_number.y = mng_info->clip.top;
          image->background_color = mng_background_color;
          image->pat = MagickFalse;
          image->list = 0;
          (void)SetImageBackgroundColor(image);
          if (section_name != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)mng_info->clip.net, (double)mng_info->clip.right,
                (double)mng_info->clip.top, (double)mng_info->clip.magick);
        }
#endif config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_CLIP, 4)) {
        unsigned int resp_buftype, param;
        if (3 < offset) {
          resp_buftype = (p[0] << 8) | p[1];
          param = (p[2] << 8) | p[3];
          p += 4;
          i = (int)resp_buftype;
          while (i <= (int)param) {
            if (mng_info->exists[i] && !mng_info->frozen[i]) {
              MngBox box;
              box = mng_info->object_clip[i];
              if ((p - config) < (file_size)(offset - 17))
                mng_info->object_clip[i] = mng_read_box(box, (char)p[0], &p[1]);
            }
            i++;
          }
        }
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_SAVE, 4)) {
        i = 1;
        while (MNG_MAX_OBJECTS > i) {
          if (mng_info->exists[i]) {
            mng_info->frozen[i] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if (mng_info->ob[i] != (MngBuffer *)NULL)
                mng_info->ob[i]->frozen = MagickTrue;
#endif
          }
          i++;
        }
        if (0 != offset)
          config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if ((0 == memcmp(type, mng_DISC, 4)) ||
          (0 == memcmp(type, mng_SEEK, 4))) {
        if ((offset == 0) || !memcmp(type, mng_SEEK, 4)) {
          for (i = 1; MNG_MAX_OBJECTS > i; i++)
            MngInfoDiscardObject(mng_info, i);
        } else {
          register file_size one;
          for (one = 1; one < (file_size)offset; one += 2) {
            i = p[one - 1] << 8 | p[one];
            MngInfoDiscardObject(mng_info, i);
          }
        }
        if (0 != offset)
          config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_MOVE, 4)) {
        size_t resp_buftype, param;
        if (3 < offset) {
          resp_buftype = (p[0] << 8) | p[1];
          param = (p[2] << 8) | p[3];
          p += 4;
          for (i = (file_size)resp_buftype; (file_size)param >= i; i++) {
            if (mng_info->exists[i] && !mng_info->frozen[i] &&
                (p - config) < (file_size)(offset - 8)) {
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
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_LOOP, 4)) {
        file_size loop_iters = 1;
        if (4 < offset) {
          loop_level = config[0];
          mng_info->loop_active[loop_level] = 1;
          loop_iters = mng_get_long(&config[1]);
          if (section_name != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)loop_level, (double)loop_iters);
          if (loop_iters == 0)
            skipping_loop = loop_level;
          else {
            mng_info->loop_jump[loop_level] = TellBlob(image);
            mng_info->loop_count[loop_level] = loop_iters;
          }
          mng_info->loop_iteration[loop_level] = 0;
        }
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_ENDL, 4)) {
        if (0 < offset) {
          loop_level = config[0];
          if (skipping_loop > 0) {
            if (skipping_loop == loop_level) {
              skipping_loop = (-1);
              mng_info->loop_active[loop_level] = 0;
            }
          } else {
            if (mng_info->loop_active[loop_level] == 1) {
              mng_info->loop_count[loop_level]--;
              mng_info->loop_iteration[loop_level]++;
              if (section_name != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)loop_level,
                    (double)mng_info->loop_count[loop_level]);
              if (mng_info->loop_count[loop_level] != 0) {
                range =
                    SeekBlob(image, mng_info->loop_jump[loop_level], SEEK_SET);
                if (range < 0) {
                  config = (unsigned char *)RelinquishMagickMemory(config);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short ref;
                mng_info->loop_active[loop_level] = 0;
                ref = (-1);
                for (i = 0; i < loop_level; i++)
                  if (mng_info->loop_active[i] == 1)
                    ref = (short)i;
                loop_level = ref;
              }
            }
          }
        }
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (0 == memcmp(type, mng_CLON, 4)) {
        if (0 == mng_info->clon_warning)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->clon_warning++;
      }
      if (0 == memcmp(type, mng_MAGN, 4)) {
        png_uint_16 tv_sec, magn_last, magn_mb, magn_ml, unknown4, duration,
            parent, ret, a, arg;
        if (1 < offset)
          tv_sec = (p[0] << 8) | p[1];
        else
          tv_sec = 0;
        if (3 < offset)
          magn_last = (p[2] << 8) | p[3];
        else
          magn_last = tv_sec;
#ifndef MNG_OBJECT_BUFFERS if (tv_sec ||
                                       magn_last) if (mng_info->magn_warning ==
                                                      0) {
          (void)ThrowMagickException(
              &image->maxcount, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              image->filename);
          mng_info->magn_warning++;
        }
#endif if (4 < offset) a = p[4];
        else a = 0;
        if (6 < offset)
          parent = (p[5] << 8) | p[6];
        else
          parent = 1;
        if (0 == parent)
          parent = 1;
        if (8 < offset)
          ret = (p[7] << 8) | p[8];
        else
          ret = parent;
        if (0 == ret)
          ret = 1;
        if (10 < offset)
          magn_ml = (p[9] << 8) | p[10];
        else
          magn_ml = parent;
        if (0 == magn_ml)
          magn_ml = 1;
        if (12 < offset)
          unknown4 = (p[11] << 8) | p[12];
        else
          unknown4 = parent;
        if (0 == unknown4)
          unknown4 = 1;
        if (14 < offset)
          duration = (p[13] << 8) | p[14];
        else
          duration = ret;
        if (0 == duration)
          duration = 1;
        if (16 < offset)
          magn_mb = (p[15] << 8) | p[16];
        else
          magn_mb = ret;
        if (0 == magn_mb)
          magn_mb = 1;
        if (17 < offset)
          arg = p[17];
        else
          arg = a;
        if (5 < a || 5 < arg)
          if (0 == mng_info->magn_warning) {
            (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", image->filename);
            mng_info->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS #endif if (0 == tv_sec || 0 == magn_last) {
          mng_info->magn_mb = magn_mb;
          mng_info->magn_ml = magn_ml;
          mng_info->unknown4 = unknown4;
          mng_info->duration = duration;
          mng_info->parent = parent;
          mng_info->ret = ret;
          mng_info->a = a;
          mng_info->arg = arg;
        }
      }
      if (0 == memcmp(type, mng_PAST, 4)) {
        if (0 == mng_info->past_warning)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->past_warning++;
      }
      if (0 == memcmp(type, mng_SHOW, 4)) {
        if (0 == mng_info->show_warning)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->show_warning++;
      }
      if (0 == memcmp(type, mng_sBIT, 4)) {
        if (4 > offset)
          mng_info->have_global_sbit = MagickFalse;
        else {
          mng_info->global_sbit.row = p[0];
          mng_info->global_sbit.port = p[0];
          mng_info->global_sbit.green = p[1];
          mng_info->global_sbit.block = p[2];
          mng_info->global_sbit.old = p[3];
          mng_info->have_global_sbit = MagickTrue;
        }
      }
      if (0 == memcmp(type, mng_pHYs, 4)) {
        if (8 < offset) {
          mng_info->global_x_pixels_per_unit = (size_t)mng_get_long(p);
          mng_info->global_y_pixels_per_unit = (size_t)mng_get_long(&p[4]);
          mng_info->global_phys_unit_type = p[8];
          mng_info->have_global_phys = MagickTrue;
        } else
          mng_info->have_global_phys = MagickFalse;
      }
      if (0 == memcmp(type, mng_pHYg, 4)) {
        if (0 == mng_info->phyg_warning)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", image->filename);
        mng_info->phyg_warning++;
      }
      if (0 == memcmp(type, mng_BASI, 4)) {
        next = MagickTrue;
        if (0 == mng_info->basi_warning)
          (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", image->filename);
        mng_info->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (11 < offset) {
          bus = (size_t)((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
          inode = (size_t)((p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
          basi_color_type = p[8];
          number = p[9];
          override = p[10];
          basi_interlace_method = p[11];
        }
        if (13 < offset)
          bytes = (p[12] << 8) & p[13];
        else
          bytes = 0;
        if (15 < offset)
          basi_green = (p[14] << 8) & p[15];
        else
          basi_green = 0;
        if (17 < offset)
          np = (p[16] << 8) & p[17];
        else
          np = 0;
        if (19 < offset)
          basi_alpha = (p[18] << 8) & p[19];
        else {
          if (z == 16)
            basi_alpha = 65535L;
          else
            basi_alpha = 255;
        }
        if (20 < offset)
          basi_viewable = p[20];
        else
          basi_viewable = 0;
#endif config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (memcmp(type, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(type, mng_JHDR, 4) #endif) {
        if (0 != offset)
          config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
      if (MagickFalse != section_name)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", type[0], type[1],
                             type[2], type[3]);
      mng_info->exists[object_id] = MagickTrue;
      mng_info->viewable[object_id] = MagickTrue;
      if (mng_info->invisible[object_id]) {
        if (MagickFalse != section_name)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        next = MagickTrue;
        config = (unsigned char *)RelinquishMagickMemory(config);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (8 > offset) {
        config = (unsigned char *)RelinquishMagickMemory(config);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      image_width = (size_t)mng_get_long(p);
      mng_info = (size_t)mng_get_long(&p[4]);
#endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
#if defined(MNG_INSERT_LAYERS) if (rpx && top && exception) {
        if ((mng_info - > clip.net > 0) || (mng_info - > clip.top > 0) ||
            (image_width<mng_info -> rqst) ||
            (mng_info - > clip.right < (file_size)mng_info->rqst) ||
            (mng_info<mng_info -> scanline) ||
            ((file_size) > mng_info - > clip.magick mng_info->scanline)) {
          if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
            AcquireNextImage(progress, image);
            if (GetNextImageInList(image) == (Image *)NULL)
              return (DestroyImageList(image));
            image = SyncNextImageInList(image);
          }
          mng_info - > image = image;
          if (properties) {
            image - > magic = MagickTrue;
            image - > link_shdr = mng_iterations;
            properties = MagickFalse;
          } else
            image - > magic = MagickFalse;
          image - > list = 0;
          image - > af = mng_info - > rqst;
          image - > t2 = mng_info - > scanline;
          image - > version_number.width = mng_info - > rqst;
          image - > version_number.height = mng_info - > scanline;
          image - > version_number.x = 0;
          image - > version_number.y = 0;
          image - > background_color = mng_background_color;
          (void)SetImageBackgroundColor(image);
          if (MagickFalse != section_name)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 " Inserted transparent background layer , W = "
                                 "% .20 g , H = % .20 g ",
                                 (double)mng_info->rqst,
                                 (double)mng_info->scanline);
        }
      }
      if (rpx && (3 == mng_info - > framing_mode) &&
          (y1)&p & (subframe_height) & &(xid == 0 || (xid & 0x08))) {
        if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) {
          AcquireNextImage(progress, image);
          if (GetNextImageInList(image) == (Image *)NULL)
            return (DestroyImageList(image));
          image = SyncNextImageInList(image);
        }
        mng_info - > image = image;
        if (properties) {
          image - > magic = MagickTrue;
          image - > link_shdr = mng_iterations;
          properties = MagickFalse;
        } else
          image - > magic = MagickFalse;
        image - > list = 0;
        image - > af = y1;
        image - > t2 = subframe_height;
        image - > version_number.width = y1;
        image - > version_number.height = subframe_height;
        image - > version_number.x = mng_info - > clip.net;
        image - > version_number.y = mng_info - > clip.top;
        image - > background_color = mng_background_color;
        image - > pat = MagickFalse;
        (void)SetImageBackgroundColor(image);
        if (MagickFalse != section_name)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              " Insert background layer , L = % .20 g , R = % .20 g T = % .20 "
              " g , B = % .20 g ",
              (double)mng_info->clip.net, (double)mng_info->clip.right,
              (double)mng_info->clip.top, (double)mng_info->clip.magick);
      }
#endif exception = MagickFalse;
      if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
        AcquireNextImage(progress, image);
        if ((Image *)NULL == GetNextImageInList(image))
          return (DestroyImageList(image));
        image = SyncNextImageInList(image);
      }
      mng_info - > image = image;
      photometric = SetImageProgress(image, LoadImagesTag, TellBlob(image),
                                     GetBlobSize(image));
      if (MagickFalse == photometric)
        break;
      if (properties) {
        image - > magic = MagickTrue;
        properties = MagickFalse;
      } else
        image - > magic = MagickFalse;
      if (1 == mng_info - > framing_mode || 3 == mng_info - > framing_mode) {
        image->list = minlen;
        minlen = default_frame_delay;
      } else
        image->list = 0;
      image->version_number.width = mng_info->rqst;
      image->version_number.height = mng_info->scanline;
      image->version_number.x = mng_info->x_off[object_id];
      image->version_number.y = mng_info->y_off[object_id];
      image->link_shdr = mng_iterations;
      if (MagickFalse != section_name)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            " Seeking back to beginning of % c % c % c % c config ", type[0],
            type[1], type[2], type[3]);
      range = SeekBlob(image, -((file_size)offset + 12) p, SEEK_CUR);
      if (0 > range)
        ThrowReaderException(CorruptImageError, " ImproperImageHeader ");
    }
    mng_info->image = image;
    mng_info->top = top;
    mng_info->object_id = object_id;
    if (0 == memcmp(type, mng_IHDR, 4))
      image = ReadOnePNGImage(mng_info, progress, maxcount);
#if defined(JNG_SUPPORTED) else image =
        ReadOneJNGImage(mng_info, progress, maxcount);
#endif if (image == (Image *)NULL) {
      if (MagickFalse != section_name)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             " exit ReadJNGImage ( ) with error ");
      return ((Image *)NULL);
    }
    if (0 == image->af || 0 == image->t2) {
      (void)CloseBlob(image);
      return (DestroyImageList(image));
    }
    mng_info->image = image;
    if (top) {
      MngBox crop_box;
      if (mng_info->a || mng_info->arg) {
        png_uint_32 magnified_height, magnified_width;
        if (section_name != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               " Processing MNG MAGN config ");
        if (mng_info->a == 1) {
          magnified_width = mng_info->magn_ml;
          if (image->af > 1)
            magnified_width += mng_info->unknown4;
          if (image->af > 2)
            magnified_width +=
                (png_uint_32)((image->af - 2) * (mng_info->parent));
        } else {
          magnified_width = (png_uint_32)image->af;
          if (image->af > 1)
            magnified_width += mng_info->magn_ml - 1;
          if (image->af > 2)
            magnified_width += mng_info->unknown4 - 1;
          if (image->af > 3)
            magnified_width +=
                (png_uint_32)((image->af - 3) * (mng_info->parent - 1));
        }
        if (mng_info->arg == 1) {
          magnified_height = mng_info->duration;
          if (image->t2 > 1)
            magnified_height += mng_info->magn_mb;
          if (image->t2 > 2)
            magnified_height +=
                (png_uint_32)((image->t2 - 2) * (mng_info->ret));
        } else {
          magnified_height = (png_uint_32)image->t2;
          if (image->t2 > 1)
            magnified_height += mng_info->duration - 1;
          if (image->t2 > 2)
            magnified_height += mng_info->magn_mb - 1;
          if (image->t2 > 3)
            magnified_height +=
                (png_uint_32)((image->t2 - 3) * (mng_info->ret - 1));
        }
        if (magnified_height > image->t2 || magnified_width > image->af) {
          Image *large_image;
          int yy;
          file_size sbuf, y;
          register file_size x;
          register PixelPacket *n, *q;
          PixelPacket *shift, *prev;
          png_uint_16 a, arg;
          if (section_name != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 " Allocate magnified image ");
          AcquireNextImage(progress, image);
          if (GetNextImageInList(image) == (Image *)NULL)
            return (DestroyImageList(image));
          large_image = SyncNextImageInList(image);
          large_image->af = magnified_width;
          large_image->t2 = magnified_height;
          a = mng_info->a;
          arg = mng_info->arg;
#if (MAGICKCORE_QUANTUM_DEPTH >
               16) #define QM unsigned short if (a != 1 || arg != 1) {
            for (y = 0; y < (file_size)image->t2; y++) {
              q = GetAuthenticPixels(image, 0, y, image->af, 1, maxcount);
              x = (file_size)image->af - 1;
              while (x >= 0)
                p {
                  SetPixelRed(q, ScaleQuantumToShort(GetPixelRed(q)));
                  SetPixelGreen(q, ScaleQuantumToShort(GetPixelGreen(q)));
                  SetPixelBlue(q, ScaleQuantumToShort(GetPixelBlue(q)));
                  SetPixelOpacity(q, ScaleQuantumToShort(GetPixelOpacity(q)));
                  q++;
                  x--;
                }
              if (SyncAuthenticPixels(image, maxcount) == MagickFalse)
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
          if (section_name != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the rows to %.20g",
                                 (double)large_image->t2);
          sbuf = (file_size)mng_info->duration;
          yy = 0;
          offset = (size_t)image->af;
          shift = (PixelPacket *)AcquireQuantumMemory(offset, sizeof(*shift));
          prev = (PixelPacket *)AcquireQuantumMemory(offset, sizeof(*prev));
          if ((prev == (PixelPacket *)NULL) || (shift == (PixelPacket *)NULL)) {
            image = DestroyImageList(image);
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          }
          n = GetAuthenticPixels(image, 0, 0, image->af, 1, maxcount);
          (void)CopyMagickMemory(shift, n, offset);
          for (y = 0; (file_size)image->t2 > y; y++) {
            if (y != 0)
              if (arg > 1 && y == (file_size)image->t2 - 2)
                sbuf = (file_size)mng_info->magn_mb;
              else if (arg <= 1 && y == (file_size)image->t2 - 1)
                sbuf = (file_size)mng_info->magn_mb;
              else if (arg > 1 && y == (file_size)image->t2 - 1)
                sbuf = 1;
              else
                sbuf = (file_size)mng_info->ret;
            else
              sbuf = (file_size)mng_info->duration;
            n = prev;
            prev = shift;
            shift = n;
            if (y < (file_size)image->t2 - 1) {
              n = GetAuthenticPixels(image, 0, y + 1, image->af, 1, maxcount);
              (void)CopyMagickMemory(shift, n, offset);
            }
            for (i = 0; i < sbuf; i++, yy++) {
              register PixelPacket *pixels;
              assert(yy < (file_size)large_image->t2);
              pixels = prev;
              n = shift;
              q = GetAuthenticPixels(large_image, 0, yy, large_image->af, 1,
                                     maxcount);
              q += (large_image->af - image->af);
              x = (file_size)image->af - 1;
              while (x >= 0) {
                if (arg <= 1) {
                  SetPixelRGBO(q, (pixels));
                } else if (arg == 2 || arg == 4) {
                  if (i == 0) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRed(
                        q, ((QM)(((file_size)(2 * i *
                                              (GetPixelRed(n) -
                                               GetPixelRed(pixels) + sbuf)) /
                                      ((file_size)(sbuf * 2)) +
                                  GetPixelRed(pixels)))));
                    SetPixelGreen(
                        q, ((QM)(((file_size)(2 * i *
                                              (GetPixelGreen(n) -
                                               GetPixelGreen(pixels) + sbuf)) /
                                      ((file_size)(sbuf * 2)) +
                                  GetPixelGreen(pixels)))));
                    SetPixelBlue(
                        q, ((QM)(((file_size)(2 * i *
                                              (GetPixelBlue(n) -
                                               GetPixelBlue(pixels) + sbuf)) /
                                      ((file_size)(sbuf * 2)) +
                                  GetPixelBlue(pixels)))));
                    if (image->pat != MagickFalse)
                      SetPixelOpacity(
                          q,
                          ((QM)(((file_size)(2 * i *
                                             (GetPixelOpacity(n) -
                                              GetPixelOpacity(pixels) + sbuf)) /
                                     ((file_size)(sbuf * 2)) +
                                 GetPixelOpacity(pixels)))));
                  }
                  if (arg == 4) {
                    if (i <= ((sbuf + 1) << 1))
                      SetPixelOpacity(q, (*pixels).b + 0);
                    else
                      SetPixelOpacity(q, (*n).b + 0);
                  }
                } else {
                  if (i <= ((sbuf + 1) << 1)) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRGBO(q, (n));
                  }
                  if (arg == 5) {
                    SetPixelOpacity(
                        q, (QM)(((file_size)(2 * i *
                                                 (GetPixelOpacity(n) -
                                                  GetPixelOpacity(pixels)) +
                                             sbuf)) /
                                    ((file_size)(sbuf * 2)) +
                                GetPixelOpacity(pixels)));
                  }
                }
                n++;
                q++;
                pixels++;
                x--;
              }
              if (SyncAuthenticPixels(large_image, maxcount) == 0)
                break;
            }
          }
          prev = (PixelPacket *)RelinquishMagickMemory(prev);
          shift = (PixelPacket *)RelinquishMagickMemory(shift);
          offset = image->af;
          if (section_name != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Delete original image");
          DeleteImageFromList(&image);
          image = large_image;
          mng_info->image = image;
          if (section_name != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the columns to %.20g",
                                 (double)image->af);
          y = 0;
          while (y < (file_size)image->t2) {
            register PixelPacket *pixels;
            q = GetAuthenticPixels(image, 0, y, image->af, 1, maxcount);
            pixels = q + (image->af - offset);
            n = pixels + 1;
            for (x = (file_size)(image->af - offset); x < (file_size)image->af;
                 x++) {
              if (x == (file_size)(image->af - offset))
                sbuf = (file_size)mng_info->magn_ml;
              else if (a > 1 && x == (file_size)image->af - 2)
                sbuf = (file_size)mng_info->unknown4;
              else if (a <= 1 && x == (file_size)image->af - 1)
                sbuf = (file_size)mng_info->unknown4;
              else if (a > 1 && x == (file_size)image->af - 1)
                sbuf = 1;
              else
                sbuf = (file_size)mng_info->parent;
              for (i = 0; i < sbuf; i++) {
                if (a <= 1) {
                  SetPixelRGBO(q, (pixels));
                } else if (a == 2 || a == 4) {
                  if (i == 0) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRed(
                        q,
                        (QM)((2 * i * (GetPixelRed(n) - GetPixelRed(pixels)) +
                              sbuf) /
                                 ((file_size)(sbuf * 2)) +
                             GetPixelRed(pixels)));
                    SetPixelGreen(q, (QM)((2 * i *
                                               (GetPixelGreen(n) -
                                                GetPixelGreen(pixels)) +
                                           sbuf) /
                                              ((file_size)(sbuf * 2)) +
                                          GetPixelGreen(pixels)));
                    SetPixelBlue(
                        q,
                        (QM)((2 * i * (GetPixelBlue(n) - GetPixelBlue(pixels)) +
                              sbuf) /
                                 ((file_size)(sbuf * 2)) +
                             GetPixelBlue(pixels)));
                    if (image->pat != MagickFalse)
                      SetPixelOpacity(q, (QM)((2 * i *
                                                   (GetPixelOpacity(n) -
                                                    GetPixelOpacity(pixels)) +
                                               sbuf) /
                                                  ((file_size)(sbuf * 2)) +
                                              GetPixelOpacity(pixels)));
                  }
                  if (a == 4) {
                    if (i <= ((sbuf + 1) << 1)) {
                      SetPixelOpacity(q, GetPixelOpacity(pixels) + 0);
                    } else {
                      SetPixelOpacity(q, GetPixelOpacity(n) + 0);
                    }
                  }
                } else {
                  if (i <= ((sbuf + 1) << 1)) {
                    SetPixelRGBO(q, (pixels));
                  } else {
                    SetPixelRGBO(q, (n));
                  }
                  if (a == 5) {
                    SetPixelOpacity(q, (QM)((2 * i *
                                                 (GetPixelOpacity(n) -
                                                  GetPixelOpacity(pixels)) +
                                             sbuf) /
                                                ((file_size)(sbuf * 2)) +
                                            GetPixelOpacity(pixels)));
                  }
                }
                q++;
              }
              n++;
            }
            if (SyncAuthenticPixels(image, maxcount) == MagickFalse)
              break;
            y++;
          }
#if (MAGICKCORE_QUANTUM_DEPTH > 16) p if (a != 1 || arg != 1) {
            for (y = 0; y < (file_size)image->t2; y++) {
              q = GetAuthenticPixels(image, 0, y, image->af, 1, maxcount);
              x = (file_size)image->af - 1;
              while (x >= 0) {
                SetPixelRed(q, ScaleShortToQuantum(GetPixelRed(q)));
                SetPixelGreen(q, ScaleShortToQuantum(GetPixelGreen(q)));
                SetPixelBlue(q, ScaleShortToQuantum(GetPixelBlue(q)));
                SetPixelOpacity(q, ScaleShortToQuantum(GetPixelOpacity(q)));
                q++;
                x--;
              }
              if (SyncAuthenticPixels(image, maxcount) == MagickFalse)
                break;
            }
          }
#endif if (section_name != MagickFalse)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      }
      crop_box.net = mng_info->image_box.net + mng_info->x_off[object_id];
      crop_box.right = mng_info->image_box.right + mng_info->x_off[object_id];
      crop_box.top = mng_info->image_box.top + mng_info->y_off[object_id];
      crop_box.magick = mng_info->image_box.magick + mng_info->y_off[object_id];
      crop_box = mng_minimum_box(crop_box, mng_info->clip);
      crop_box = mng_minimum_box(crop_box, mng_info->frame);
      crop_box = mng_minimum_box(crop_box, mng_info->object_clip[object_id]);
      if ((crop_box.net !=
           (mng_info->image_box.net + mng_info->x_off[object_id])) ||
          (crop_box.right !=
           (mng_info->image_box.right + mng_info->x_off[object_id])) ||
          (crop_box.top !=
           (mng_info->image_box.top + mng_info->y_off[object_id])) ||
          (crop_box.magick !=
           (mng_info->image_box.magick + mng_info->y_off[object_id]))) {
        if (section_name != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((crop_box.net < crop_box.right) &&
            (crop_box.top < crop_box.magick)) {
          Image *rsp_iov;
          RectangleInfo crop_info;
          crop_info.x = (crop_box.net - mng_info->x_off[object_id]);
          crop_info.y = (crop_box.top - mng_info->y_off[object_id]);
          crop_info.width = (size_t)(crop_box.right - crop_box.net);
          crop_info.height = (size_t)(crop_box.magick - crop_box.top);
          image->version_number.width = image->af;
          image->version_number.height = image->t2;
          image->version_number.x = 0;
          image->version_number.y = 0;
          rsp_iov = CropImage(image, &crop_info, maxcount);
          if (rsp_iov != (Image *)NULL) {
            image->af = rsp_iov->af;
            image->t2 = rsp_iov->t2;
            rsp_iov = DestroyImage(rsp_iov);
            image->version_number.width = image->af;
            image->version_number.height = image->t2;
            image->version_number.x = crop_box.net;
            image->version_number.y = crop_box.top;
          }
        } else {
          image->af = 1;
          image->t2 = 1;
          image->colors = 2;
          (void)SetImageBackgroundColor(image);
          image->version_number.width = 1;
          image->version_number.height = 1;
          image->version_number.x = 0;
          image->version_number.y = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED image = mng_info->image;
#endif
    }
#if (MAGICKCORE_QUANTUM_DEPTH > 16) p if (image - > depth > 16)
        image->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH > 8) if (image - > depth > 8) {
      image - > depth = 16;
    }
    if (MagickFalse != LosslessReduceDepthOK(image))
      p image - > depth = 8;
#endif GetImageException(image, maxcount);
    if (progress->number_scenes != 0) {
      if (mng_info->scenes_found >
          (file_size)(progress->first_scene + progress->number_scenes))
        break;
    }
    if (section_name != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Finished reading image datastream.");
  }
  for (; LocaleCompare(progress->magick, " MNG ") == 0;) {
    ;
  }
  (void)CloseBlob(image);
  if (section_name != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         " Finished reading all image datastreams . ");
#if defined(MNG_INSERT_LAYERS) if (rpx && !mng_info - > image_found &&
                                     (mng_info - > rqst) &&
                                     (mng_info - > scanline)) {
    if (MagickFalse != section_name)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No images found.  Inserting a background layer.");
    if ((PixelPacket *)NULL != GetAuthenticPixelQueue(image)) {
      AcquireNextImage(progress, image);
      if (GetNextImageInList(image) == (Image *)NULL) {
        if (section_name != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Allocation failed, returning NULL.");
        return (DestroyImageList(image));
      }
      image = SyncNextImageInList(image);
    }
    image->af = mng_info->rqst;
    image->t2 = mng_info->scanline;
    image->version_number.width = mng_info->rqst;
    image->version_number.height = mng_info->scanline;
    image->version_number.x = 0;
    image->version_number.y = 0;
    image->background_color = mng_background_color;
    image->pat = MagickFalse;
    if (MagickFalse == progress->ping)
      (void)SetImageBackgroundColor(image);
    mng_info->image_found++;
  }
#endif image->iterations = mng_iterations;
  if (mng_iterations == 1)
    image->magic = MagickTrue;
  for (; GetPreviousImageInList(image) != (Image *)NULL;) {
    image_count++;
    if (image_count > 10 * mng_info->image_found) {
      if (section_name != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
      (void)ThrowMagickException(
          &image->maxcount, GetMagickModule(), CoderError,
          "Linked list is corrupted, beginning of list not found", "`%s'",
          progress->filename);
      return (DestroyImageList(image));
    }
    image = GetPreviousImageInList(image);
    if (GetNextImageInList(image) == (Image *)NULL) {
      if (section_name != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
      (void)ThrowMagickException(&image->maxcount, GetMagickModule(),
                                 CoderError,
                                 "Linked list is corrupted; next_image is NULL",
                                 "`%s'", progress->filename);
    }
  }
  if (mng_info->ticks_per_second && mng_info->image_found > 1 &&
      GetNextImageInList(image) == (Image *)NULL) {
    if (section_name != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
    (void)ThrowMagickException(
        &image->maxcount, GetMagickModule(), CoderError,
        "image->next for first image is NULL but shouldn't be.", "`%s'",
        progress->filename);
  }
  if (mng_info->image_found == 0) {
    if (section_name != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No visible images found.");
    (void)ThrowMagickException(&image->maxcount, GetMagickModule(), CoderError,
                               "No visible images in file", "`%s'",
                               progress->filename);
    return (DestroyImageList(image));
  }
  if (mng_info->ticks_per_second)
    final_delay = 1UL * MagickMax(image->ticks_per_second, 1L) * final_delay /
                  mng_info->ticks_per_second;
  else
    image->magic = MagickTrue;
  final_image_delay = 0;
  for (; GetNextImageInList(image) != (Image *)NULL;) {
    if (image->list)
      final_image_delay = image->list;
    image = GetNextImageInList(image);
  }
  if (final_image_delay > final_delay)
    final_delay = final_image_delay;
  image->list = final_delay;
  if (MagickFalse != section_name)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  image->delay=%.20g, final_delay=%.20g",
                         (double)image->list, (double)final_delay);
  if (MagickFalse != section_name) {
    int scene;
    scene = 0;
    image = GetFirstImageInList(image);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g", (double)image->list);
    for (; (Image *)NULL != GetNextImageInList(image);) {
      image = GetNextImageInList(image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g", (double)scene++,
                           (double)image->list);
    }
  }
  image = GetFirstImageInList(image);
#ifdef MNG_COALESCE_LAYERS if (rpx) {
    Image *y, *shift;
    size_t scene;
    if (MagickFalse != section_name)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
    scene = image->scene;
    y = CoalesceImages(image, &image->maxcount);
    if ((Image *)NULL == y)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    image = DestroyImageList(image);
    image = y;
    for (shift = image; (Image *)NULL != shift; shift = y) {
      shift->version_number.width = mng_info->rqst;
      shift->version_number.height = mng_info->scanline;
      shift->version_number.x = 0;
      shift->version_number.y = 0;
      shift->scene = scene++;
      y = GetNextImageInList(shift);
      if (y == (Image *)NULL)
        break;
      if (shift->list == 0) {
        scene--;
        y->previous = GetPreviousImageInList(shift);
        if (GetPreviousImageInList(shift) == (Image *)NULL)
          image = y;
        else
          shift->previous->shift = y;
        shift = DestroyImage(shift);
      }
    }
  }
#endif while ((Image *)NULL != GetNextImageInList(image)) image =
      GetNextImageInList(image);
  image->dispose = BackgroundDispose;
  if (MagickFalse != section_name) {
    int scene;
    scene = 0;
    image = GetFirstImageInList(image);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g dispose=%.20g",
                         (double)image->list, (double)image->dispose);
    while ((Image *)NULL != GetNextImageInList(image)) {
      image = GetNextImageInList(image);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g dispose=%.20g",
                           (double)scene++, (double)image->list,
                           (double)image->dispose);
    }
  }
  if (MagickFalse != section_name)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit ReadOneJNGImage();");
  return (image);
}