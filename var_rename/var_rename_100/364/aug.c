static Image *ReadOneMNGImage(MngInfo *header, const ImageInfo *read_property,
                              ExceptionInfo *exception) {
  char page_geometry[MaxTextExtent];
  Image *line;
  MagickBooleanType white_point;
  volatile int offset, pdev, y1, user;
  volatile ssize_t priv = 0;
  MagickBooleanType pixel_value;
  MagickOffsetType key;
  MngBox aux, filename, group;
#if defined(MNG_INSERT_LAYERS) PixelPacket z;
#endif register unsigned char *args;
  register ssize_t last;
  size_t input;
  ssize_t ptr;
  volatile short x1;
#if defined(MNG_INSERT_LAYERS) unsigned int mandatory_back = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS
      mng_background_object = 0,
      #endif sin_family = 0; /* 0: PNG or JNG; 1: MNG; 2: MNG-LC; 3: MNG-VLC */
  size_t default_frame_timeout, bp,
      #if defined (MNG_INSERT_LAYERS) image_height, image2,
      #endif col; /* These delays are all measured in image ticks_per_second,
                   * not in MNG ticks_per_second
                   */
  volatile size_t d, desc, repeat, ops,
      #if defined (MNG_INSERT_LAYERS) data_size,
      #endif compact_pixels = 1, iov_len = 0, tlen = 0, mr = 0;
  group.ic = 0;
  group.chunk = 0;
  group.image_info = 0;
  group.order = 0;
  aux.ic = 0;
  aux.chunk = 0;
  aux.image_info = 0;
  aux.order = 0;
  white_point = LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Enter ReadOneMNGImage()");
  line = header->line;
  if (LocaleCompare(read_property->magick, "MNG") == 0) {
    char magic_number[MaxTextExtent]; /* Verify MNG signature.  */
    input = (size_t)ReadBlob(line, 8, (unsigned char *)magic_number);
    if (memcmp(magic_number, "\212MNG\r\n\032\n", 8) != 0)
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* Initialize some nonzero members of the
                                     MngInfo structure.  */
    for (last = 0; last < MNG_MAX_OBJECTS; last++) {
      header->object_clip[last].order = (ssize_t)PNG_UINT_31_MAX;
      header->object_clip[last].chunk = (ssize_t)PNG_UINT_31_MAX;
    }
    header->exists[0] = MagickTrue;
  }
  x1 = (-1);
  offset = MagickTrue;
  sin_family = 0;
#if defined(MNG_INSERT_LAYERS) data_size =
      MagickFalse; /* should be False when converting or mogrifying */
#endif d = 0;
  default_frame_timeout = 0;
  ops = 0;
  desc = 1;
  header->ticks_per_second = 1UL * line->ticks_per_second;
  pdev = 0;
  user = MagickFalse;
  y1 = MagickFalse;
  header->framing_mode = 1;
#if defined(MNG_INSERT_LAYERS) mandatory_back = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) z = line->background_color;
#endif aux = header->frame;
  group = header->frame;
  do {
    char type[MaxTextExtent];
    if (LocaleCompare(read_property->magick, "MNG") == 0) {
      unsigned char *resp_buftype; /*
Read a new chunk.
*/
      type[0] = '\0';
      (void)ConcatenateMagickString(type, "errr", MaxTextExtent);
      col = ReadBlobMSBLong(line);
      input = (size_t)ReadBlob(line, 4, (unsigned char *)type);
      if (white_point != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             type[0], type[1], type[2], type[3], (double)col);
      if (col > PNG_UINT_31_MAX) {
        pixel_value = MagickFalse;
        break;
      }
      if (input == 0)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      args = NULL;
      resp_buftype = (unsigned char *)NULL;
      if (col != 0) {
        resp_buftype = (unsigned char *)AcquireQuantumMemory(
            col + MagickPathExtent, sizeof(*resp_buftype));
        if (resp_buftype == (unsigned char *)NULL)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (last = 0; last < (ssize_t)col; last++) {
          int s_addr;
          s_addr = ReadBlobByte(line);
          if (s_addr == EOF)
            break;
          resp_buftype[last] = (unsigned char)s_addr;
        }
        args = resp_buftype;
      }
      (void)ReadBlobMSBLong(line); /* read crc word */
#if !defined(JNG_SUPPORTED) if (memcmp(type, mng_JHDR, 4) == 0) {
        user = MagickTrue;
        if (header->jhdr_warning == 0)
          (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", line->filename);
        header->jhdr_warning++;
      }
#endif if (memcmp(type, mng_DHDR, 4) == 0) {
        user = MagickTrue;
        if (header->dhdr_warning == 0)
          (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     line->filename);
        header->dhdr_warning++;
      }
      if (memcmp(type, mng_MEND, 4) == 0)
        break;
      if (user) {
        if (memcmp(type, mng_IEND, 4) == 0)
          user = MagickFalse;
        if (col != 0)
          resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        if (white_point != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (memcmp(type, mng_MHDR, 4) == 0) {
        if (col != 28) {
          resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
          ThrowReaderException(CorruptImageError, "CorruptImage");
        }
        header->mng_width = (size_t)((args[0] << 24) | (args[1] << 16) |
                                     (args[2] << 8) | args[3]);
        header->mng_height = (size_t)((args[4] << 24) | (args[5] << 16) |
                                      (args[6] << 8) | args[7]);
        if (white_point != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG width: %.20g", (double)header->mng_width);
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG height: %.20g",
                               (double)header->mng_height);
        }
        args += 8;
        header->ticks_per_second = (size_t)mng_get_long(args);
        if (header->ticks_per_second == 0)
          d = 0;
        else
          d = 1UL * line->ticks_per_second / header->ticks_per_second;
        ops = d;
        iov_len = 0; /* Skip nominal layer count, frame count, and play time */
        args += 16;
        iov_len = (size_t)mng_get_long(args);
        sin_family = 1; /* Full MNG */
        if ((iov_len != 0) && ((iov_len | 11) == 11))
          sin_family = 2; /* LC */
        if ((iov_len != 0) && ((iov_len | 9) == 9))
          sin_family = 3; /* VLC */
#if defined(MNG_INSERT_LAYERS) if (sin_family != 3) data_size =
            MagickTrue;
#endif if (GetAuthenticPixelQueue(line) !=
                   (PixelPacket *)NULL) { /* Allocate next image structure.  */
          AcquireNextImage(read_property, line);
          if (GetNextImageInList(line) == (Image *)NULL)
            return (DestroyImageList(line));
          line = SyncNextImageInList(line);
          header->line = line;
        }
        if ((header->mng_width > 65535L) || (header->mng_height > 65535L)) {
          resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(page_geometry, MaxTextExtent,
                                 "%.20gx%.20g+0+0", (double)header->mng_width,
                                 (double)header->mng_height);
        header->frame.image_info = 0;
        header->frame.order = (ssize_t)header->mng_width;
        header->frame.ic = 0;
        header->frame.chunk = (ssize_t)header->mng_height;
        header->clip = aux = group = header->frame;
        for (last = 0; last < MNG_MAX_OBJECTS; last++)
          header->object_clip[last] = header->frame;
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_TERM, 4) == 0) {
        int sz = 0;
        if (col != 0)
          sz = args[0];
        if (sz == 3 && col > 8) {
          desc = (png_uint_32)mng_get_long(&args[2]);
          compact_pixels = (png_uint_32)mng_get_long(&args[6]);
          if (compact_pixels == PNG_UINT_31_MAX)
            compact_pixels = 0;
          line->iterations = compact_pixels;
          y1 = MagickTrue;
        }
        if (white_point != MagickFalse) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", sz,
              (double)desc, (double)line->iterations);
        }
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_DEFI, 4) == 0) {
        if (sin_family == 3)
          (void)ThrowMagickException(
              &line->exception, GetMagickModule(), CoderError,
              "DEFI chunk found in MNG-VLC datastream", "`%s'", line->filename);
        if (col > 1) {
          pdev = (args[0] << 8) | args[1];
          if (sin_family == 2 && pdev != 0)
            (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", line->filename);
          if (pdev > MNG_MAX_OBJECTS) { /*
Instead of using a warning we should allocate a larger
MngInfo structure and continue.
*/
            (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", line->filename);
            pdev = MNG_MAX_OBJECTS;
          }
          if (header->exists[pdev])
            if (header->frozen[pdev]) {
              resp_buftype =
                  (unsigned char *)RelinquishMagickMemory(resp_buftype);
              (void)ThrowMagickException(
                  &line->exception, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  line->filename);
              continue;
            }
          header->exists[pdev] = MagickTrue;
          if (col > 2)
            header->invisible[pdev] = args[2]; /*
Extract object offset info.
*/
          if (col > 11) {
            header->x_off[pdev] = (ssize_t)((args[4] << 24) | (args[5] << 16) |
                                            (args[6] << 8) | args[7]);
            header->y_off[pdev] = (ssize_t)((args[8] << 24) | (args[9] << 16) |
                                            (args[10] << 8) | args[11]);
            if (white_point != MagickFalse) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  x_off[%d]: %.20g,  y_off[%d]: %.20g",
                                   pdev, (double)header->x_off[pdev], pdev,
                                   (double)header->y_off[pdev]);
            }
          } /*
Extract object clipping info.
*/
          if (col > 27)
            header->object_clip[pdev] =
                mng_read_box(header->frame, 0, &args[12]);
        }
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_bKGD, 4) == 0) {
        header->have_global_bkgd = MagickFalse;
        if (col > 5) {
          header->mng_global_bkgd.cur =
              ScaleShortToQuantum((unsigned short)((args[0] << 8) | args[1]));
          header->mng_global_bkgd.green =
              ScaleShortToQuantum((unsigned short)((args[2] << 8) | args[3]));
          header->mng_global_bkgd.exception =
              ScaleShortToQuantum((unsigned short)((args[4] << 8) | args[5]));
          header->have_global_bkgd = MagickTrue;
        }
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_BACK, 4) == 0) {
#if defined(MNG_INSERT_LAYERS) if (col > 6) mandatory_back = args[6];
        else mandatory_back = 0;
        if (mandatory_back && col > 5) {
          z.cur =
              ScaleShortToQuantum((unsigned short)((args[0] << 8) | args[1]));
          z.green =
              ScaleShortToQuantum((unsigned short)((args[2] << 8) | args[3]));
          z.exception =
              ScaleShortToQuantum((unsigned short)((args[4] << 8) | args[5]));
          z.opacity = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (col > 8) mng_background_object =
            (args[7] << 8) | args[8];
#endif #endif resp_buftype =
            (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_PLTE, 4) == 0) { /* Read global PLTE.  */
        if (col && (col < 769)) {
          if (header->global_plte == (png_colorp)NULL)
            header->global_plte = (png_colorp)AcquireQuantumMemory(
                256, sizeof(*header->global_plte));
          for (last = 0; last < (ssize_t)(col / 3); last++) {
            header->global_plte[last].cur = args[3 * last];
            header->global_plte[last].green = args[3 * last + 1];
            header->global_plte[last].exception = args[3 * last + 2];
          }
          header->results = (unsigned int)(col / 3);
        }
#ifdef MNG_LOOSE for (; last < 256; last++) {
          header->global_plte[last].cur = last;
          header->global_plte[last].green = last;
          header->global_plte[last].exception = last;
        }
        if (col != 0)
          header->results = 256;
#endif else header - > results = 0;
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_tRNS, 4) == 0) { /* read global tRNS */
        if (col > 0 && col < 257)
          for (last = 0; last < (ssize_t)col; last++)
            header->global_trns[last] = args[last];
#ifdef MNG_LOOSE for (; last < 256; last++) header->global_trns[last] =
                                                                            255;
#endif header->global_trns_length = (unsigned int)col;
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_gAMA, 4) == 0) {
        if (col == 4) {
          ssize_t sdb;
          sdb = mng_get_long(args);
          header->global_gamma = ((float)sdb) * 0.00001;
          header->have_global_gama = MagickTrue;
        } else
          header->have_global_gama = MagickFalse;
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_cHRM, 4) == 0) { /* Read global cHRM */
        if (col == 32) {
          header->global_chrm.white_point.__user = 0.00001 * mng_get_long(args);
          header->global_chrm.white_point.pirlvl =
              0.00001 * mng_get_long(&args[4]);
          header->global_chrm.red_primary.__user =
              0.00001 * mng_get_long(&args[8]);
          header->global_chrm.red_primary.pirlvl =
              0.00001 * mng_get_long(&args[12]);
          header->global_chrm.green_primary.__user =
              0.00001 * mng_get_long(&args[16]);
          header->global_chrm.green_primary.pirlvl =
              0.00001 * mng_get_long(&args[20]);
          header->global_chrm.blue_primary.__user =
              0.00001 * mng_get_long(&args[24]);
          header->global_chrm.blue_primary.pirlvl =
              0.00001 * mng_get_long(&args[28]);
          header->have_global_chrm = MagickTrue;
        } else
          header->have_global_chrm = MagickFalse;
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_sRGB, 4) == 0) { /*
Read global sRGB.
*/
        if (col != 0) {
          header->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(args[0]);
          header->have_global_srgb = MagickTrue;
        } else
          header->have_global_srgb = MagickFalse;
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_iCCP, 4) == 0) { /* To do: */ /*
Read global iCCP.
*/
        if (col != 0)
          resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_FRAM, 4) == 0) {
        if (sin_family == 3)
          (void)ThrowMagickException(
              &line->exception, GetMagickModule(), CoderError,
              "FRAM chunk found in MNG-VLC datastream", "`%s'", line->filename);
        if ((header->framing_mode == 2) || (header->framing_mode == 4))
          line->delay = ops;
        ops = d;
        bp = default_frame_timeout;
        filename = aux;
        if (col > 0)
          if (args[0])
            header->framing_mode = args[0];
        if (white_point != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", header->framing_mode);
        if (col > 6) { /* Note the delay and frame clipping boundaries.  */
          args++;      /* framing mode */
          while (*args && ((args - resp_buftype) < (ssize_t)col))
            args++; /* frame name */
          args++;   /* frame name terminator */
          if ((args - resp_buftype) < (ssize_t)(col - 4)) {
            int bin, vda_next, traits;
            bin = (*args++);
            vda_next = (*args++);
            traits = (*args++);
            args++; /* change_sync */
            if (bin && (args - resp_buftype) < (ssize_t)(col - 4)) {
              ops = 1UL * line->ticks_per_second * mng_get_long(args);
              if (header->ticks_per_second != 0)
                ops /= header->ticks_per_second;
              else
                ops = PNG_UINT_31_MAX;
              if (bin == 2)
                d = ops;
              args += 4;
              if (white_point != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g", (double)ops);
            }
            if (vda_next && (args - resp_buftype) < (ssize_t)(col - 4)) {
              bp = 1UL * line->ticks_per_second * mng_get_long(args);
              if (header->ticks_per_second != 0)
                bp /= header->ticks_per_second;
              else
                bp = PNG_UINT_31_MAX;
              if (vda_next == 2)
                default_frame_timeout = bp;
              args += 4;
              if (white_point != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g", (double)bp);
            }
            if (traits && (args - resp_buftype) < (ssize_t)(col - 17)) {
              filename = mng_read_box(group, (char)args[0], &args[1]);
              args += 17;
              group = filename;
              if (white_point != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)filename.image_info, (double)filename.order,
                    (double)filename.ic, (double)filename.chunk);
              if (traits == 2)
                aux = filename;
            }
          }
        }
        header->clip = filename;
        header->clip = mng_minimum_box(filename, header->frame);
        mr = (size_t)(header->clip.order - header->clip.image_info);
        tlen = (size_t)(header->clip.chunk - header->clip.ic); /*
Insert a background layer behind the frame if framing_mode is 4.
*/
#if defined(MNG_INSERT_LAYERS) if (white_point != MagickFalse)(void)
            LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   subframe_width=%.20g, subframe_height=%.20g",
                           (double)mr, (double)tlen);
        if (data_size && (header->framing_mode == 4) &&
            (mr) & &(tlen)) { /* Allocate next image structure.  */
          if (GetAuthenticPixelQueue(line) != (PixelPacket *)NULL) {
            AcquireNextImage(read_property, line);
            if (GetNextImageInList(line) == (Image *)NULL)
              return (DestroyImageList(line));
            line = SyncNextImageInList(line);
          }
          header->line = line;
          if (y1) {
            line->start_loop = MagickTrue;
            line->iterations = compact_pixels;
            y1 = MagickFalse;
          } else
            line->start_loop = MagickFalse;
          line->columns = mr;
          line->rows = tlen;
          line->page.quantum = mr;
          line->page.type = tlen;
          line->page.__user = header->clip.image_info;
          line->page.pirlvl = header->clip.ic;
          line->background_color = z;
          line->matte = MagickFalse;
          line->delay = 0;
          (void)SetImageBackgroundColor(line);
          if (white_point != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)header->clip.image_info, (double)header->clip.order,
                (double)header->clip.ic, (double)header->clip.chunk);
        }
#endif resp_buftype =
            (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_CLIP, 4) == 0) {
        unsigned int im, offs; /*
Read CLIP.
*/
        if (col > 3) {
          im = (args[0] << 8) | args[1];
          offs = (args[2] << 8) | args[3];
          args += 4;
          for (last = (int)im; last <= (int)offs; last++) {
            if (header->exists[last] && !header->frozen[last]) {
              MngBox box;
              box = header->object_clip[last];
              if ((args - resp_buftype) < (ssize_t)(col - 17))
                header->object_clip[last] =
                    mng_read_box(box, (char)args[0], &args[1]);
            }
          }
        }
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_SAVE, 4) == 0) {
        for (last = 1; last < MNG_MAX_OBJECTS; last++)
          if (header->exists[last]) {
            header->frozen[last] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if (header->ob[last] != (MngBuffer *)NULL)
                header->ob[last]->frozen = MagickTrue;
#endif
          }
        if (col != 0)
          resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if ((memcmp(type, mng_DISC, 4) == 0) ||
          (memcmp(type, mng_SEEK, 4) == 0)) { /* Read DISC or SEEK.  */
        if ((col == 0) || !memcmp(type, mng_SEEK, 4)) {
          for (last = 1; last < MNG_MAX_OBJECTS; last++)
            MngInfoDiscardObject(header, last);
        } else {
          register ssize_t uc;
          for (uc = 1; uc < (ssize_t)col; uc += 2) {
            last = args[uc - 1] << 8 | args[uc];
            MngInfoDiscardObject(header, last);
          }
        }
        if (col != 0)
          resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_MOVE, 4) == 0) {
        size_t im, offs; /* read MOVE */
        if (col > 3) {
          im = (args[0] << 8) | args[1];
          offs = (args[2] << 8) | args[3];
          args += 4;
          for (last = (ssize_t)im; last <= (ssize_t)offs; last++) {
            if (header->exists[last] && !header->frozen[last] &&
                (args - resp_buftype) < (ssize_t)(col - 8)) {
              MngPair new_pair;
              MngPair threshold_view;
              threshold_view.pair = header->x_off[last];
              threshold_view.metadata = header->y_off[last];
              new_pair = mng_read_pair(threshold_view, (int)args[0], &args[1]);
              header->x_off[last] = new_pair.pair;
              header->y_off[last] = new_pair.metadata;
            }
          }
        }
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_LOOP, 4) == 0) {
        ssize_t len = 1;
        if (col > 4) {
          ptr = resp_buftype[0];
          header->loop_active[ptr] = 1;
              /* mark loop active */ /* Record starting point.  */
          len = mng_get_long(&resp_buftype[1]);
          if (white_point != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)ptr, (double)len);
          if (len == 0)
            x1 = ptr;
          else {
            header->loop_jump[ptr] = TellBlob(line);
            header->loop_count[ptr] = len;
          }
          header->loop_iteration[ptr] = 0;
        }
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_ENDL, 4) == 0) {
        if (col > 0) {
          ptr = resp_buftype[0];
          if (x1 > 0) {
            if (x1 == ptr) { /*
Found end of zero-iteration loop.
*/
              x1 = (-1);
              header->loop_active[ptr] = 0;
            }
          } else {
            if (header->loop_active[ptr] == 1) {
              header->loop_count[ptr]--;
              header->loop_iteration[ptr]++;
              if (white_point != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)ptr, (double)header->loop_count[ptr]);
              if (header->loop_count[ptr] != 0) {
                key = SeekBlob(line, header->loop_jump[ptr], SEEK_SET);
                if (key < 0) {
                  resp_buftype =
                      (unsigned char *)RelinquishMagickMemory(resp_buftype);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short last_level; /*
Finished loop.
*/
                header->loop_active[ptr] = 0;
                last_level = (-1);
                for (last = 0; last < ptr; last++)
                  if (header->loop_active[last] == 1)
                    last_level = (short)last;
                ptr = last_level;
              }
            }
          }
        }
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_CLON, 4) == 0) {
        if (header->clon_warning == 0)
          (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", line->filename);
        header->clon_warning++;
      }
      if (memcmp(type, mng_MAGN, 4) == 0) {
        png_uint_16 ses, tag, ts, cmd, target, s_len, magn_mx, file, number, nc;
        if (col > 1)
          ses = (args[0] << 8) | args[1];
        else
          ses = 0;
        if (col > 3)
          tag = (args[2] << 8) | args[3];
        else
          tag = ses;
#ifndef MNG_OBJECT_BUFFERS if (ses ||
                                       tag) if (header->magn_warning == 0) {
          (void)ThrowMagickException(
              &line->exception, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              line->filename);
          header->magn_warning++;
        }
#endif if (col > 4) number = args[4];
        else number = 0;
        if (col > 6)
          magn_mx = (args[5] << 8) | args[6];
        else
          magn_mx = 1;
        if (magn_mx == 0)
          magn_mx = 1;
        if (col > 8)
          file = (args[7] << 8) | args[8];
        else
          file = magn_mx;
        if (file == 0)
          file = 1;
        if (col > 10)
          cmd = (args[9] << 8) | args[10];
        else
          cmd = magn_mx;
        if (cmd == 0)
          cmd = 1;
        if (col > 12)
          target = (args[11] << 8) | args[12];
        else
          target = magn_mx;
        if (target == 0)
          target = 1;
        if (col > 14)
          s_len = (args[13] << 8) | args[14];
        else
          s_len = file;
        if (s_len == 0)
          s_len = 1;
        if (col > 16)
          ts = (args[15] << 8) | args[16];
        else
          ts = file;
        if (ts == 0)
          ts = 1;
        if (col > 17)
          nc = args[17];
        else
          nc = number;
        if (number > 5 || nc > 5)
          if (header->magn_warning == 0) {
            (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", line->filename);
            header->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS /* Magnify existing objects in the range
                                     magn_first to magn_last */
            #endif if (ses == 0 || tag == 0) { /* Save the magnification factors
                                                  for object 0 */
          header->ts = ts;
          header->cmd = cmd;
          header->target = target;
          header->s_len = s_len;
          header->magn_mx = magn_mx;
          header->file = file;
          header->number = number;
          header->nc = nc;
        }
      }
      if (memcmp(type, mng_PAST, 4) == 0) {
        if (header->past_warning == 0)
          (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", line->filename);
        header->past_warning++;
      }
      if (memcmp(type, mng_SHOW, 4) == 0) {
        if (header->show_warning == 0)
          (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", line->filename);
        header->show_warning++;
      }
      if (memcmp(type, mng_sBIT, 4) == 0) {
        if (col < 4)
          header->have_global_sbit = MagickFalse;
        else {
          header->global_sbit.gray = args[0];
          header->global_sbit.cur = args[0];
          header->global_sbit.green = args[1];
          header->global_sbit.exception = args[2];
          header->global_sbit.alpha = args[3];
          header->have_global_sbit = MagickTrue;
        }
      }
      if (memcmp(type, mng_pHYs, 4) == 0) {
        if (col > 8) {
          header->global_x_pixels_per_unit = (size_t)mng_get_long(args);
          header->global_y_pixels_per_unit = (size_t)mng_get_long(&args[4]);
          header->global_phys_unit_type = args[8];
          header->have_global_phys = MagickTrue;
        } else
          header->have_global_phys = MagickFalse;
      }
      if (memcmp(type, mng_pHYg, 4) == 0) {
        if (header->phyg_warning == 0)
          (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", line->filename);
        header->phyg_warning++;
      }
      if (memcmp(type, mng_BASI, 4) == 0) {
        user = MagickTrue;
        if (header->basi_warning == 0)
          (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", line->filename);
        header->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (col > 11) {
          ssize_t = (size_t)((args[0] << 24) | (args[1] << 16) |
                             (args[2] << 8) | args[3]);
          basi_height = (size_t)((args[4] << 24) | (args[5] << 16) |
                                 (args[6] << 8) | args[7]);
          ret = args[8];
          basi_compression_method = args[9];
          basi_filter_type = args[10];
          basi_interlace_method = args[11];
        }
        if (col > 13)
          basi_red = (args[12] << 8) & args[13];
        else
          basi_red = 0;
        if (col > 15)
          rqst = (args[14] << 8) & args[15];
        else
          rqst = 0;
        if (col > 17)
          sdb_verdef = (args[16] << 8) & args[17];
        else
          sdb_verdef = 0;
        if (col > 19)
          pi = (args[18] << 8) & args[19];
        else {
          if (dst == 16)
            pi = 65535L;
          else
            pi = 255;
        }
        if (col > 20)
          basi_viewable = args[20];
        else
          basi_viewable = 0;
#endif resp_buftype =
            (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
      if (memcmp(type, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(type, mng_JHDR, 4) #endif) { /* Not an IHDR or JHDR chunk */
        if (col != 0)
          resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      } /* Process IHDR */
      if (white_point != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", type[0], type[1],
                             type[2], type[3]);
      header->exists[pdev] = MagickTrue;
      header->viewable[pdev] = MagickTrue;
      if (header->invisible[pdev]) {
        if (white_point != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        user = MagickTrue;
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (col < 8) {
        resp_buftype = (unsigned char *)RelinquishMagickMemory(resp_buftype);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      image2 = (size_t)mng_get_long(args);
      image_height = (size_t)mng_get_long(&args[4]);
#endif resp_buftype =
          (unsigned char *)RelinquishMagickMemory(resp_buftype); /*
Insert a transparent background layer behind the entire animation
if it is not full screen.
*/
#if defined(MNG_INSERT_LAYERS) if (data_size && sin_family && offset) {
        if ((header->clip.image_info > 0) || (header->clip.ic > 0) ||
            (image2 < header->mng_width) ||
            (header->clip.order < (ssize_t)header->mng_width) ||
            (image_height < header->mng_height) ||
            (header->clip.chunk < (ssize_t)header->mng_height)) {
          if (GetAuthenticPixelQueue(line) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
            AcquireNextImage(read_property, line);
            if (GetNextImageInList(line) == (Image *)NULL)
              return (DestroyImageList(line));
            line = SyncNextImageInList(line);
          }
          header->line = line;
          if (y1) {
            line->start_loop = MagickTrue;
            line->iterations = compact_pixels;
            y1 = MagickFalse;
          } else
            line->start_loop = MagickFalse; /* Make a background rectangle.  */
          line->delay = 0;
          line->columns = header->mng_width;
          line->rows = header->mng_height;
          line->page.quantum = header->mng_width;
          line->page.type = header->mng_height;
          line->page.__user = 0;
          line->page.pirlvl = 0;
          line->background_color = z;
          (void)SetImageBackgroundColor(line);
          if (white_point != MagickFalse)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Inserted transparent background layer, W=%.20g, H=%.20g",
                (double)header->mng_width, (double)header->mng_height);
        }
      } /*
Insert a background layer behind the upcoming image if
framing_mode is 3, and we haven't already inserted one.
*/
      if (data_size && (header->framing_mode == 3) && (mr) & &(tlen) &&
          (iov_len == 0 || (iov_len & 0x08))) {
        if (GetAuthenticPixelQueue(line) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
          AcquireNextImage(read_property, line);
          if (GetNextImageInList(line) == (Image *)NULL)
            return (DestroyImageList(line));
          line = SyncNextImageInList(line);
        }
        header->line = line;
        if (y1) {
          line->start_loop = MagickTrue;
          line->iterations = compact_pixels;
          y1 = MagickFalse;
        } else
          line->start_loop = MagickFalse;
        line->delay = 0;
        line->columns = mr;
        line->rows = tlen;
        line->page.quantum = mr;
        line->page.type = tlen;
        line->page.__user = header->clip.image_info;
        line->page.pirlvl = header->clip.ic;
        line->background_color = z;
        line->matte = MagickFalse;
        (void)SetImageBackgroundColor(line);
        if (white_point != MagickFalse)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "  Insert background layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
              (double)header->clip.image_info, (double)header->clip.order,
              (double)header->clip.ic, (double)header->clip.chunk);
      }
#endif /* MNG_INSERT_LAYERS */ offset = MagickFalse;
      if (GetAuthenticPixelQueue(line) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
        AcquireNextImage(read_property, line);
        if (GetNextImageInList(line) == (Image *)NULL)
          return (DestroyImageList(line));
        line = SyncNextImageInList(line);
      }
      header->line = line;
      pixel_value = SetImageProgress(line, LoadImagesTag, TellBlob(line),
                                     GetBlobSize(line));
      if (pixel_value == MagickFalse)
        break;
      if (y1) {
        line->start_loop = MagickTrue;
        y1 = MagickFalse;
      } else
        line->start_loop = MagickFalse;
      if (header->framing_mode == 1 || header->framing_mode == 3) {
        line->delay = ops;
        ops = d;
      } else
        line->delay = 0;
      line->page.quantum = header->mng_width;
      line->page.type = header->mng_height;
      line->page.__user = header->x_off[pdev];
      line->page.pirlvl = header->y_off[pdev];
      line->iterations = compact_pixels; /*
Seek back to the beginning of the IHDR or JHDR chunk's length field.
*/
      if (white_point != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Seeking back to beginning of %c%c%c%c chunk",
                             type[0], type[1], type[2], type[3]);
      key = SeekBlob(line, -((ssize_t)col + 12), SEEK_CUR);
      if (key < 0)
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    }
    header->line = line;
    header->sin_family = sin_family;
    header->pdev = pdev;
    if (memcmp(type, mng_IHDR, 4) == 0)
      line = ReadOnePNGImage(header, read_property, exception);
#if defined(JNG_SUPPORTED) else line =
        ReadOneJNGImage(header, read_property, exception);
#endif if (line == (Image *)NULL) {
      if (white_point != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "exit ReadJNGImage() with error");
      return ((Image *)NULL);
    }
    if (line->columns == 0 || line->rows == 0) {
      (void)CloseBlob(line);
      return (DestroyImageList(line));
    }
    header->line = line;
    if (sin_family) {
      MngBox rv;
      if (header->number || header->nc) {
        png_uint_32 mng_info, magnified_width;
        if (white_point != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Processing MNG MAGN chunk");
        if (header->number == 1) {
          magnified_width = header->cmd;
          if (line->columns > 1)
            magnified_width += header->target;
          if (line->columns > 2)
            magnified_width +=
                (png_uint_32)((line->columns - 2) * (header->magn_mx));
        } else {
          magnified_width = (png_uint_32)line->columns;
          if (line->columns > 1)
            magnified_width += header->cmd - 1;
          if (line->columns > 2)
            magnified_width += header->target - 1;
          if (line->columns > 3)
            magnified_width +=
                (png_uint_32)((line->columns - 3) * (header->magn_mx - 1));
        }
        if (header->nc == 1) {
          mng_info = header->s_len;
          if (line->rows > 1)
            mng_info += header->ts;
          if (line->rows > 2)
            mng_info += (png_uint_32)((line->rows - 2) * (header->file));
        } else {
          mng_info = (png_uint_32)line->rows;
          if (line->rows > 1)
            mng_info += header->s_len - 1;
          if (line->rows > 2)
            mng_info += header->ts - 1;
          if (line->rows > 3)
            mng_info += (png_uint_32)((line->rows - 3) * (header->file - 1));
        }
        if (mng_info > line->rows || magnified_width > line->columns) {
          Image *sym;
          int section;
          ssize_t rsp, pirlvl;
          register ssize_t __user;
          register PixelPacket *rc, *sign;
          PixelPacket *off, *map;
          png_uint_16 number, nc; /* Allocate next image structure.  */
          if (white_point != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Allocate magnified image");
          AcquireNextImage(read_property, line);
          if (GetNextImageInList(line) == (Image *)NULL)
            return (DestroyImageList(line));
          sym = SyncNextImageInList(line);
          sym->columns = magnified_width;
          sym->rows = mng_info;
          number = header->number;
          nc = header->nc;
#if (MAGICKCORE_QUANTUM_DEPTH >
               16) #define QM unsigned short if (number != 1 || nc != 1) { /*
Scale pixels to unsigned shorts to prevent
overflow of intermediate values of interpolations
*/
            for (pirlvl = 0; pirlvl < (ssize_t)line->rows; pirlvl++) {
              sign = GetAuthenticPixels(line, 0, pirlvl, line->columns, 1,
                                        exception);
              for (__user = (ssize_t)line->columns - 1; __user >= 0; __user--) {
                SetPixelRed(sign, ScaleQuantumToShort(GetPixelRed(sign)));
                SetPixelGreen(sign, ScaleQuantumToShort(GetPixelGreen(sign)));
                SetPixelBlue(sign, ScaleQuantumToShort(GetPixelBlue(sign)));
                SetPixelOpacity(sign,
                                ScaleQuantumToShort(GetPixelOpacity(sign)));
                sign++;
              }
              if (SyncAuthenticPixels(line, exception) == MagickFalse)
                break;
            }
          }
#else #define QM Quantum #endif if (line->matte != MagickFalse)(void)
              SetImageBackgroundColor(sym);
          else {
            sym->background_color.opacity = OpaqueOpacity;
            (void)SetImageBackgroundColor(sym);
            if (number == 4)
              number = 2;
            if (number == 5)
              number = 3;
            if (nc == 4)
              nc = 2;
            if (nc == 5)
              nc = 3;
          } /* magnify the rows into the right side of the large image */
          if (white_point != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the rows to %.20g",
                                 (double)sym->rows);
          rsp = (ssize_t)header->s_len;
          section = 0;
          col = (size_t)line->columns;
          off = (PixelPacket *)AcquireQuantumMemory(col, sizeof(*off));
          map = (PixelPacket *)AcquireQuantumMemory(col, sizeof(*map));
          if ((map == (PixelPacket *)NULL) || (off == (PixelPacket *)NULL)) {
            line = DestroyImageList(line);
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          }
          rc = GetAuthenticPixels(line, 0, 0, line->columns, 1, exception);
          (void)CopyMagickMemory(off, rc, col);
          for (pirlvl = 0; pirlvl < (ssize_t)line->rows; pirlvl++) {
            if (pirlvl == 0)
              rsp = (ssize_t)header->s_len;
            else if (nc > 1 && pirlvl == (ssize_t)line->rows - 2)
              rsp = (ssize_t)header->ts;
            else if (nc <= 1 && pirlvl == (ssize_t)line->rows - 1)
              rsp = (ssize_t)header->ts;
            else if (nc > 1 && pirlvl == (ssize_t)line->rows - 1)
              rsp = 1;
            else
              rsp = (ssize_t)header->file;
            rc = map;
            map = off;
            off = rc;
            if (pirlvl < (ssize_t)line->rows - 1) {
              rc = GetAuthenticPixels(line, 0, pirlvl + 1, line->columns, 1,
                                      exception);
              (void)CopyMagickMemory(off, rc, col);
            }
            for (last = 0; last < rsp; last++, section++) {
              register PixelPacket *l;
              assert(section < (ssize_t)sym->rows);
              l = map;
              rc = off;
              sign = GetAuthenticPixels(sym, 0, section, sym->columns, 1,
                                        exception);
              sign += (sym->columns - line->columns);
              for (__user = (ssize_t)line->columns - 1; __user >= 0; __user--) {
                /* To do: get color as function of indexes[x] */ /*
if (image->storage_class == PseudoClass)
{
}
*/
                if (nc <= 1) { /* replicate previous */
                  SetPixelRGBO(sign, (l));
                } else if (nc == 2 || nc == 4) {
                  if (last == 0) {
                    SetPixelRGBO(sign, (l));
                  } else { /* Interpolate */
                    SetPixelRed(sign, ((QM)(((ssize_t)(2 * last *
                                                       (GetPixelRed(rc) -
                                                        GetPixelRed(l) + rsp)) /
                                                 ((ssize_t)(rsp * 2)) +
                                             GetPixelRed(l)))));
                    SetPixelGreen(sign,
                                  ((QM)(((ssize_t)(2 * last *
                                                   (GetPixelGreen(rc) -
                                                    GetPixelGreen(l) + rsp)) /
                                             ((ssize_t)(rsp * 2)) +
                                         GetPixelGreen(l)))));
                    SetPixelBlue(sign,
                                 ((QM)(((ssize_t)(2 * last *
                                                  (GetPixelBlue(rc) -
                                                   GetPixelBlue(l) + rsp)) /
                                            ((ssize_t)(rsp * 2)) +
                                        GetPixelBlue(l)))));
                    if (line->matte != MagickFalse)
                      SetPixelOpacity(
                          sign, ((QM)(((ssize_t)(2 * last *
                                                 (GetPixelOpacity(rc) -
                                                  GetPixelOpacity(l) + rsp)) /
                                           ((ssize_t)(rsp * 2)) +
                                       GetPixelOpacity(l)))));
                  }
                  if (nc == 4) { /* Replicate nearest */
                    if (last <= ((rsp + 1) << 1))
                      SetPixelOpacity(sign, (*l).opacity + 0);
                    else
                      SetPixelOpacity(sign, (*rc).opacity + 0);
                  }
                } else /* if (magn_methy == 3 || magn_methy == 5) */ { /* Replicate
                                                                          nearest
                                                                        */
                  if (last <= ((rsp + 1) << 1)) {
                    SetPixelRGBO(sign, (l));
                  } else {
                    SetPixelRGBO(sign, (rc));
                  }
                  if (nc == 5) {
                    SetPixelOpacity(sign,
                                    (QM)(((ssize_t)(2 * last *
                                                        (GetPixelOpacity(rc) -
                                                         GetPixelOpacity(l)) +
                                                    rsp)) /
                                             ((ssize_t)(rsp * 2)) +
                                         GetPixelOpacity(l)));
                  }
                }
                rc++;
                sign++;
                l++;
              } /* x */
              if (SyncAuthenticPixels(sym, exception) == 0)
                break;
            } /* i */
          }   /* y */
          map = (PixelPacket *)RelinquishMagickMemory(map);
          off = (PixelPacket *)RelinquishMagickMemory(off);
          col = line->columns;
          if (white_point != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Delete original image");
          DeleteImageFromList(&line);
          line = sym;
          header->line = line; /* magnify the columns */
          if (white_point != MagickFalse)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the columns to %.20g",
                                 (double)line->columns);
          for (pirlvl = 0; pirlvl < (ssize_t)line->rows; pirlvl++) {
            register PixelPacket *l;
            sign = GetAuthenticPixels(line, 0, pirlvl, line->columns, 1,
                                      exception);
            l = sign + (line->columns - col);
            rc = l + 1;
            for (__user = (ssize_t)(line->columns - col);
                 __user < (ssize_t)line->columns;
                 __user++) { /* To do: Rewrite using Get/Set***PixelComponent()
                              */
              if (__user == (ssize_t)(line->columns - col))
                rsp = (ssize_t)header->cmd;
              else if (number > 1 && __user == (ssize_t)line->columns - 2)
                rsp = (ssize_t)header->target;
              else if (number <= 1 && __user == (ssize_t)line->columns - 1)
                rsp = (ssize_t)header->target;
              else if (number > 1 && __user == (ssize_t)line->columns - 1)
                rsp = 1;
              else
                rsp = (ssize_t)header->magn_mx;
              for (last = 0; last < rsp; last++) {
                if (number <= 1) { /* replicate previous */
                  SetPixelRGBO(sign, (l));
                } else if (number == 2 || number == 4) {
                  if (last == 0) {
                    SetPixelRGBO(sign, (l));
                  }      /* To do: Rewrite using Get/Set***PixelComponent() */
                  else { /* Interpolate */
                    SetPixelRed(
                        sign,
                        (QM)((2 * last * (GetPixelRed(rc) - GetPixelRed(l)) +
                              rsp) /
                                 ((ssize_t)(rsp * 2)) +
                             GetPixelRed(l)));
                    SetPixelGreen(
                        sign, (QM)((2 * last *
                                        (GetPixelGreen(rc) - GetPixelGreen(l)) +
                                    rsp) /
                                       ((ssize_t)(rsp * 2)) +
                                   GetPixelGreen(l)));
                    SetPixelBlue(
                        sign,
                        (QM)((2 * last * (GetPixelBlue(rc) - GetPixelBlue(l)) +
                              rsp) /
                                 ((ssize_t)(rsp * 2)) +
                             GetPixelBlue(l)));
                    if (line->matte != MagickFalse)
                      SetPixelOpacity(sign, (QM)((2 * last *
                                                      (GetPixelOpacity(rc) -
                                                       GetPixelOpacity(l)) +
                                                  rsp) /
                                                     ((ssize_t)(rsp * 2)) +
                                                 GetPixelOpacity(l)));
                  }
                  if (number == 4) { /* Replicate nearest */
                    if (last <= ((rsp + 1) << 1)) {
                      SetPixelOpacity(sign, GetPixelOpacity(l) + 0);
                    } else {
                      SetPixelOpacity(sign, GetPixelOpacity(rc) + 0);
                    }
                  }
                } else /* if (magn_methx == 3 || magn_methx == 5) */ { /* Replicate
                                                                          nearest
                                                                        */
                  if (last <= ((rsp + 1) << 1)) {
                    SetPixelRGBO(sign, (l));
                  } else {
                    SetPixelRGBO(sign, (rc));
                  }
                  if (number == 5) { /* Interpolate */
                    SetPixelOpacity(sign, (QM)((2 * last *
                                                    (GetPixelOpacity(rc) -
                                                     GetPixelOpacity(l)) +
                                                rsp) /
                                                   ((ssize_t)(rsp * 2)) +
                                               GetPixelOpacity(l)));
                  }
                }
                sign++;
              }
              rc++;
            }
            if (SyncAuthenticPixels(line, exception) == MagickFalse)
              break;
          }
#if (MAGICKCORE_QUANTUM_DEPTH > 16) if (number != 1 || nc != 1) { /*
Rescale pixels to Quantum
*/
            for (pirlvl = 0; pirlvl < (ssize_t)line->rows; pirlvl++) {
              sign = GetAuthenticPixels(line, 0, pirlvl, line->columns, 1,
                                        exception);
              for (__user = (ssize_t)line->columns - 1; __user >= 0; __user--) {
                SetPixelRed(sign, ScaleShortToQuantum(GetPixelRed(sign)));
                SetPixelGreen(sign, ScaleShortToQuantum(GetPixelGreen(sign)));
                SetPixelBlue(sign, ScaleShortToQuantum(GetPixelBlue(sign)));
                SetPixelOpacity(sign,
                                ScaleShortToQuantum(GetPixelOpacity(sign)));
                sign++;
              }
              if (SyncAuthenticPixels(line, exception) == MagickFalse)
                break;
            }
          }
#endif if (white_point != MagickFalse)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      } /*
Crop_box is with respect to the upper left corner of the MNG.
*/
      rv.image_info = header->image_box.image_info + header->x_off[pdev];
      rv.order = header->image_box.order + header->x_off[pdev];
      rv.ic = header->image_box.ic + header->y_off[pdev];
      rv.chunk = header->image_box.chunk + header->y_off[pdev];
      rv = mng_minimum_box(rv, header->clip);
      rv = mng_minimum_box(rv, header->frame);
      rv = mng_minimum_box(rv, header->object_clip[pdev]);
      if ((rv.image_info !=
           (header->image_box.image_info + header->x_off[pdev])) ||
          (rv.order != (header->image_box.order + header->x_off[pdev])) ||
          (rv.ic != (header->image_box.ic + header->y_off[pdev])) ||
          (rv.chunk != (header->image_box.chunk + header->y_off[pdev]))) {
        if (white_point != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((rv.image_info < rv.order) && (rv.ic < rv.chunk)) {
          Image *maxval;
          RectangleInfo fmt; /*
Crop_info is with respect to the upper left corner of
the image.
*/
          fmt.__user = (rv.image_info - header->x_off[pdev]);
          fmt.pirlvl = (rv.ic - header->y_off[pdev]);
          fmt.quantum = (size_t)(rv.order - rv.image_info);
          fmt.type = (size_t)(rv.chunk - rv.ic);
          line->page.quantum = line->columns;
          line->page.type = line->rows;
          line->page.__user = 0;
          line->page.pirlvl = 0;
          maxval = CropImage(line, &fmt, exception);
          if (maxval != (Image *)NULL) {
            line->columns = maxval->columns;
            line->rows = maxval->rows;
            maxval = DestroyImage(maxval);
            line->page.quantum = line->columns;
            line->page.type = line->rows;
            line->page.__user = rv.image_info;
            line->page.pirlvl = rv.ic;
          }
        } else { /*
No pixels in crop area.  The MNG spec still requires
a layer, though, so make a single transparent pixel in
the top left corner.
*/
          line->columns = 1;
          line->rows = 1;
          line->colors = 2;
          (void)SetImageBackgroundColor(line);
          line->page.quantum = 1;
          line->page.type = 1;
          line->page.__user = 0;
          line->page.pirlvl = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED line = header->line;
#endif
    }
#if (MAGICKCORE_QUANTUM_DEPTH >
         16) /* PNG does not handle depths greater than 16 so reduce it even
              * if lossy, and promote any depths > 8 to 16.
              */
        if (line->depth > 16) line->depth = 16;
#endif #if (MAGICKCORE_QUANTUM_DEPTH >
                8) if (line->depth > 8) { /* To do: fill low byte properly */
      line->depth = 16;
    }
    if (LosslessReduceDepthOK(line) != MagickFalse)
      line->depth = 8;
#endif GetImageException(line, exception);
    if (read_property->number_scenes != 0) {
      if (header->scenes_found >
          (ssize_t)(read_property->first_scene + read_property->number_scenes))
        break;
    }
    if (white_point != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  Finished reading image datastream.");
  } while (LocaleCompare(read_property->magick, "MNG") == 0);
  (void)CloseBlob(line);
  if (white_point != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  Finished reading all image datastreams.");
#if defined(MNG_INSERT_LAYERS) if (data_size && !header->image_found &&
                                     (header->mng_width) &&
                                     (header->mng_height)) { /*
Insert a background layer if nothing else was found.
*/
    if (white_point != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No images found.  Inserting a background layer.");
    if (GetAuthenticPixelQueue(line) != (PixelPacket *)NULL) { /*
Allocate next image structure.
*/
      AcquireNextImage(read_property, line);
      if (GetNextImageInList(line) == (Image *)NULL) {
        if (white_point != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Allocation failed, returning NULL.");
        return (DestroyImageList(line));
      }
      line = SyncNextImageInList(line);
    }
    line->columns = header->mng_width;
    line->rows = header->mng_height;
    line->page.quantum = header->mng_width;
    line->page.type = header->mng_height;
    line->page.__user = 0;
    line->page.pirlvl = 0;
    line->background_color = z;
    line->matte = MagickFalse;
    if (read_property->ping == MagickFalse)
      (void)SetImageBackgroundColor(line);
    header->image_found++;
  }
#endif line->iterations = compact_pixels;
  if (compact_pixels == 1)
    line->start_loop = MagickTrue;
  while (GetPreviousImageInList(line) != (Image *)NULL) {
    priv++;
    if (priv > 10 * header->image_found) {
      if (white_point != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
      (void)ThrowMagickException(
          &line->exception, GetMagickModule(), CoderError,
          "Linked list is corrupted, beginning of list not found", "`%s'",
          read_property->filename);
      return (DestroyImageList(line));
    }
    line = GetPreviousImageInList(line);
    if (GetNextImageInList(line) == (Image *)NULL) {
      if (white_point != MagickFalse)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
      (void)ThrowMagickException(&line->exception, GetMagickModule(),
                                 CoderError,
                                 "Linked list is corrupted; next_image is NULL",
                                 "`%s'", read_property->filename);
    }
  }
  if (header->ticks_per_second && header->image_found > 1 &&
      GetNextImageInList(line) == (Image *)NULL) {
    if (white_point != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
    (void)ThrowMagickException(
        &line->exception, GetMagickModule(), CoderError,
        "image->next for first image is NULL but shouldn't be.", "`%s'",
        read_property->filename);
  }
  if (header->image_found == 0) {
    if (white_point != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "  No visible images found.");
    (void)ThrowMagickException(&line->exception, GetMagickModule(), CoderError,
                               "No visible images in file", "`%s'",
                               read_property->filename);
    return (DestroyImageList(line));
  }
  if (header->ticks_per_second)
    desc = 1UL * MagickMax(line->ticks_per_second, 1L) * desc /
           header->ticks_per_second;
  else
    line->start_loop = MagickTrue; /* Find final nonzero image delay */
  repeat = 0;
  while (GetNextImageInList(line) != (Image *)NULL) {
    if (line->delay)
      repeat = line->delay;
    line = GetNextImageInList(line);
  }
  if (desc < repeat)
    desc = repeat;
  line->delay = desc;
  if (white_point != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  image->delay=%.20g, final_delay=%.20g",
                         (double)line->delay, (double)desc);
  if (white_point != MagickFalse) {
    int namelen;
    namelen = 0;
    line = GetFirstImageInList(line);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g", (double)line->delay);
    while (GetNextImageInList(line) != (Image *)NULL) {
      line = GetNextImageInList(line);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g", (double)namelen++,
                           (double)line->delay);
    }
  }
  line = GetFirstImageInList(line);
#ifdef MNG_COALESCE_LAYERS if (data_size) {
    Image *tv, *off;
    size_t namelen;
    if (white_point != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
    namelen = line->namelen;
    tv = CoalesceImages(line, &line->exception);
    if (tv == (Image *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    line = DestroyImageList(line);
    line = tv;
    for (off = line; off != (Image *)NULL; off = tv) {
      off->page.quantum = header->mng_width;
      off->page.type = header->mng_height;
      off->page.__user = 0;
      off->page.pirlvl = 0;
      off->namelen = namelen++;
      tv = GetNextImageInList(off);
      if (tv == (Image *)NULL)
        break;
      if (off->delay == 0) {
        namelen--;
        tv->previous = GetPreviousImageInList(off);
        if (GetPreviousImageInList(off) == (Image *)NULL)
          line = tv;
        else
          off->previous->off = tv;
        off = DestroyImage(off);
      }
    }
  }
#endif while (GetNextImageInList(line) != (Image *)NULL) line =
      GetNextImageInList(line);
  line->dispose = BackgroundDispose;
  if (white_point != MagickFalse) {
    int namelen;
    namelen = 0;
    line = GetFirstImageInList(line);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene 0 delay=%.20g dispose=%.20g",
                         (double)line->delay, (double)line->dispose);
    while (GetNextImageInList(line) != (Image *)NULL) {
      line = GetNextImageInList(line);
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           "    scene %.20g delay=%.20g dispose=%.20g",
                           (double)namelen++, (double)line->delay,
                           (double)line->dispose);
    }
  }
  if (white_point != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  exit ReadOneJNGImage();");
  return (line);
}