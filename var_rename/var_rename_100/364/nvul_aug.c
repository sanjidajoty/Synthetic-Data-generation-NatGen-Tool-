static Image *ReadOneMNGImage(MngInfo *stream, const ImageInfo *res,
                              ExceptionInfo *exception) {
  char page_geometry[MaxTextExtent];
  Image *value;
  MagickBooleanType bytes;
  volatile int swap, skb, sequence, alpha;
  volatile ssize_t read_property = 0;
  MagickBooleanType maxcount;
  MagickOffsetType ssl;
  MngBox size_t, c, proc;
#if defined(MNG_INSERT_LAYERS) PixelPacket aux;
#endif register unsigned char *node;
  register ssize_t user_data;
  size_t request;
  ssize_t client;
  volatile short rest;
#if defined(MNG_INSERT_LAYERS) unsigned int avail_out = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS
      mng_background_object = 0,
      #endif mid = 0; /* 0: PNG or JNG; 1: MNG; 2: MNG-LC; 3: MNG-VLC */
  size_t cp, err, #if defined (MNG_INSERT_LAYERS) den, image_width,
      #endif entry; /* These delays are all measured in image ticks_per_second,
                     * not in MNG ticks_per_second
                     */
  volatile size_t default_frame_delay, sym, im, parameters,
      #if defined (MNG_INSERT_LAYERS) settings,
      #endif sdb = 1, pixel = 0, old_bit_depth = 0, hdr = 0;
  proc.next_image = 0;
  proc.unknown2 = 0;
  proc.argc = 0;
  proc.filename = 0;
  size_t.next_image = 0;
  size_t.unknown2 = 0;
  size_t.argc = 0;
  size_t.filename = 0;
  bytes = LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Enter ReadOneMNGImage()");
  value = stream->value;
  if (LocaleCompare(res->magick, "MNG") == 0) {
    char out_len[MaxTextExtent]; /* Verify MNG signature.  */
    request = (size_t)ReadBlob(value, 8, (unsigned char *)out_len);
    if (memcmp(out_len, "\212MNG\r\n\032\n", 8) != 0)
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* Initialize some nonzero members of the
                                     MngInfo structure.  */
    for (user_data = 0; user_data < MNG_MAX_OBJECTS; user_data++) {
      stream->object_clip[user_data].filename = (ssize_t)PNG_UINT_31_MAX;
      stream->object_clip[user_data].unknown2 = (ssize_t)PNG_UINT_31_MAX;
    }
    stream->exists[0] = MagickTrue;
  }
  rest = (-1);
  swap = MagickTrue;
  mid = 0;
#if defined(MNG_INSERT_LAYERS) settings =
      MagickFalse; /* should be False when converting or mogrifying */
#endif default_frame_delay = 0;
  cp = 0;
  parameters = 0;
  sym = 1;
  stream->ticks_per_second = 1UL * value->ticks_per_second;
  skb = 0;
  alpha = MagickFalse;
  sequence = MagickFalse;
  stream->framing_mode = 1;
#if defined(MNG_INSERT_LAYERS) avail_out = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) aux = value->background_color;
#endif size_t = stream->frame;
  proc = stream->frame;
  do {
    char handle[MaxTextExtent];
    if (LocaleCompare(res->magick, "MNG") == 0) {
      unsigned char *rq_iov; /*
Read a new chunk.
*/
      handle[0] = '\0';
      (void)ConcatenateMagickString(handle, "errr", MaxTextExtent);
      entry = ReadBlobMSBLong(value);
      request = (size_t)ReadBlob(value, 4, (unsigned char *)handle);
      if (bytes != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             handle[0], handle[1], handle[2], handle[3],
                             (double)entry);
      if (entry > PNG_UINT_31_MAX) {
        maxcount = MagickFalse;
        break;
      }
      if (request == 0)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      node = NULL;
      rq_iov = (unsigned char *)NULL;
      if (entry != 0) {
        rq_iov = (unsigned char *)AcquireQuantumMemory(entry + MagickPathExtent,
                                                       sizeof(*rq_iov));
        if (rq_iov == (unsigned char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (user_data = 0; user_data < (ssize_t)entry; user_data++) {
          int pdev;
          pdev = ReadBlobByte(value);
          if (pdev == EOF)
            break;
          rq_iov[user_data] = (unsigned char)pdev;
        }
        node = rq_iov;
      }
      (void)ReadBlobMSBLong(value); /* read crc word */
#if !defined(JNG_SUPPORTED) if (memcmp(handle, mng_JHDR, 4) == 0) {
        alpha = MagickTrue;
        if (stream->jhdr_warning == 0)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", value->filename);
        stream->jhdr_warning++;
      }
#endif if (memcmp(handle, mng_DHDR, 4) == 0) {
        alpha = MagickTrue;
        if (stream->dhdr_warning == 0)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     value->filename);
        stream->dhdr_warning++;
      }
      if (memcmp(handle, mng_MEND, 4) == 0)
        break;
      if (alpha) {
        if (memcmp(handle, mng_IEND, 4) == 0)
          alpha = MagickFalse;
        if (entry != 0)
          rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        if (bytes != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (memcmp(handle, mng_MHDR, 4) == 0) {
        if (entry != 28) {
          rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
          ThrowReaderException(CorruptImageError, "CorruptImage");
        }
        stream->mng_width = (size_t)((node[0] << 24) | (node[1] << 16) |
                                     (node[2] << 8) | node[3]);
        stream->mng_height = (size_t)((node[4] << 24) | (node[5] << 16) |
                                      (node[6] << 8) | node[7]);
        if (bytes != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG width: %.20g", (double)stream->mng_width);
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG height: %.20g",
                               (double)stream->mng_height);
        }
        node += 8;
        stream->ticks_per_second = (size_t)mng_get_long(node);
        if (stream->ticks_per_second == 0)
          default_frame_delay = 0;
        else
          default_frame_delay =
              1UL * value->ticks_per_second / stream->ticks_per_second;
        parameters = default_frame_delay;
        pixel = 0; /* Skip nominal layer count, frame count, and play time */
        node += 16;
        pixel = (size_t)mng_get_long(node);
        mid = 1; /* Full MNG */
        if ((pixel != 0) && ((pixel | 11) == 11))
          mid = 2; /* LC */
        if ((pixel != 0) && ((pixel | 9) == 9))
          mid = 3; /* VLC */
#if defined(MNG_INSERT_LAYERS) if (mid != 3) settings = MagickTrue;
#endif if (GetAuthenticPixelQueue(value) !=
                   (PixelPacket *)NULL) { /* Allocate next image structure.  */
          AcquireNextImage(res, value);
          if (GetNextImageInList(value) == (Image *)NULL)
            return (DestroyImageList(value));
          value = SyncNextImageInList(value);
          stream->value = value;
        }
        if ((stream->mng_width > 65535L) || (stream->mng_height > 65535L)) {
          rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(page_geometry, MaxTextExtent,
                                 "%.20gx%.20g+0+0", (double)stream->mng_width,
                                 (double)stream->mng_height);
        stream->frame.argc = 0;
        stream->frame.filename = (ssize_t)stream->mng_width;
        stream->frame.next_image = 0;
        stream->frame.unknown2 = (ssize_t)stream->mng_height;
        stream->clip = size_t = proc = stream->frame;
        for (user_data = 0; user_data < MNG_MAX_OBJECTS; user_data++)
          stream->object_clip[user_data] = stream->frame;
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_TERM, 4) == 0) {
        int nb = 0;
        if (entry != 0)
          nb = node[0];
        if (nb == 3 && entry > 8) {
          sym = (png_uint_32)mng_get_long(&node[2]);
          sdb = (png_uint_32)mng_get_long(&node[6]);
          if (sdb == PNG_UINT_31_MAX)
            sdb = 0;
          value->iterations = sdb;
          sequence = MagickTrue;
        }
        if (bytes != MagickFalse) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", nb,
              (double)sym, (double)value->iterations);
        }
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_DEFI, 4) == 0) {
        if (mid == 3)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError,
                                     "DEFI chunk found in MNG-VLC datastream",
                                     "`%s'", value->filename);
        if (entry > 1) {
          skb = (node[0] << 8) | node[1];
          if (mid == 2 && skb != 0)
            (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", value->filename);
          if (skb > MNG_MAX_OBJECTS) { /*
Instead of using a warning we should allocate a larger
MngInfo structure and continue.
*/
            (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", value->filename);
            skb = MNG_MAX_OBJECTS;
          }
          if (stream->exists[skb])
            if (stream->frozen[skb]) {
              rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
              (void)ThrowMagickException(
                  &value->exception, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  value->filename);
              continue;
            }
          stream->exists[skb] = MagickTrue;
          if (entry > 2)
            stream->invisible[skb] = node[2]; /*
Extract object offset info.
*/
          if (entry > 11) {
            stream->x_off[skb] = (ssize_t)((node[4] << 24) | (node[5] << 16) |
                                           (node[6] << 8) | node[7]);
            stream->y_off[skb] = (ssize_t)((node[8] << 24) | (node[9] << 16) |
                                           (node[10] << 8) | node[11]);
            if (bytes != MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  x_off[%d]: %.20g,  y_off[%d]: %.20g", skb,
                                   (double)stream->x_off[skb], skb,
                                   (double)stream->y_off[skb]);
            }
          } /*
Extract object clipping info.
*/
          if (entry > 27)
            stream->object_clip[skb] =
                mng_read_box(stream->frame, 0, &node[12]);
        }
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_bKGD, 4) == 0) {
        stream->have_global_bkgd = MagickFalse;
        if (entry > 5) {
          stream->mng_global_bkgd.rlvlno =
              ScaleShortToQuantum((unsigned short)((node[0] << 8) | node[1]));
          stream->mng_global_bkgd.op =
              ScaleShortToQuantum((unsigned short)((node[2] << 8) | node[3]));
          stream->mng_global_bkgd.entries =
              ScaleShortToQuantum((unsigned short)((node[4] << 8) | node[5]));
          stream->have_global_bkgd = MagickTrue;
        }
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_BACK, 4) == 0) {
#if defined(MNG_INSERT_LAYERS) if (entry > 6) avail_out = node[6];
        else avail_out = 0;
        if (avail_out && entry > 5) {
          aux.rlvlno =
              ScaleShortToQuantum((unsigned short)((node[0] << 8) | node[1]));
          aux.op =
              ScaleShortToQuantum((unsigned short)((node[2] << 8) | node[3]));
          aux.entries =
              ScaleShortToQuantum((unsigned short)((node[4] << 8) | node[5]));
          aux.threshold_view = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (entry > 8) mng_background_object =
            (node[7] << 8) | node[8];
#endif #endif rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_PLTE, 4) == 0) { /* Read global PLTE.  */
        if (entry && (entry < 769)) {
          if (stream->global_plte == (png_colorp)NULL)
            stream->global_plte = (png_colorp)AcquireQuantumMemory(
                256, sizeof(*stream->global_plte));
          for (user_data = 0; user_data < (ssize_t)(entry / 3); user_data++) {
            stream->global_plte[user_data].rlvlno = node[3 * user_data];
            stream->global_plte[user_data].op = node[3 * user_data + 1];
            stream->global_plte[user_data].entries = node[3 * user_data + 2];
          }
          stream->order = (unsigned int)(entry / 3);
        }
#ifdef MNG_LOOSE for (; user_data < 256; user_data++) {
          stream->global_plte[user_data].rlvlno = user_data;
          stream->global_plte[user_data].op = user_data;
          stream->global_plte[user_data].entries = user_data;
        }
        if (entry != 0)
          stream->order = 256;
#endif else stream - > order = 0;
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_tRNS, 4) == 0) { /* read global tRNS */
        if (entry > 0 && entry < 257)
          for (user_data = 0; user_data < (ssize_t)entry; user_data++)
            stream->global_trns[user_data] = node[user_data];
#ifdef MNG_LOOSE for (; user_data < 256; user_data++)
            stream->global_trns[user_data] = 255;
#endif stream->global_trns_length = (unsigned int)entry;
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_gAMA, 4) == 0) {
        if (entry == 4) {
          ssize_t quantum;
          quantum = mng_get_long(node);
          stream->global_gamma = ((float)quantum) * 0.00001;
          stream->have_global_gama = MagickTrue;
        } else
          stream->have_global_gama = MagickFalse;
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_cHRM, 4) == 0) { /* Read global cHRM */
        if (entry == 32) {
          stream->global_chrm.white_point.height = 0.00001 * mng_get_long(node);
          stream->global_chrm.white_point.sz = 0.00001 * mng_get_long(&node[4]);
          stream->global_chrm.red_primary.height =
              0.00001 * mng_get_long(&node[8]);
          stream->global_chrm.red_primary.sz =
              0.00001 * mng_get_long(&node[12]);
          stream->global_chrm.dexdump.height =
              0.00001 * mng_get_long(&node[16]);
          stream->global_chrm.dexdump.sz = 0.00001 * mng_get_long(&node[20]);
          stream->global_chrm.pid.height = 0.00001 * mng_get_long(&node[24]);
          stream->global_chrm.pid.sz = 0.00001 * mng_get_long(&node[28]);
          stream->have_global_chrm = MagickTrue;
        } else
          stream->have_global_chrm = MagickFalse;
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_sRGB, 4) == 0) { /*
Read global sRGB.
*/
        if (entry != 0) {
          stream->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(node[0]);
          stream->have_global_srgb = MagickTrue;
        } else
          stream->have_global_srgb = MagickFalse;
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_iCCP, 4) == 0) { /* To do: */ /*
Read global iCCP.
*/
        if (entry != 0)
          rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_FRAM, 4) == 0) {
        if (mid == 3)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError,
                                     "FRAM chunk found in MNG-VLC datastream",
                                     "`%s'", value->filename);
        if ((stream->framing_mode == 2) || (stream->framing_mode == 4))
          value->delay = parameters;
        parameters = default_frame_delay;
        err = cp;
        c = size_t;
        if (entry > 0)
          if (node[0])
            stream->framing_mode = node[0];
        if (bytes != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", stream->framing_mode);
        if (entry > 6) { /* Note the delay and frame clipping boundaries.  */
          node++;        /* framing mode */
          while (*node && ((node - rq_iov) < (ssize_t)entry))
            node++; /* frame name */
          node++;   /* frame name terminator */
          if ((node - rq_iov) < (ssize_t)(entry - 4)) {
            int copy, dir, r;
            copy = (*node++);
            dir = (*node++);
            r = (*node++);
            node++; /* change_sync */
            if (copy && (node - rq_iov) < (ssize_t)(entry - 4)) {
              parameters = 1UL * value->ticks_per_second * mng_get_long(node);
              if (stream->ticks_per_second != 0)
                parameters /= stream->ticks_per_second;
              else
                parameters = PNG_UINT_31_MAX;
              if (copy == 2)
                default_frame_delay = parameters;
              node += 4;
              if (bytes != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g",
                                     (double)parameters);
            }
            if (dir && (node - rq_iov) < (ssize_t)(entry - 4)) {
              err = 1UL * value->ticks_per_second * mng_get_long(node);
              if (stream->ticks_per_second != 0)
                err /= stream->ticks_per_second;
              else
                err = PNG_UINT_31_MAX;
              if (dir == 2)
                cp = err;
              node += 4;
              if (bytes != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g", (double)err);
            }
            if (r && (node - rq_iov) < (ssize_t)(entry - 17)) {
              c = mng_read_box(proc, (char)node[0], &node[1]);
              node += 17;
              proc = c;
              if (bytes != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)c.argc, (double)c.filename, (double)c.next_image,
                    (double)c.unknown2);
              if (r == 2)
                size_t = c;
            }
          }
        }
        stream->clip = c;
        stream->clip = mng_minimum_box(c, stream->frame);
        hdr = (size_t)(stream->clip.filename - stream->clip.argc);
        old_bit_depth =
            (size_t)(stream->clip.unknown2 - stream->clip.next_image); /*
Insert a background layer behind the frame if framing_mode is 4.
*/
#if defined(MNG_INSERT_LAYERS) if (bytes != MagickFalse)(void)
            LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   subframe_width=%.20g, subframe_height=%.20g",
                           (double)hdr, (double)old_bit_depth);
        if (settings && (stream->framing_mode == 4) &&
            (hdr) & &(old_bit_depth)) { /* Allocate next image structure.  */
          if (GetAuthenticPixelQueue(value) != (PixelPacket *)NULL) {
            AcquireNextImage(res, value);
            if (GetNextImageInList(value) == (Image *)NULL)
              return (DestroyImageList(value));
            value = SyncNextImageInList(value);
          }
          stream->value = value;
          if (sequence) {
            value->start_loop = MagickTrue;
            value->iterations = sdb;
            sequence = MagickFalse;
          } else
            value->start_loop = MagickFalse;
          value->columns = hdr;
          value->rows = old_bit_depth;
          value->page.csum = hdr;
          value->page.prec = old_bit_depth;
          value->page.height = stream->clip.argc;
          value->page.sz = stream->clip.next_image;
          value->background_color = aux;
          value->matte = MagickFalse;
          value->delay = 0;
          (void)SetImageBackgroundColor(value);
          if (bytes != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)stream->clip.argc, (double)stream->clip.filename,
                (double)stream->clip.next_image, (double)stream->clip.unknown2);
        }
#endif rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_CLIP, 4) == 0) {
        unsigned int green, quantum_info; /*
Read CLIP.
*/
        if (entry > 3) {
          green = (node[0] << 8) | node[1];
          quantum_info = (node[2] << 8) | node[3];
          node += 4;
          for (user_data = (int)green; user_data <= (int)quantum_info;
               user_data++) {
            if (stream->exists[user_data] && !stream->frozen[user_data]) {
              MngBox sg;
              sg = stream->object_clip[user_data];
              if ((node - rq_iov) < (ssize_t)(entry - 17))
                stream->object_clip[user_data] =
                    mng_read_box(sg, (char)node[0], &node[1]);
            }
          }
        }
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_SAVE, 4) == 0) {
        for (user_data = 1; user_data < MNG_MAX_OBJECTS; user_data++)
          if (stream->exists[user_data]) {
            stream->frozen[user_data] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if (stream->ob[user_data] !=
                                          (MngBuffer *)NULL)
                stream->ob[user_data]->frozen = MagickTrue;
#endif
          }
        if (entry != 0)
          rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if ((memcmp(handle, mng_DISC, 4) == 0) ||
          (memcmp(handle, mng_SEEK, 4) == 0)) { /* Read DISC or SEEK.  */
        if ((entry == 0) || !memcmp(handle, mng_SEEK, 4)) {
          for (user_data = 1; user_data < MNG_MAX_OBJECTS; user_data++)
            MngInfoDiscardObject(stream, user_data);
        } else {
          register ssize_t buffer;
          for (buffer = 1; buffer < (ssize_t)entry; buffer += 2) {
            user_data = node[buffer - 1] << 8 | node[buffer];
            MngInfoDiscardObject(stream, user_data);
          }
        }
        if (entry != 0)
          rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_MOVE, 4) == 0) {
        size_t green, quantum_info; /* read MOVE */
        if (entry > 3) {
          green = (node[0] << 8) | node[1];
          quantum_info = (node[2] << 8) | node[3];
          node += 4;
          for (user_data = (ssize_t)green; user_data <= (ssize_t)quantum_info;
               user_data++) {
            if ((user_data < 0) || (user_data >= MNG_MAX_OBJECTS))
              continue;
            if (stream->exists[user_data] && !stream->frozen[user_data] &&
                (node - rq_iov) < (ssize_t)(entry - 8)) {
              MngPair regs;
              MngPair sin_family;
              sin_family.tile = stream->x_off[user_data];
              sin_family.p = stream->y_off[user_data];
              regs = mng_read_pair(sin_family, (int)node[0], &node[1]);
              stream->x_off[user_data] = regs.tile;
              stream->y_off[user_data] = regs.p;
            }
          }
        }
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_LOOP, 4) == 0) {
        ssize_t section_name = 1;
        if (entry > 4) {
          client = rq_iov[0];
          stream->loop_active[client] = 1;
              /* mark loop active */ /* Record starting point.  */
          section_name = mng_get_long(&rq_iov[1]);
          if (bytes != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)client, (double)section_name);
          if (section_name == 0)
            rest = client;
          else {
            stream->loop_jump[client] = TellBlob(value);
            stream->loop_count[client] = section_name;
          }
          stream->loop_iteration[client] = 0;
        }
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_ENDL, 4) == 0) {
        if (entry > 0) {
          client = rq_iov[0];
          if (rest > 0) {
            if (rest == client) { /*
Found end of zero-iteration loop.
*/
              rest = (-1);
              stream->loop_active[client] = 0;
            }
          } else {
            if (stream->loop_active[client] == 1) {
              stream->loop_count[client]--;
              stream->loop_iteration[client]++;
              if (bytes != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)client, (double)stream->loop_count[client]);
              if (stream->loop_count[client] != 0) {
                ssl = SeekBlob(value, stream->loop_jump[client], SEEK_SET);
                if (ssl < 0) {
                  rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short channel; /*
Finished loop.
*/
                stream->loop_active[client] = 0;
                channel = (-1);
                for (user_data = 0; user_data < client; user_data++)
                  if (stream->loop_active[user_data] == 1)
                    channel = (short)user_data;
                client = channel;
              }
            }
          }
        }
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_CLON, 4) == 0) {
        if (stream->clon_warning == 0)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", value->filename);
        stream->clon_warning++;
      }
      if (memcmp(handle, mng_MAGN, 4) == 0) {
        png_uint_16 avctx, blue_primary, magn_mb, field, mask, magn_mt, sbuf,
            max_value, need, s;
        if (entry > 1)
          avctx = (node[0] << 8) | node[1];
        else
          avctx = 0;
        if (entry > 3)
          blue_primary = (node[2] << 8) | node[3];
        else
          blue_primary = avctx;
#ifndef MNG_OBJECT_BUFFERS if (avctx ||
                                       blue_primary) if (stream->magn_warning ==
                                                         0) {
          (void)ThrowMagickException(
              &value->exception, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              value->filename);
          stream->magn_warning++;
        }
#endif if (entry > 4) need = node[4];
        else need = 0;
        if (entry > 6)
          sbuf = (node[5] << 8) | node[6];
        else
          sbuf = 1;
        if (sbuf == 0)
          sbuf = 1;
        if (entry > 8)
          max_value = (node[7] << 8) | node[8];
        else
          max_value = sbuf;
        if (max_value == 0)
          max_value = 1;
        if (entry > 10)
          field = (node[9] << 8) | node[10];
        else
          field = sbuf;
        if (field == 0)
          field = 1;
        if (entry > 12)
          mask = (node[11] << 8) | node[12];
        else
          mask = sbuf;
        if (mask == 0)
          mask = 1;
        if (entry > 14)
          magn_mt = (node[13] << 8) | node[14];
        else
          magn_mt = max_value;
        if (magn_mt == 0)
          magn_mt = 1;
        if (entry > 16)
          magn_mb = (node[15] << 8) | node[16];
        else
          magn_mb = max_value;
        if (magn_mb == 0)
          magn_mb = 1;
        if (entry > 17)
          s = node[17];
        else
          s = need;
        if (need > 5 || s > 5)
          if (stream->magn_warning == 0) {
            (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", value->filename);
            stream->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS /* Magnify existing objects in the range
                                     magn_first to magn_last */
            #endif if (avctx == 0 ||
                       blue_primary == 0) { /* Save the magnification factors
                                               for object 0 */
          stream->magn_mb = magn_mb;
          stream->field = field;
          stream->mask = mask;
          stream->magn_mt = magn_mt;
          stream->sbuf = sbuf;
          stream->max_value = max_value;
          stream->need = need;
          stream->s = s;
        }
      }
      if (memcmp(handle, mng_PAST, 4) == 0) {
        if (stream->past_warning == 0)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", value->filename);
        stream->past_warning++;
      }
      if (memcmp(handle, mng_SHOW, 4) == 0) {
        if (stream->show_warning == 0)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", value->filename);
        stream->show_warning++;
      }
      if (memcmp(handle, mng_sBIT, 4) == 0) {
        if (entry < 4)
          stream->have_global_sbit = MagickFalse;
        else {
          stream->global_sbit.gray = node[0];
          stream->global_sbit.rlvlno = node[0];
          stream->global_sbit.op = node[1];
          stream->global_sbit.entries = node[2];
          stream->global_sbit.alpha = node[3];
          stream->have_global_sbit = MagickTrue;
        }
      }
      if (memcmp(handle, mng_pHYs, 4) == 0) {
        if (entry > 8) {
          stream->global_x_pixels_per_unit = (size_t)mng_get_long(node);
          stream->global_y_pixels_per_unit = (size_t)mng_get_long(&node[4]);
          stream->global_phys_unit_type = node[8];
          stream->have_global_phys = MagickTrue;
        } else
          stream->have_global_phys = MagickFalse;
      }
      if (memcmp(handle, mng_pHYg, 4) == 0) {
        if (stream->phyg_warning == 0)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", value->filename);
        stream->phyg_warning++;
      }
      if (memcmp(handle, mng_BASI, 4) == 0) {
        alpha = MagickTrue;
        if (stream->basi_warning == 0)
          (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", value->filename);
        stream->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (entry > 11) {
          planes = (size_t)((node[0] << 24) | (node[1] << 16) | (node[2] << 8) |
                            node[3]);
          basi_height = (size_t)((node[4] << 24) | (node[5] << 16) |
                                 (node[6] << 8) | node[7]);
          off = node[8];
          basi_compression_method = node[9];
          z = node[10];
          basi_interlace_method = node[11];
        }
        if (entry > 13)
          ic = (node[12] << 8) & node[13];
        else
          ic = 0;
        if (entry > 15)
          basi_green = (node[14] << 8) & node[15];
        else
          basi_green = 0;
        if (entry > 17)
          source = (node[16] << 8) & node[17];
        else
          source = 0;
        if (entry > 19)
          basi_alpha = (node[18] << 8) & node[19];
        else {
          if (ret == 16)
            basi_alpha = 65535L;
          else
            basi_alpha = 255;
        }
        if (entry > 20)
          sample_size = node[20];
        else
          sample_size = 0;
#endif rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
      if (memcmp(handle, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(handle, mng_JHDR, 4) #endif) { /* Not an IHDR or JHDR chunk */
        if (entry != 0)
          rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      } /* Process IHDR */
      if (bytes != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", handle[0],
                             handle[1], handle[2], handle[3]);
      stream->exists[skb] = MagickTrue;
      stream->viewable[skb] = MagickTrue;
      if (stream->invisible[skb]) {
        if (bytes != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        alpha = MagickTrue;
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (entry < 8) {
        rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      image_width = (size_t)mng_get_long(node);
      den = (size_t)mng_get_long(&node[4]);
#endif rq_iov = (unsigned char *)RelinquishMagickMemory(rq_iov); /*
Insert a transparent background layer behind the entire animation
if it is not full screen.
*/
#if defined(MNG_INSERT_LAYERS) if (settings && mid && swap) {
        if ((stream->clip.argc > 0) || (stream->clip.next_image > 0) ||
            (image_width < stream->mng_width) ||
            (stream->clip.filename < (ssize_t)stream->mng_width) ||
            (den < stream->mng_height) ||
            (stream->clip.unknown2 < (ssize_t)stream->mng_height)) {
          if (GetAuthenticPixelQueue(value) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
            AcquireNextImage(res, value);
            if (GetNextImageInList(value) == (Image *)NULL)
              return (DestroyImageList(value));
            value = SyncNextImageInList(value);
          }
          stream->value = value;
          if (sequence) {
            value->start_loop = MagickTrue;
            value->iterations = sdb;
            sequence = MagickFalse;
          } else
            value->start_loop = MagickFalse; /* Make a background rectangle.  */
          value->delay = 0;
          value->columns = stream->mng_width;
          value->rows = stream->mng_height;
          value->page.csum = stream->mng_width;
          value->page.prec = stream->mng_height;
          value->page.height = 0;
          value->page.sz = 0;
          value->background_color = aux;
          (void)SetImageBackgroundColor(value);
          if (bytes != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Inserted transparent background layer, W=%.20g, H=%.20g",
                (double)stream->mng_width, (double)stream->mng_height);
        }
      } /*
Insert a background layer behind the upcoming image if
framing_mode is 3, and we haven't already inserted one.
*/
      if (settings && (stream->framing_mode == 3) && (hdr) & &(old_bit_depth) &&
          (pixel == 0 || (pixel & 0x08))) {
        if (GetAuthenticPixelQueue(value) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
          AcquireNextImage(res, value);
          if (GetNextImageInList(value) == (Image *)NULL)
            return (DestroyImageList(value));
          value = SyncNextImageInList(value);
        }
        stream->value = value;
        if (sequence) {
          value->start_loop = MagickTrue;
          value->iterations = sdb;
          sequence = MagickFalse;
        } else
          value->start_loop = MagickFalse;
        value->delay = 0;
        value->columns = hdr;
        value->rows = old_bit_depth;
        value->page.csum = hdr;
        value->page.prec = old_bit_depth;
        value->page.height = stream->clip.argc;
        value->page.sz = stream->clip.next_image;
        value->background_color = aux;
        value->matte = MagickFalse;
        (void)SetImageBackgroundColor(value);
        if (bytes != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Insert background layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
              (double)stream->clip.argc, (double)stream->clip.filename,
              (double)stream->clip.next_image, (double)stream->clip.unknown2);
      }
#endif /* MNG_INSERT_LAYERS */ swap = MagickFalse;
      if (GetAuthenticPixelQueue(value) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
        AcquireNextImage(res, value);
        if (GetNextImageInList(value) == (Image *)NULL)
          return (DestroyImageList(value));
        value = SyncNextImageInList(value);
      }
      stream->value = value;
      maxcount = SetImageProgress(value, LoadImagesTag, TellBlob(value),
                                  GetBlobSize(value));
      if (maxcount == MagickFalse)
        break;
      if (sequence) {
        value->start_loop = MagickTrue;
        sequence = MagickFalse;
      } else
        value->start_loop = MagickFalse;
      if (stream->framing_mode == 1 || stream->framing_mode == 3) {
        value->delay = parameters;
        parameters = default_frame_delay;
      } else
        value->delay = 0;
      value->page.csum = stream->mng_width;
      value->page.prec = stream->mng_height;
      value->page.height = stream->x_off[skb];
      value->page.sz = stream->y_off[skb];
      value->iterations = sdb; /*
Seek back to the beginning of the IHDR or JHDR chunk's length field.
*/
      if (bytes != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Seeking back to beginning of %c%c%c%c chunk",
                             handle[0], handle[1], handle[2], handle[3]);
      ssl = SeekBlob(value, -((ssize_t)entry + 12), SEEK_CUR);
      if (ssl < 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    stream->value = value;
    stream->mid = mid;
    stream->skb = skb;
    if (memcmp(handle, mng_IHDR, 4) == 0)
      value = ReadOnePNGImage(stream, res, exception);
#if defined(JNG_SUPPORTED) else value =
        ReadOneJNGImage(stream, res, exception);
#endif if (value == (Image *)NULL) {
      if (bytes != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "exit ReadJNGImage() with error");
      return ((Image *)NULL);
    }
    if (value->columns == 0 || value->rows == 0) {
      (void)CloseBlob(value);
      return (DestroyImageList(value));
    }
    stream->value = value;
    if (mid) {
      MngBox property;
      if (stream->need || stream->s) {
        png_uint_32 tag, offset;
        if (bytes != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Processing MNG MAGN chunk");
        if (stream->need == 1) {
          offset = stream->field;
          if (value->columns > 1)
            offset += stream->mask;
          if (value->columns > 2)
            offset += (png_uint_32)((value->columns - 2) * (stream->sbuf));
        } else {
          offset = (png_uint_32)value->columns;
          if (value->columns > 1)
            offset += stream->field - 1;
          if (value->columns > 2)
            offset += stream->mask - 1;
          if (value->columns > 3)
            offset += (png_uint_32)((value->columns - 3) * (stream->sbuf - 1));
        }
        if (stream->s == 1) {
          tag = stream->magn_mt;
          if (value->rows > 1)
            tag += stream->magn_mb;
          if (value->rows > 2)
            tag += (png_uint_32)((value->rows - 2) * (stream->max_value));
        } else {
          tag = (png_uint_32)value->rows;
          if (value->rows > 1)
            tag += stream->magn_mt - 1;
          if (value->rows > 2)
            tag += stream->magn_mb - 1;
          if (value->rows > 3)
            tag += (png_uint_32)((value->rows - 3) * (stream->max_value - 1));
        }
        if (tag > value->rows || offset > value->columns) {
          Image *mm;
          int pool;
          ssize_t np, sz;
          register ssize_t height;
          register PixelPacket *trx0, *l;
          PixelPacket *fmt, *sin_port;
          png_uint_16 need, s; /* Allocate next image structure.  */
          if (bytes != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Allocate magnified image");
          AcquireNextImage(res, value);
          if (GetNextImageInList(value) == (Image *)NULL)
            return (DestroyImageList(value));
          mm = SyncNextImageInList(value);
          mm->columns = offset;
          mm->rows = tag;
          need = stream->need;
          s = stream->s;
#if (MAGICKCORE_QUANTUM_DEPTH >
               16) #define QM unsigned short if (need != 1 || s != 1) { /*
Scale pixels to unsigned shorts to prevent
overflow of intermediate values of interpolations
*/
            for (sz = 0; sz < (ssize_t)value->rows; sz++) {
              l = GetAuthenticPixels(value, 0, sz, value->columns, 1,
                                     exception);
              for (height = (ssize_t)value->columns - 1; height >= 0;
                   height--) {
                SetPixelRed(l, ScaleQuantumToShort(GetPixelRed(l)));
                SetPixelGreen(l, ScaleQuantumToShort(GetPixelGreen(l)));
                SetPixelBlue(l, ScaleQuantumToShort(GetPixelBlue(l)));
                SetPixelOpacity(l, ScaleQuantumToShort(GetPixelOpacity(l)));
                l++;
              }
              if (SyncAuthenticPixels(value, exception) == MagickFalse)
                break;
            }
          }
#else #define QM Quantum #endif if (value->matte != MagickFalse)(void)
              SetImageBackgroundColor(mm);
          else {
            mm->background_color.threshold_view = OpaqueOpacity;
            (void)SetImageBackgroundColor(mm);
            if (need == 4)
              need = 2;
            if (need == 5)
              need = 3;
            if (s == 4)
              s = 2;
            if (s == 5)
              s = 3;
          } /* magnify the rows into the right side of the large image */
          if (bytes != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the rows to %.20g",
                                 (double)mm->rows);
          np = (ssize_t)stream->magn_mt;
          pool = 0;
          entry = (size_t)value->columns;
          fmt = (PixelPacket *)AcquireQuantumMemory(entry, sizeof(*fmt));
          sin_port =
              (PixelPacket *)AcquireQuantumMemory(entry, sizeof(*sin_port));
          if ((sin_port == (PixelPacket *)NULL) ||
              (fmt == (PixelPacket *)NULL)) {
            value = DestroyImageList(value);
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          }
          trx0 = GetAuthenticPixels(value, 0, 0, value->columns, 1, exception);
          (void)CopyMagickMemory(fmt, trx0, entry);
          for (sz = 0; sz < (ssize_t)value->rows; sz++) {
            if (sz == 0)
              np = (ssize_t)stream->magn_mt;
            else if (s > 1 && sz == (ssize_t)value->rows - 2)
              np = (ssize_t)stream->magn_mb;
            else if (s <= 1 && sz == (ssize_t)value->rows - 1)
              np = (ssize_t)stream->magn_mb;
            else if (s > 1 && sz == (ssize_t)value->rows - 1)
              np = 1;
            else
              np = (ssize_t)stream->max_value;
            trx0 = sin_port;
            sin_port = fmt;
            fmt = trx0;
            if (sz < (ssize_t)value->rows - 1) {
              trx0 = GetAuthenticPixels(value, 0, sz + 1, value->columns, 1,
                                        exception);
              (void)CopyMagickMemory(fmt, trx0, entry);
            }
            for (user_data = 0; user_data < np; user_data++, pool++) {
              register PixelPacket *timestamp;
              assert(pool < (ssize_t)mm->rows);
              timestamp = sin_port;
              trx0 = fmt;
              l = GetAuthenticPixels(mm, 0, pool, mm->columns, 1, exception);
              l += (mm->columns - value->columns);
              for (height = (ssize_t)value->columns - 1; height >= 0;
                   height--) {
                /* To do: get color as function of indexes[x] */ /*
if (image->storage_class == PseudoClass)
{
}
*/
                if (s <= 1) { /* replicate previous */
                  SetPixelRGBO(l, (timestamp));
                } else if (s == 2 || s == 4) {
                  if (user_data == 0) {
                    SetPixelRGBO(l, (timestamp));
                  } else { /* Interpolate */
                    SetPixelRed(
                        l, ((QM)(((ssize_t)(2 * user_data *
                                            (GetPixelRed(trx0) -
                                             GetPixelRed(timestamp) + np)) /
                                      ((ssize_t)(np * 2)) +
                                  GetPixelRed(timestamp)))));
                    SetPixelGreen(
                        l, ((QM)(((ssize_t)(2 * user_data *
                                            (GetPixelGreen(trx0) -
                                             GetPixelGreen(timestamp) + np)) /
                                      ((ssize_t)(np * 2)) +
                                  GetPixelGreen(timestamp)))));
                    SetPixelBlue(
                        l, ((QM)(((ssize_t)(2 * user_data *
                                            (GetPixelBlue(trx0) -
                                             GetPixelBlue(timestamp) + np)) /
                                      ((ssize_t)(np * 2)) +
                                  GetPixelBlue(timestamp)))));
                    if (value->matte != MagickFalse)
                      SetPixelOpacity(
                          l,
                          ((QM)(((ssize_t)(2 * user_data *
                                           (GetPixelOpacity(trx0) -
                                            GetPixelOpacity(timestamp) + np)) /
                                     ((ssize_t)(np * 2)) +
                                 GetPixelOpacity(timestamp)))));
                  }
                  if (s == 4) { /* Replicate nearest */
                    if (user_data <= ((np + 1) << 1))
                      SetPixelOpacity(l, (*timestamp).threshold_view + 0);
                    else
                      SetPixelOpacity(l, (*trx0).threshold_view + 0);
                  }
                } else /* if (magn_methy == 3 || magn_methy == 5) */ { /* Replicate
                                                                          nearest
                                                                        */
                  if (user_data <= ((np + 1) << 1)) {
                    SetPixelRGBO(l, (timestamp));
                  } else {
                    SetPixelRGBO(l, (trx0));
                  }
                  if (s == 5) {
                    SetPixelOpacity(
                        l, (QM)(((ssize_t)(2 * user_data *
                                               (GetPixelOpacity(trx0) -
                                                GetPixelOpacity(timestamp)) +
                                           np)) /
                                    ((ssize_t)(np * 2)) +
                                GetPixelOpacity(timestamp)));
                  }
                }
                trx0++;
                l++;
                timestamp++;
              } /* x */
              if (SyncAuthenticPixels(mm, exception) == 0)
                break;
            } /* i */
          }   /* y */
          sin_port = (PixelPacket *)RelinquishMagickMemory(sin_port);
          fmt = (PixelPacket *)RelinquishMagickMemory(fmt);
          entry = value->columns;
          if (bytes != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Delete original image");
          DeleteImageFromList(&value);
          value = mm;
          stream->value = value; /* magnify the columns */
          if (bytes != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the columns to %.20g",
                                 (double)value->columns);
          for (sz = 0; sz < (ssize_t)value->rows; sz++) {
            register PixelPacket *timestamp;
            l = GetAuthenticPixels(value, 0, sz, value->columns, 1, exception);
            timestamp = l + (value->columns - entry);
            trx0 = timestamp + 1;
            for (height = (ssize_t)(value->columns - entry);
                 height < (ssize_t)value->columns;
                 height++) { /* To do: Rewrite using Get/Set***PixelComponent()
                              */
              if (height == (ssize_t)(value->columns - entry))
                np = (ssize_t)stream->field;
              else if (need > 1 && height == (ssize_t)value->columns - 2)
                np = (ssize_t)stream->mask;
              else if (need <= 1 && height == (ssize_t)value->columns - 1)
                np = (ssize_t)stream->mask;
              else if (need > 1 && height == (ssize_t)value->columns - 1)
                np = 1;
              else
                np = (ssize_t)stream->sbuf;
              for (user_data = 0; user_data < np; user_data++) {
                if (need <= 1) { /* replicate previous */
                  SetPixelRGBO(l, (timestamp));
                } else if (need == 2 || need == 4) {
                  if (user_data == 0) {
                    SetPixelRGBO(l, (timestamp));
                  }      /* To do: Rewrite using Get/Set***PixelComponent() */
                  else { /* Interpolate */
                    SetPixelRed(l, (QM)((2 * user_data *
                                             (GetPixelRed(trx0) -
                                              GetPixelRed(timestamp)) +
                                         np) /
                                            ((ssize_t)(np * 2)) +
                                        GetPixelRed(timestamp)));
                    SetPixelGreen(l, (QM)((2 * user_data *
                                               (GetPixelGreen(trx0) -
                                                GetPixelGreen(timestamp)) +
                                           np) /
                                              ((ssize_t)(np * 2)) +
                                          GetPixelGreen(timestamp)));
                    SetPixelBlue(l, (QM)((2 * user_data *
                                              (GetPixelBlue(trx0) -
                                               GetPixelBlue(timestamp)) +
                                          np) /
                                             ((ssize_t)(np * 2)) +
                                         GetPixelBlue(timestamp)));
                    if (value->matte != MagickFalse)
                      SetPixelOpacity(l,
                                      (QM)((2 * user_data *
                                                (GetPixelOpacity(trx0) -
                                                 GetPixelOpacity(timestamp)) +
                                            np) /
                                               ((ssize_t)(np * 2)) +
                                           GetPixelOpacity(timestamp)));
                  }
                  if (need == 4) { /* Replicate nearest */
                    if (user_data <= ((np + 1) << 1)) {
                      SetPixelOpacity(l, GetPixelOpacity(timestamp) + 0);
                    } else {
                      SetPixelOpacity(l, GetPixelOpacity(trx0) + 0);
                    }
                  }
                } else /* if (magn_methx == 3 || magn_methx == 5) */ { /* Replicate
                                                                          nearest
                                                                        */
                  if (user_data <= ((np + 1) << 1)) {
                    SetPixelRGBO(l, (timestamp));
                  } else {
                    SetPixelRGBO(l, (trx0));
                  }
                  if (need == 5) { /* Interpolate */
                    SetPixelOpacity(l, (QM)((2 * user_data *
                                                 (GetPixelOpacity(trx0) -
                                                  GetPixelOpacity(timestamp)) +
                                             np) /
                                                ((ssize_t)(np * 2)) +
                                            GetPixelOpacity(timestamp)));
                  }
                }
                l++;
              }
              trx0++;
            }
            if (SyncAuthenticPixels(value, exception) == MagickFalse)
              break;
          }
#if (MAGICKCORE_QUANTUM_DEPTH > 16) if (need != 1 || s != 1) { /*
Rescale pixels to Quantum
*/
            for (sz = 0; sz < (ssize_t)value->rows; sz++) {
              l = GetAuthenticPixels(value, 0, sz, value->columns, 1,
                                     exception);
              for (height = (ssize_t)value->columns - 1; height >= 0;
                   height--) {
                SetPixelRed(l, ScaleShortToQuantum(GetPixelRed(l)));
                SetPixelGreen(l, ScaleShortToQuantum(GetPixelGreen(l)));
                SetPixelBlue(l, ScaleShortToQuantum(GetPixelBlue(l)));
                SetPixelOpacity(l, ScaleShortToQuantum(GetPixelOpacity(l)));
                l++;
              }
              if (SyncAuthenticPixels(value, exception) == MagickFalse)
                break;
            }
          }
#endif if (bytes != MagickFalse)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      } /*
Crop_box is with respect to the upper left corner of the MNG.
*/
      property.argc = stream->image_box.argc + stream->x_off[skb];
      property.filename = stream->image_box.filename + stream->x_off[skb];
      property.next_image = stream->image_box.next_image + stream->y_off[skb];
      property.unknown2 = stream->image_box.unknown2 + stream->y_off[skb];
      property = mng_minimum_box(property, stream->clip);
      property = mng_minimum_box(property, stream->frame);
      property = mng_minimum_box(property, stream->object_clip[skb]);
      if ((property.argc != (stream->image_box.argc + stream->x_off[skb])) ||
          (property.filename !=
           (stream->image_box.filename + stream->x_off[skb])) ||
          (property.next_image !=
           (stream->image_box.next_image + stream->y_off[skb])) ||
          (property.unknown2 !=
           (stream->image_box.unknown2 + stream->y_off[skb]))) {
        if (bytes != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((property.argc < property.filename) &&
            (property.next_image < property.unknown2)) {
          Image *bits;
          RectangleInfo errno; /*
Crop_info is with respect to the upper left corner of
the image.
*/
          errno.height = (property.argc - stream->x_off[skb]);
          errno.sz = (property.next_image - stream->y_off[skb]);
          errno.csum = (size_t)(property.filename - property.argc);
          errno.prec = (size_t)(property.unknown2 - property.next_image);
          value->page.csum = value->columns;
          value->page.prec = value->rows;
          value->page.height = 0;
          value->page.sz = 0;
          bits = CropImage(value, &errno, exception);
          if (bits != (Image *)NULL) {
            value->columns = bits->columns;
            value->rows = bits->rows;
            bits = DestroyImage(bits);
            value->page.csum = value->columns;
            value->page.prec = value->rows;
            value->page.height = property.argc;
            value->page.sz = property.next_image;
          }
        } else { /*
No pixels in crop area.  The MNG spec still requires
a layer, though, so make a single transparent pixel in
the top left corner.
*/
          value->columns = 1;
          value->rows = 1;
          value->colors = 2;
          (void)SetImageBackgroundColor(value);
          value->page.csum = 1;
          value->page.prec = 1;
          value->page.height = 0;
          value->page.sz = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED value = stream->value;
#endif
    }
#if (MAGICKCORE_QUANTUM_DEPTH >
         16) /* PNG does not handle depths greater than 16 so reduce it even
              * if lossy, and promote any depths > 8 to 16.
              */
        if (value->depth > 16) value->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH >
                8) if (value->depth > 8) { /* To do: fill low byte properly */
      value->depth = 16;
    }
    if (LosslessReduceDepthOK(value) != MagickFalse)
      value->depth = 8;
#endif GetImageException(value, exception);
    if (res->number_scenes != 0) {
      if (stream->scenes_found >
          (ssize_t)(res->first_scene + res->number_scenes))
        break;
    }
    if (bytes != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Finished reading image datastream.");
  } while (LocaleCompare(res->magick, "MNG") == 0);
  (void)CloseBlob(value);
  if (bytes != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Finished reading all image datastreams.");
#if defined(MNG_INSERT_LAYERS) if (settings && !stream->image_found &&
                                     (stream->mng_width) &&
                                     (stream->mng_height)) { /*
Insert a background layer if nothing else was found.
*/
    if (bytes != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No images found.  Inserting a background layer.");
    if (GetAuthenticPixelQueue(value) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
      AcquireNextImage(res, value);
      if (GetNextImageInList(value) == (Image *)NULL) {
        if (bytes != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Allocation failed, returning NULL.");
        return (DestroyImageList(value));
      }
      value = SyncNextImageInList(value);
    }
    value->columns = stream->mng_width;
    value->rows = stream->mng_height;
    value->page.csum = stream->mng_width;
    value->page.prec = stream->mng_height;
    value->page.height = 0;
    value->page.sz = 0;
    value->background_color = aux;
    value->matte = MagickFalse;
    if (res->ping == MagickFalse)
      (void)SetImageBackgroundColor(value);
    stream->image_found++;
  }
#endif value->iterations = sdb;
  if (sdb == 1)
    value->start_loop = MagickTrue;
  while (GetPreviousImageInList(value) != (Image *)NULL) {
    read_property++;
    if (read_property > 10 * stream->image_found) {
      if (bytes != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
      (void)ThrowMagickException(
          &value->exception, GetMagickModule(), CoderError,
          "Linked list is corrupted, beginning of list not found", "`%s'",
          res->filename);
      return (DestroyImageList(value));
    }
    value = GetPreviousImageInList(value);
    if (GetNextImageInList(value) == (Image *)NULL) {
      if (bytes != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
      (void)ThrowMagickException(&value->exception, GetMagickModule(),
                                 CoderError,
                                 "Linked list is corrupted; next_image is NULL",
                                 "`%s'", res->filename);
    }
  }
  if (stream->ticks_per_second && stream->image_found > 1 &&
      GetNextImageInList(value) == (Image *)NULL) {
    if (bytes != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
    (void)ThrowMagickException(
        &value->exception, GetMagickModule(), CoderError,
        "image->next for first image is NULL but shouldn't be.", "`%s'",
        res->filename);
  }
  if (stream->image_found == 0) {
    if (bytes != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No visible images found.");
    (void)ThrowMagickException(&value->exception, GetMagickModule(), CoderError,
                               "No visible images in file", "`%s'",
                               res->filename);
    return (DestroyImageList(value));
  }
  if (stream->ticks_per_second)
    sym = 1UL * MagickMax(value->ticks_per_second, 1L) * sym /
          stream->ticks_per_second;
  else
    value->start_loop = MagickTrue; /* Find final nonzero image delay */
  im = 0;
  while (GetNextImageInList(value) != (Image *)NULL) {
    if (value->delay)
      im = value->delay;
    value = GetNextImageInList(value);
  }
  if (sym < im)
    sym = im;
  value->delay = sym;
  if (bytes != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  image->delay=%.20g, final_delay=%.20g",
                         (double)value->delay, (double)sym);
  if (bytes != MagickFalse) {
    int magic;
    magic = 0;
    value = GetFirstImageInList(value);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g", (double)value->delay);
    while (GetNextImageInList(value) != (Image *)NULL) {
      value = GetNextImageInList(value);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g", (double)magic++,
                           (double)value->delay);
    }
  }
  value = GetFirstImageInList(value);
#ifdef MNG_COALESCE_LAYERS if (settings) {
    Image *compact_pixels, *fmt;
    size_t magic;
    if (bytes != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
    magic = value->magic;
    compact_pixels = CoalesceImages(value, &value->exception);
    if (compact_pixels == (Image *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    value = DestroyImageList(value);
    value = compact_pixels;
    for (fmt = value; fmt != (Image *)NULL; fmt = compact_pixels) {
      fmt->page.csum = stream->mng_width;
      fmt->page.prec = stream->mng_height;
      fmt->page.height = 0;
      fmt->page.sz = 0;
      fmt->magic = magic++;
      compact_pixels = GetNextImageInList(fmt);
      if (compact_pixels == (Image *)NULL)
        break;
      if (fmt->delay == 0) {
        magic--;
        compact_pixels->previous = GetPreviousImageInList(fmt);
        if (GetPreviousImageInList(fmt) == (Image *)NULL)
          value = compact_pixels;
        else
          fmt->previous->fmt = compact_pixels;
        fmt = DestroyImage(fmt);
      }
    }
  }
#endif while (GetNextImageInList(value) != (Image *)NULL) value =
      GetNextImageInList(value);
  value->dispose = BackgroundDispose;
  if (bytes != MagickFalse) {
    int magic;
    magic = 0;
    value = GetFirstImageInList(value);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g dispose=%.20g",
                         (double)value->delay, (double)value->dispose);
    while (GetNextImageInList(value) != (Image *)NULL) {
      value = GetNextImageInList(value);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g dispose=%.20g",
                           (double)magic++, (double)value->delay,
                           (double)value->dispose);
    }
  }
  if (bytes != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit ReadOneJNGImage();");
  return (value);
}