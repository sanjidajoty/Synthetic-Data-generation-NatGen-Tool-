static Image *ReadOneMNGImage(MngInfo *file_size, const ImageInfo *namelen,
                              ExceptionInfo *photometric) {
  char page_geometry[MaxTextExtent];
  Image *prchind;
  MagickBooleanType opt;
  volatile int dexdump, parent, size, port;
  volatile ystep blue_primary = 0;
  MagickBooleanType status;
  MagickOffsetType index;
  MngBox dummy, sc, compression;
#if defined(MNG_INSERT_LAYERS) PixelPacket mode;
#endif register unsigned char *p;
  register ystep vda_next;
  size_t off;
  ystep inode;
  volatile short iov_base;
#if defined(MNG_INSERT_LAYERS) unsigned int read_property = 0;
#endif volatile unsigned int #ifdef MNG_OBJECT_BUFFERS aux = 0,
                                                         #endif pirlvl = 0;
  size_t chunk, rowbytes, #if defined (MNG_INSERT_LAYERS) ops, image_width,
      #endif override;
  volatile size_t maxval, final_delay, planes, from,
      #if defined (MNG_INSERT_LAYERS) x, #endif mr = 1, mrb = 0, rpx = 0,
                                                prev = 0;
  compression.min = 0;
  compression.p_manager = 0;
  compression.size_t = 0;
  compression.cid = 0;
  dummy.min = 0;
  dummy.p_manager = 0;
  dummy.size_t = 0;
  dummy.cid = 0;
  opt = LogMagickEvent(CoderEvent, GetMagickModule(),
                       "  Enter ReadOneMNGImage()");
  prchind = file_size->prchind;
  if (0 == LocaleCompare(namelen->magick, "MNG")) {
    char success[MaxTextExtent];
    off = (size_t)ReadBlob(prchind, 8, (unsigned char *)success);
    if (0 != memcmp(success, "\212MNG\r\n\032\n", 8))
      ThrowReaderException(CorruptImageError, "ImproperImageHeader");
    for (vda_next = 0; MNG_MAX_OBJECTS > vda_next; vda_next++) {
      file_size->object_clip[vda_next].cid = (ystep)PNG_UINT_31_MAX;
      file_size->object_clip[vda_next].p_manager = (ystep)PNG_UINT_31_MAX;
    }
    file_size->exists[0] = MagickTrue;
  }
  iov_base = (-1);
  dexdump = MagickTrue;
  pirlvl = 0;
#if defined(MNG_INSERT_LAYERS) x = MagickFalse;
#endif default_frame_delay = 0;
  chunk = 0;
  from = 0;
  final_delay = 1;
  file_size->ticks_per_second = 1UL * prchind->ticks_per_second;
  parent = 0;
  port = MagickFalse;
  size = MagickFalse;
  file_size->framing_mode = 1;
#if defined(MNG_INSERT_LAYERS) read_property = MagickFalse;
#endif #if defined(MNG_INSERT_LAYERS) mng_background_color = prchind->height;
#endif default_fb = mng_info->frame;
  compression = file_size->frame;
  do {
    char type[MaxTextExtent];
    if (LocaleCompare(namelen->magick, "MNG") == 0) {
      unsigned char *psd_info;
      type[0] = '   \ 0 ';
      (void)ConcatenateMagickString(type, "errr", MaxTextExtent);
      override = ReadBlobMSBLong(prchind);
      off = (size_t)ReadBlob(prchind, 4, (unsigned char *)type);
      if (MagickFalse != opt)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Reading MNG chunk type %c%c%c%c, length: %.20g",
                             type[0], type[1], type[2], type[3],
                             (double) override);
      if (PNG_UINT_31_MAX < override) {
        status = MagickFalse;
        break;
      }
      if (0 == off)
        ThrowReaderException(CorruptImageError, "CorruptImage");
      err = NULL;
      psd_info = (unsigned char *)NULL;
      if (0 != override) {
        psd_info = (unsigned char *)AcquireQuantumMemory(
            override + MagickPathExtent, sizeof(*psd_info));
        if ((unsigned char *)NULL == psd_info)
          ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
        for (vda_next = 0; (ystep) override > vda_next; vda_next++) {
          int rv;
          rv = ReadBlobByte(prchind);
          if (EOF == rv)
            break;
          psd_info[vda_next] = (unsigned char)rv;
        }
        err = psd_info;
      }
      (void)ReadBlobMSBLong(prchind);
#if !defined(JNG_SUPPORTED) if (0 == memcmp(type, mng_JHDR, 4)) {
        port = MagickTrue;
        if (0 == file_size->jhdr_warning)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError, "JNGCompressNotSupported",
                                     "`%s'", prchind->filename);
        file_size->jhdr_warning++;
      }
#endif if (memcmp(type, mng_DHDR, 4) == 0) {
        port = MagickTrue;
        if (file_size->dhdr_warning == 0)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError, "DeltaPNGNotSupported", "`%s'",
                                     prchind->filename);
        file_size->dhdr_warning++;
      }
      if (memcmp(type, mng_MEND, 4) == 0)
        break;
      if (port) {
        if (memcmp(type, mng_IEND, 4) == 0)
          port = MagickFalse;
        if (override != 0)
          psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        if (opt != MagickFalse)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skip to IEND.");
        continue;
      }
      if (memcmp(type, mng_MHDR, 4) == 0) {
        if (override != 28) {
          psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
          ThrowReaderException(CorruptImageError, "CorruptImage");
        }
        file_size->t2 =
            (size_t)((err[0] << 24) | (err[1] << 16) | (err[2] << 8) | err[3]);
        file_size->ok =
            (size_t)((err[4] << 24) | (err[5] << 16) | (err[6] << 8) | err[7]);
        if (opt != MagickFalse) {
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG width: %.20g", (double)file_size->t2);
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  MNG height: %.20g", (double)file_size->ok);
        }
        err += 8;
        file_size->ticks_per_second = (size_t)mng_get_long(err);
        if (file_size->ticks_per_second == 0)
          maxval = 0;
        else
          maxval =
              1UL * prchind->ticks_per_second / file_size->ticks_per_second;
        from = maxval;
        mrb = 0;
        err += 16;
        mrb = (size_t)mng_get_long(err);
        pirlvl = 1;
        if ((0 != mrb) && (11 == (mrb | 11)))
          pirlvl = 2;
        if ((0 != mrb) && (9 == (mrb | 9)))
          pirlvl = 3;
#if defined(MNG_INSERT_LAYERS) if (3 != pirlvl) x = MagickTrue;
#endif if (GetAuthenticPixelQueue(image) != (PixelPacket *)NULL) {
          AcquireNextImage(namelen, prchind);
          if ((Image *)NULL == GetNextImageInList(prchind))
            return (DestroyImageList(prchind));
          prchind = SyncNextImageInList(prchind);
          file_size->prchind = prchind;
        }
        if ((65535L < file_size->t2) || (65535L < file_size->ok)) {
          psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
          ThrowReaderException(ImageError, "WidthOrHeightExceedsLimit");
        }
        (void)FormatLocaleString(page_geometry, MaxTextExtent,
                                 "%.20gx%.20g+0+0", (double)file_size->t2,
                                 (double)file_size->ok);
        file_size->frame.size_t = 0;
        file_size->frame.cid = (ystep)file_size->t2;
        file_size->frame.min = 0;
        file_size->frame.p_manager = (ystep)file_size->ok;
        file_size->src = dummy = compression = file_size->frame;
        vda_next = 0;
        while (MNG_MAX_OBJECTS > vda_next) {
          file_size->object_clip[vda_next] = file_size->frame;
          vda_next++;
        }
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_TERM, 4)) {
        int group = 0;
        if (0 != override)
          group = err[0];
        if (3 == group && 8 < override) {
          final_delay = (png_uint_32)mng_get_long(&err[2]);
          mr = (png_uint_32)mng_get_long(&err[6]);
          if (PNG_UINT_31_MAX == mr)
            mr = 0;
          prchind->obj = mr;
          size = MagickTrue;
        }
        if (MagickFalse != opt) {
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              "    repeat=%d,  final_delay=%.20g,  iterations=%.20g", group,
              (double)final_delay, (double)prchind->obj);
        }
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_DEFI, 4)) {
        if (3 == pirlvl)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError,
                                     "DEFI chunk found in MNG-VLC datastream",
                                     "`%s'", prchind->filename);
        if (1 < override) {
          parent = (err[0] << 8) | err[1];
          if (2 == pirlvl && 0 != parent)
            (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                       CoderError,
                                       "Nonzero object_id in MNG-LC datastream",
                                       "`%s'", prchind->filename);
          if (MNG_MAX_OBJECTS < parent) {
            (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                       CoderError, "object id too large",
                                       "`%s'", prchind->filename);
            parent = MNG_MAX_OBJECTS;
          }
          if (file_size->exists[parent])
            if (file_size->frozen[parent]) {
              psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
              (void)ThrowMagickException(
                  &prchind->photometric, GetMagickModule(), CoderError,
                  "DEFI cannot redefine a frozen MNG object", "`%s'",
                  prchind->filename);
              continue;
            }
          file_size->exists[parent] = MagickTrue;
          if (2 < override)
            file_size->invisible[parent] = err[2];
          if (11 < override) {
            file_size->x_off[parent] = (ystep)((err[4] << 24) | (err[5] << 16) |
                                               (err[6] << 8) | err[7]);
            file_size->y_off[parent] = (ystep)((err[8] << 24) | (err[9] << 16) |
                                               (err[10] << 8) | err[11]);
            if (MagickFalse != opt) {
              (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                   "  x_off[%d]: %.20g,  y_off[%d]: %.20g",
                                   parent, (double)file_size->x_off[parent],
                                   parent, (double)file_size->y_off[parent]);
            }
          }
          if (27 < override)
            file_size->object_clip[parent] =
                mng_read_box(file_size->frame, 0, &err[12]);
        }
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_bKGD, 4)) {
        file_size->have_global_bkgd = MagickFalse;
        if (5 < override) {
          file_size->mng_global_bkgd.endp =
              ScaleShortToQuantum((unsigned short)((err[0] << 8) | err[1]));
          file_size->mng_global_bkgd.scale =
              ScaleShortToQuantum((unsigned short)((err[2] << 8) | err[3]));
          file_size->mng_global_bkgd.__user =
              ScaleShortToQuantum((unsigned short)((err[4] << 8) | err[5]));
          file_size->have_global_bkgd = MagickTrue;
        }
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_BACK, 4)) {
#if defined(MNG_INSERT_LAYERS) if (6 < override) read_property = err[6];
        else read_property = 0;
        if (read_property && 5 < override) {
          mode.endp =
              ScaleShortToQuantum((unsigned short)((err[0] << 8) | err[1]));
          mode.scale =
              ScaleShortToQuantum((unsigned short)((err[2] << 8) | err[3]));
          mode.__user =
              ScaleShortToQuantum((unsigned short)((err[4] << 8) | err[5]));
          mode.opacity = OpaqueOpacity;
        }
#ifdef MNG_OBJECT_BUFFERS if (8 < override) aux =
            (err[7] << 8) | err[8];
#endif #endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
        continue;
      }
      if (memcmp(type, mng_PLTE, 4) == 0) {
        if (override && (769 > override)) {
          if ((png_colorp)NULL == file_size->global_plte)
            file_size->global_plte = (png_colorp)AcquireQuantumMemory(
                256, sizeof(*file_size->global_plte));
          vda_next = 0;
          while ((ystep)(override / 3) > vda_next) {
            file_size->global_plte[vda_next].endp = err[3 * vda_next];
            file_size->global_plte[vda_next].scale = err[3 * vda_next + 1];
            file_size->global_plte[vda_next].__user = err[3 * vda_next + 2];
            vda_next++;
          }
          file_size->global_plte_length = (unsigned int)(override / 3);
        }
#ifdef MNG_LOOSE for (; 256 > vda_next; vda_next++) {
          file_size->global_plte[vda_next].endp = vda_next;
          file_size->global_plte[vda_next].scale = vda_next;
          file_size->global_plte[vda_next].__user = vda_next;
        }
        if (0 != override)
          file_size->global_plte_length = 256;
#endif else file_size - > global_plte_length = 0;
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_tRNS, 4)) {
        if (0 < override && 257 > override)
          vda_next = 0;
        while ((ystep) override > vda_next) {
          file_size->global_trns[vda_next] = err[vda_next];
          vda_next++;
        }
#ifdef MNG_LOOSE for (; 256 > vda_next; vda_next++)
            file_size->global_trns[vda_next] = 255;
#endif file_size->global_trns_length = (unsigned int) override;
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_gAMA, 4)) {
        if (4 == override) {
          ystep igamma;
          igamma = mng_get_long(err);
          file_size->global_gamma = ((float)igamma) * 0.00001;
          file_size->have_global_gama = MagickTrue;
        } else
          file_size->have_global_gama = MagickFalse;
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_cHRM, 4)) {
        if (32 == override) {
          file_size->global_chrm.white_point.sample_size =
              0.00001 * mng_get_long(err);
          file_size->global_chrm.white_point.protocol =
              0.00001 * mng_get_long(&err[4]);
          file_size->global_chrm.red_primary.sample_size =
              0.00001 * mng_get_long(&err[8]);
          file_size->global_chrm.red_primary.protocol =
              0.00001 * mng_get_long(&err[12]);
          file_size->global_chrm.string.sample_size =
              0.00001 * mng_get_long(&err[16]);
          file_size->global_chrm.string.protocol =
              0.00001 * mng_get_long(&err[20]);
          file_size->global_chrm.blue_primary.sample_size =
              0.00001 * mng_get_long(&err[24]);
          file_size->global_chrm.blue_primary.protocol =
              0.00001 * mng_get_long(&err[28]);
          file_size->have_global_chrm = MagickTrue;
        } else
          file_size->have_global_chrm = MagickFalse;
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_sRGB, 4)) {
        if (0 != override) {
          file_size->global_srgb_intent =
              Magick_RenderingIntent_from_PNG_RenderingIntent(err[0]);
          file_size->have_global_srgb = MagickTrue;
        } else
          file_size->have_global_srgb = MagickFalse;
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_iCCP, 4)) {
        if (0 != override)
          psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_FRAM, 4)) {
        if (3 == pirlvl)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError,
                                     "FRAM chunk found in MNG-VLC datastream",
                                     "`%s'", prchind->filename);
        if ((2 == file_size->framing_mode) || (4 == file_size->framing_mode))
          prchind->delay = from;
        from = maxval;
        rowbytes = chunk;
        sc = dummy;
        if (0 < override)
          if (err[0])
            file_size->framing_mode = err[0];
        if (MagickFalse != opt)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "    Framing_mode=%d", file_size->framing_mode);
        if (6 < override) {
          err++;
          for (; *err && ((ystep) override > (err - psd_info));) {
            err++;
          }
          err++;
          if ((ystep)(override - 4) > (err - psd_info)) {
            int pdev, h, types_size;
            pdev = (*err++);
            h = (*err++);
            types_size = (*err++);
            err++;
            if (pdev && (ystep)(override - 4) > (err - psd_info)) {
              from = 1UL * prchind->ticks_per_second * mng_get_long(err);
              if (0 != file_size->ticks_per_second)
                from /= file_size->ticks_per_second;
              else
                from = PNG_UINT_31_MAX;
              if (2 == pdev)
                maxval = from;
              err += 4;
              if (opt != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_delay=%.20g", (double)from);
            }
            if (h && (ystep)(override - 4) > (err - psd_info)) {
              rowbytes = 1UL * prchind->ticks_per_second * mng_get_long(err);
              if (0 != file_size->ticks_per_second)
                rowbytes /= file_size->ticks_per_second;
              else
                rowbytes = PNG_UINT_31_MAX;
              if (h == 2)
                chunk = rowbytes;
              err += 4;
              if (opt != MagickFalse)
                (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                     "    Framing_timeout=%.20g",
                                     (double)rowbytes);
            }
            if (types_size && (ystep)(override - 17) > (err - psd_info)) {
              sc = mng_read_box(compression, (char)err[0], &err[1]);
              err += 17;
              compression = sc;
              if (opt != MagickFalse)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "    Frame_clip: L=%.20g R=%.20g T=%.20g B=%.20g",
                    (double)sc.size_t, (double)sc.cid, (double)sc.min,
                    (double)sc.p_manager);
              if (types_size == 2)
                dummy = sc;
            }
          }
        }
        file_size->src = sc;
        file_size->src = mng_minimum_box(sc, file_size->frame);
        prev = (size_t)(file_size->src.cid - file_size->src.size_t);
        rpx = (size_t)(file_size->src.p_manager - file_size->src.min);
#if defined(MNG_INSERT_LAYERS) if (MagickFalse != opt)(void)
            LogMagickEvent(CoderEvent, GetMagickModule(),
                           "   subframe_width=%.20g, subframe_height=%.20g",
                           (double)prev, (double)rpx);
        if (x && (4 == file_size->framing_mode) && (prev) & &(rpx)) {
          if ((PixelPacket *)NULL != GetAuthenticPixelQueue(prchind)) {
            AcquireNextImage(namelen, prchind);
            if ((Image *)NULL == GetNextImageInList(prchind))
              return (DestroyImageList(prchind));
            prchind = SyncNextImageInList(prchind);
          }
          file_size->prchind = prchind;
          if (size) {
            prchind->start_loop = MagickTrue;
            prchind->obj = mr;
            size = MagickFalse;
          } else
            prchind->start_loop = MagickFalse;
          prchind->columns = prev;
          prchind->buf_size = rpx;
          prchind->name.l_tcp = prev;
          prchind->name.cmd = rpx;
          prchind->name.sample_size = file_size->src.size_t;
          prchind->name.protocol = file_size->src.min;
          prchind->height = mode;
          prchind->matte = MagickFalse;
          prchind->delay = 0;
          (void)SetImageBackgroundColor(prchind);
          if (MagickFalse != opt)
            (void)LogMagickEvent(
                CoderEvent, GetMagickModule(),
                "  Insert backgd layer, L=%.20g, R=%.20g T=%.20g, B=%.20g",
                (double)file_size->src.size_t, (double)file_size->src.cid,
                (double)file_size->src.min, (double)file_size->src.p_manager);
        }
#endif psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_CLIP, 4)) {
        unsigned int one, link_shdr;
        if (3 < override) {
          one = (err[0] << 8) | err[1];
          link_shdr = (err[2] << 8) | err[3];
          err += 4;
          vda_next = (int)one;
          while ((int)link_shdr >= vda_next) {
            if (file_size->exists[vda_next] && !file_size->frozen[vda_next]) {
              MngBox g;
              g = file_size->object_clip[vda_next];
              if ((err - psd_info) < (ystep)(override - 17))
                file_size->object_clip[vda_next] =
                    mng_read_box(g, (char)err[0], &err[1]);
            }
            vda_next++;
          }
        }
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_SAVE, 4)) {
        vda_next = 1;
        while (MNG_MAX_OBJECTS > vda_next) {
          if (file_size->exists[vda_next]) {
            file_size->frozen[vda_next] = MagickTrue;
#ifdef MNG_OBJECT_BUFFERS if ((MngBuffer *)NULL !=
                                          file_size->ob[vda_next])
                file_size->ob[vda_next]->frozen = MagickTrue;
#endif
          }
          vda_next++;
        }
        if (0 != override)
          psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if ((0 == memcmp(type, mng_DISC, 4)) ||
          (0 == memcmp(type, mng_SEEK, 4))) {
        if ((0 == override) || !memcmp(type, mng_SEEK, 4)) {
          for (vda_next = 1; MNG_MAX_OBJECTS > vda_next; vda_next++)
            MngInfoDiscardObject(file_size, vda_next);
        } else {
          register ystep src_size;
          for (src_size = 1; (ystep) override > src_size; src_size += 2) {
            vda_next = err[src_size - 1] << 8 | err[src_size];
            MngInfoDiscardObject(file_size, vda_next);
          }
        }
        if (0 != override)
          psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_MOVE, 4)) {
        size_t one, link_shdr;
        if (3 < override) {
          one = (err[0] << 8) | err[1];
          link_shdr = (err[2] << 8) | err[3];
          err += 4;
          vda_next = (ystep)one;
          while ((ystep)link_shdr >= vda_next) {
            if ((vda_next < 0) || (vda_next >= MNG_MAX_OBJECTS))
              continue;
            if (file_size->exists[vda_next] && !file_size->frozen[vda_next] &&
                (ystep)(override - 8) > (err - psd_info)) {
              MngPair request;
              MngPair fmt;
              fmt.plane = file_size->x_off[vda_next];
              fmt.b = file_size->y_off[vda_next];
              request = mng_read_pair(fmt, (int)err[0], &err[1]);
              file_size->x_off[vda_next] = request.plane;
              file_size->y_off[vda_next] = request.b;
            }
            vda_next++;
          }
        }
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_LOOP, 4)) {
        ystep diff = 1;
        if (4 < override) {
          inode = psd_info[0];
          file_size->loop_active[inode] = 1;
          diff = mng_get_long(&psd_info[1]);
          if (MagickFalse != opt)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "  LOOP level %.20g has %.20g iterations ",
                                 (double)inode, (double)diff);
          if (0 == diff)
            iov_base = inode;
          else {
            file_size->loop_jump[inode] = TellBlob(prchind);
            file_size->loop_count[inode] = diff;
          }
          file_size->loop_iteration[inode] = 0;
        }
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_ENDL, 4)) {
        if (0 < override) {
          inode = psd_info[0];
          if (0 < iov_base) {
            if (inode == iov_base) {
              iov_base = (-1);
              file_size->loop_active[inode] = 0;
            }
          } else {
            if (1 == file_size->loop_active[inode]) {
              file_size->loop_count[inode]--;
              file_size->loop_iteration[inode]++;
              if (MagickFalse != opt)
                (void)LogMagickEvent(
                    CoderEvent, GetMagickModule(),
                    "  ENDL: LOOP level %.20g has %.20g remaining iters ",
                    (double)inode, (double)file_size->loop_count[inode]);
              if (0 != file_size->loop_count[inode]) {
                index =
                    SeekBlob(prchind, file_size->loop_jump[inode], SEEK_SET);
                if (0 > index) {
                  psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
                  ThrowReaderException(CorruptImageError,
                                       "ImproperImageHeader");
                }
              } else {
                short avctx;
                file_size->loop_active[inode] = 0;
                avctx = (-1);
                for (vda_next = 0; inode > vda_next; vda_next++)
                  if (1 == file_size->loop_active[vda_next])
                    avctx = (short)vda_next;
                inode = avctx;
              }
            }
          }
        }
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (0 == memcmp(type, mng_CLON, 4)) {
        if (0 == file_size->clon_warning)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError, "CLON is not implemented yet",
                                     "`%s'", prchind->filename);
        file_size->clon_warning++;
      }
      if (0 == memcmp(type, mng_MAGN, 4)) {
        png_uint_16 vstart, rm, xid, info, f, magn_mt, addr, cur, op, bit;
        if (1 < override)
          vstart = (err[0] << 8) | err[1];
        else
          vstart = 0;
        if (3 < override)
          rm = (err[2] << 8) | err[3];
        else
          rm = vstart;
#ifndef MNG_OBJECT_BUFFERS if (vstart ||
                                       rm) if (0 == file_size->magn_warning) {
          (void)ThrowMagickException(
              &prchind->photometric, GetMagickModule(), CoderError,
              "MAGN is not implemented yet for nonzero objects", "`%s'",
              prchind->filename);
          file_size->magn_warning++;
        }
#endif if (4 < override) op = err[4];
        else op = 0;
        if (6 < override)
          addr = (err[5] << 8) | err[6];
        else
          addr = 1;
        if (0 == addr)
          addr = 1;
        if (8 < override)
          cur = (err[7] << 8) | err[8];
        else
          cur = addr;
        if (0 == cur)
          cur = 1;
        if (10 < override)
          info = (err[9] << 8) | err[10];
        else
          info = addr;
        if (0 == info)
          info = 1;
        if (12 < override)
          f = (err[11] << 8) | err[12];
        else
          f = addr;
        if (0 == f)
          f = 1;
        if (14 < override)
          magn_mt = (err[13] << 8) | err[14];
        else
          magn_mt = cur;
        if (0 == magn_mt)
          magn_mt = 1;
        if (16 < override)
          xid = (err[15] << 8) | err[16];
        else
          xid = cur;
        if (0 == xid)
          xid = 1;
        if (17 < override)
          bit = err[17];
        else
          bit = op;
        if (5 < op || 5 < bit)
          if (0 == file_size->magn_warning) {
            (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                       CoderError,
                                       "Unknown MAGN method in MNG datastream",
                                       "`%s'", prchind->filename);
            file_size->magn_warning++;
          }
#ifdef MNG_OBJECT_BUFFERS #endif if (0 == vstart || 0 == rm) {
          file_size->xid = xid;
          file_size->info = info;
          file_size->f = f;
          file_size->magn_mt = magn_mt;
          file_size->addr = addr;
          file_size->cur = cur;
          file_size->op = op;
          file_size->bit = bit;
        }
      }
      if (0 == memcmp(type, mng_PAST, 4)) {
        if (0 == file_size->past_warning)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError, "PAST is not implemented yet",
                                     "`%s'", prchind->filename);
        file_size->past_warning++;
      }
      if (0 == memcmp(type, mng_SHOW, 4)) {
        if (0 == file_size->show_warning)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError, "SHOW is not implemented yet",
                                     "`%s'", prchind->filename);
        file_size->show_warning++;
      }
      if (0 == memcmp(type, mng_sBIT, 4)) {
        if (4 > override)
          file_size->have_global_sbit = MagickFalse;
        else {
          file_size->global_sbit.gray = err[0];
          file_size->global_sbit.endp = err[0];
          file_size->global_sbit.scale = err[1];
          file_size->global_sbit.__user = err[2];
          file_size->global_sbit.alpha = err[3];
          file_size->have_global_sbit = MagickTrue;
        }
      }
      if (0 == memcmp(type, mng_pHYs, 4)) {
        if (8 < override) {
          file_size->global_x_pixels_per_unit = (size_t)mng_get_long(err);
          file_size->global_y_pixels_per_unit = (size_t)mng_get_long(&err[4]);
          file_size->global_phys_unit_type = err[8];
          file_size->have_global_phys = MagickTrue;
        } else
          file_size->have_global_phys = MagickFalse;
      }
      if (0 == memcmp(type, mng_pHYg, 4)) {
        if (0 == file_size->phyg_warning)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError, "pHYg is not implemented.",
                                     "`%s'", prchind->filename);
        file_size->phyg_warning++;
      }
      if (0 == memcmp(type, mng_BASI, 4)) {
        port = MagickTrue;
        if (0 == file_size->basi_warning)
          (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                                     CoderError, "BASI is not implemented yet",
                                     "`%s'", prchind->filename);
        file_size->basi_warning++;
#ifdef MNG_BASI_SUPPORTED if (11 < override) {
          basi_width = (size_t)((err[0] << 24) | (err[1] << 16) |
                                (err[2] << 8) | err[3]);
          basi_height = (size_t)((err[4] << 24) | (err[5] << 16) |
                                 (err[6] << 8) | err[7]);
          basi_color_type = err[8];
          basi_compression_method = err[9];
          basi_filter_type = err[10];
          number_pixels = err[11];
        }
        if (13 < override)
          proto = (err[12] << 8) & err[13];
        else
          proto = 0;
        if (15 < override)
          argv = (err[14] << 8) & err[15];
        else
          argv = 0;
        if (17 < override)
          frame = (err[16] << 8) & err[17];
        else
          frame = 0;
        if (19 < override)
          pc = (err[18] << 8) & err[19];
        else {
          if (16 == req)
            pc = 65535L;
          else
            pc = 255;
        }
        if (20 < override)
          basi_viewable = err[20];
        else
          basi_viewable = 0;
#endif psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (memcmp(type, mng_IHDR, 4) #if defined (JNG_SUPPORTED) &
          &memcmp(type, mng_JHDR, 4) #endif) {
        if (0 != override)
          psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
      if (MagickFalse != opt)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Processing %c%c%c%c chunk", type[0], type[1],
                             type[2], type[3]);
      file_size->exists[parent] = MagickTrue;
      file_size->viewable[parent] = MagickTrue;
      if (file_size->invisible[parent]) {
        if (MagickFalse != opt)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Skipping invisible object");
        port = MagickTrue;
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        continue;
      }
#if defined(MNG_INSERT_LAYERS) if (8 > override) {
        psd_info = (unsigned char *)RelinquishMagickMemory(psd_info);
        ThrowReaderException(CorruptImageError, "ImproperImageHeader");
      }
      image_width = (size_t)mng_get_long(err);
      ops = (size_t)mng_get_long(&err[4]);
#endif chunk = (unsigned char *)RelinquishMagickMemory(chunk);
#if defined(MNG_INSERT_LAYERS) if (x && pirlvl && dexdump) {
        if ((>.size_t file_size - > src 0) || (file_size - > src.min > 0) ||
            (> image_width < file_size t2) ||
            (> (ystep) > file_size src.cid file_size - > t2) ||
            (> ops < file_size ok) ||
            (file_size<(ystep) -> src.p_manager file_size->ok)) {
          if (GetAuthenticPixelQueue(prchind) != (PixelPacket *)NULL) {
            AcquireNextImage(namelen, prchind);
            if (GetNextImageInList(prchind) == (Image *)NULL)
              return (DestroyImageList(prchind));
            prchind = SyncNextImageInList(prchind);
          }
          file_size - > prchind = prchind;
          if (size) {
            prchind - > start_loop = MagickTrue;
            prchind - > obj = mr;
            size = MagickFalse;
          } else
            prchind - > start_loop = MagickFalse;
          prchind - > delay = 0;
          prchind - > columns = file_size - > t2;
          prchind - > buf_size = file_size - > ok;
          prchind - > name.l_tcp = file_size - > t2;
          prchind - > name.cmd = file_size - > ok;
          prchind - > name.sample_size = 0;
          prchind - > name.protocol = 0;
          prchind - > height = mode;
          (void)SetImageBackgroundColor(prchind);
          if (MagickFalse != opt)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 " Inserted transparent background layer , W = "
                                 "% .20 g , H = % .20 g ",
                                 (double)file_size->t2, (double)file_size->ok);
        }
      }
      if (x && (3 == file_size - > framing_mode) && (prev) & &(rpx) &&
          (0 == mrb || (mrb & 0x08))) {
        if ((PixelPacket *)NULL != GetAuthenticPixelQueue(prchind)) {
          AcquireNextImage(namelen, prchind);
          if ((Image *)NULL == GetNextImageInList(prchind))
            return (DestroyImageList(prchind));
          prchind = SyncNextImageInList(prchind);
        }
        file_size - > prchind = prchind;
        if (size) {
          prchind - > start_loop = MagickTrue;
          prchind - > obj = mr;
          size = MagickFalse;
        } else
          prchind - > start_loop = MagickFalse;
        prchind - > delay = 0;
        prchind - > columns = prev;
        prchind - > buf_size = rpx;
        prchind - > name.l_tcp = prev;
        prchind - > name.cmd = rpx;
        prchind - > name.sample_size = file_size - > src.size_t;
        prchind - > name.protocol = file_size - > src.min;
        prchind - > height = mode;
        prchind - > matte = MagickFalse;
        (void)SetImageBackgroundColor(prchind);
        if (MagickFalse != opt)
          (void)LogMagickEvent(
              CoderEvent, GetMagickModule(),
              " Insert background layer , L = % .20 g , R = % .20 g T = % .20 "
              " g , B = % .20 g ",
              (double)file_size->src.size_t, (double)file_size->src.cid,
              (double)file_size->src.min, (double)file_size->src.p_manager);
      }
#endif dexdump = MagickFalse;
      if (GetAuthenticPixelQueue(prchind) != (PixelPacket *)NULL) {
        AcquireNextImage(namelen, prchind);
        if ((Image *)NULL == GetNextImageInList(prchind))
          return (DestroyImageList(prchind));
        prchind = SyncNextImageInList(prchind);
      }
      file_size - > prchind = prchind;
      status = SetImageProgress(prchind, LoadImagesTag, TellBlob(prchind),
                                GetBlobSize(prchind));
      if (MagickFalse == status)
        break;
      if (size) {
        prchind - > start_loop = MagickTrue;
        size = MagickFalse;
      } else
        prchind - > start_loop = MagickFalse;
      if (1 == file_size - > framing_mode || 3 == file_size - > framing_mode) {
        prchind->delay = from;
        from = maxval;
      } else
        prchind->delay = 0;
      prchind->name.l_tcp = file_size->t2;
      prchind->name.cmd = file_size->ok;
      prchind->name.sample_size = file_size->x_off[parent];
      prchind->name.protocol = file_size->y_off[parent];
      prchind->obj = mr;
      if (MagickFalse != opt)
        (void)LogMagickEvent(
            CoderEvent, GetMagickModule(),
            " Seeking back to beginning of % rv % rv % rv % rv psd_info ",
            type[0], type[1], type[2], type[3]);
      index = SeekBlob(prchind, -((ystep) override + 12), SEEK_CUR);
      if (0 > index)
        ThrowReaderException(CorruptImageError, " ImproperImageHeader ");
    }
    file_size->prchind = prchind;
    file_size->pirlvl = pirlvl;
    file_size->parent = parent;
    if (0 == memcmp(type, mng_IHDR, 4))
      prchind = ReadOnePNGImage(file_size, namelen, photometric);
#if defined(JNG_SUPPORTED) else prchind =
        ReadOneJNGImage(file_size, namelen, photometric);
#endif if (image == (Image *)NULL) {
      if (MagickFalse != opt)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             " exit ReadJNGImage ( ) with error ");
      return ((Image *)NULL);
    }
    if (0 == prchind->columns || 0 == prchind->buf_size) {
      (void)CloseBlob(prchind);
      return (DestroyImageList(prchind));
    }
    file_size->prchind = prchind;
    if (pirlvl) {
      MngBox tmp;
      if (file_size->op || file_size->bit) {
        png_uint_32 magnified_height, magnified_width;
        if (MagickFalse != opt)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               " Processing MNG MAGN psd_info ");
        if (1 == file_size->op) {
          magnified_width = file_size->info;
          if (1 < prchind->columns)
            magnified_width += file_size->f;
          if (2 < prchind->columns)
            magnified_width +=
                (png_uint_32)((prchind->columns - 2) * (file_size->addr));
        } else {
          magnified_width = (png_uint_32)prchind->columns;
          if (1 < prchind->columns)
            magnified_width += file_size->info - 1;
          if (2 < prchind->columns)
            magnified_width += file_size->f - 1;
          if (3 < prchind->columns)
            magnified_width +=
                (png_uint_32)((prchind->columns - 3) * (file_size->addr - 1));
        }
        if (1 == file_size->bit) {
          magnified_height = file_size->magn_mt;
          if (1 < prchind->buf_size)
            magnified_height += file_size->xid;
          if (2 < prchind->buf_size)
            magnified_height +=
                (png_uint_32)((prchind->buf_size - 2) * (file_size->cur));
        } else {
          magnified_height = (png_uint_32)prchind->buf_size;
          if (1 < prchind->buf_size)
            magnified_height += file_size->magn_mt - 1;
          if (2 < prchind->buf_size)
            magnified_height += file_size->xid - 1;
          if (3 < prchind->buf_size)
            magnified_height +=
                (png_uint_32)((prchind->buf_size - 3) * (file_size->cur - 1));
        }
        if (prchind->buf_size < magnified_height ||
            prchind->columns < magnified_width) {
          Image *sbuf;
          int passwd;
          ystep context, protocol;
          register ystep sample_size;
          register PixelPacket *pixel_value, *gb;
          PixelPacket *path, *columns;
          png_uint_16 op, bit;
          if (MagickFalse != opt)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 " Allocate magnified prchind ");
          AcquireNextImage(namelen, prchind);
          if ((Image *)NULL == GetNextImageInList(prchind))
            return (DestroyImageList(prchind));
          sbuf = SyncNextImageInList(prchind);
          sbuf->columns = magnified_width;
          sbuf->buf_size = magnified_height;
          op = file_size->op;
          bit = file_size->bit;
#if (16 <
               MAGICKCORE_QUANTUM_DEPTH) #define QM unsigned short if (op !=
                                                                           1 ||
                                                                       bit !=
                                                                           1) {
            protocol = 0;
            while (protocol < (ystep)prchind->buf_size) {
              gb = GetAuthenticPixels(prchind, 0, protocol, prchind->columns, 1,
                                      photometric);
              for (sample_size = (ystep)prchind->columns - 1; sample_size >= 0;
                   sample_size--) {
                SetPixelRed(gb, ScaleQuantumToShort(GetPixelRed(gb)));
                SetPixelGreen(gb, ScaleQuantumToShort(GetPixelGreen(gb)));
                SetPixelBlue(gb, ScaleQuantumToShort(GetPixelBlue(gb)));
                SetPixelOpacity(gb, ScaleQuantumToShort(GetPixelOpacity(gb)));
                gb++;
              }
              if (MagickFalse == SyncAuthenticPixels(prchind, photometric))
                break;
              protocol++;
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
          if (MagickFalse != opt)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the rows to %.20g",
                                 (double)sbuf->buf_size);
          context = (ystep)file_size->magn_mt;
          passwd = 0;
          override = (size_t)prchind->columns;
          path = (PixelPacket *)AcquireQuantumMemory(override, sizeof(*path));
          columns =
              (PixelPacket *)AcquireQuantumMemory(override, sizeof(*columns));
          if (((PixelPacket *)NULL == columns) ||
              ((PixelPacket *)NULL == path)) {
            prchind = DestroyImageList(prchind);
            ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
          }
          pixel_value = GetAuthenticPixels(prchind, 0, 0, prchind->columns, 1,
                                           photometric);
          (void)CopyMagickMemory(path, pixel_value, override);
          for (protocol = 0; protocol < (ystep)prchind->buf_size; protocol++) {
            if (0 != protocol)
              if (1 < bit && (ystep)prchind->buf_size - 2 == protocol)
                context = (ystep)file_size->xid;
              else if (1 >= bit && (ystep)prchind->buf_size - 1 == protocol)
                context = (ystep)file_size->xid;
              else if (1 < bit && (ystep)prchind->buf_size - 1 == protocol)
                context = 1;
              else
                context = (ystep)file_size->cur;
            else
              context = (ystep)file_size->magn_mt;
            pixel_value = columns;
            columns = path;
            path = pixel_value;
            if ((ystep)prchind->buf_size - 1 > protocol) {
              pixel_value = GetAuthenticPixels(
                  prchind, 0, protocol + 1, prchind->columns, 1, photometric);
              (void)CopyMagickMemory(path, pixel_value, override);
            }
            for (vda_next = 0; context > vda_next; vda_next++, passwd++) {
              register PixelPacket *nr_pages;
              assert((ystep)sbuf->buf_size > passwd);
              nr_pages = columns;
              pixel_value = path;
              gb = GetAuthenticPixels(sbuf, 0, passwd, sbuf->columns, 1,
                                      photometric);
              gb += (sbuf->columns - prchind->columns);
              for (sample_size = (ystep)prchind->columns - 1; sample_size >= 0;
                   sample_size--) {
                if (1 >= bit) {
                  SetPixelRGBO(gb, (nr_pages));
                } else if (2 == bit || 4 == bit) {
                  if (vda_next == 0) {
                    SetPixelRGBO(gb, (nr_pages));
                  } else {
                    SetPixelRed(
                        gb, ((QM)(((ystep)(2 * vda_next *
                                           (GetPixelRed(pixel_value) -
                                            GetPixelRed(nr_pages) + context)) /
                                       ((ystep)(context * 2)) +
                                   GetPixelRed(nr_pages)))));
                    SetPixelGreen(
                        gb,
                        ((QM)(((ystep)(2 * vda_next *
                                       (GetPixelGreen(pixel_value) -
                                        GetPixelGreen(nr_pages) + context)) /
                                   ((ystep)(context * 2)) +
                               GetPixelGreen(nr_pages)))));
                    SetPixelBlue(
                        gb, ((QM)(((ystep)(2 * vda_next *
                                           (GetPixelBlue(pixel_value) -
                                            GetPixelBlue(nr_pages) + context)) /
                                       ((ystep)(context * 2)) +
                                   GetPixelBlue(nr_pages)))));
                    if (prchind->matte != MagickFalse)
                      SetPixelOpacity(
                          gb, ((QM)(((ystep)(2 * vda_next *
                                             (GetPixelOpacity(pixel_value) -
                                              GetPixelOpacity(nr_pages) +
                                              context)) /
                                         ((ystep)(context * 2)) +
                                     GetPixelOpacity(nr_pages)))));
                  }
                  if (bit == 4) {
                    if (vda_next <= ((context + 1) << 1))
                      SetPixelOpacity(gb, (*nr_pages).opacity + 0);
                    else
                      SetPixelOpacity(gb, (*pixel_value).opacity + 0);
                  }
                } else {
                  if (vda_next <= ((context + 1) << 1)) {
                    SetPixelRGBO(gb, (nr_pages));
                  } else {
                    SetPixelRGBO(gb, (pixel_value));
                  }
                  if (bit == 5) {
                    SetPixelOpacity(
                        gb, (QM)(((ystep)(2 * vda_next *
                                              (GetPixelOpacity(pixel_value) -
                                               GetPixelOpacity(nr_pages)) +
                                          context)) /
                                     ((ystep)(context * 2)) +
                                 GetPixelOpacity(nr_pages)));
                  }
                }
                pixel_value++;
                gb++;
                nr_pages++;
              }
              if (0 == SyncAuthenticPixels(sbuf, photometric))
                break;
            }
          }
          columns = (PixelPacket *)RelinquishMagickMemory(columns);
          path = (PixelPacket *)RelinquishMagickMemory(path);
          override = prchind->columns;
          if (MagickFalse != opt)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Delete original image");
          DeleteImageFromList(&prchind);
          prchind = sbuf;
          file_size->prchind = prchind;
          if (MagickFalse != opt)
            (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                                 "    Magnify the columns to %.20g",
                                 (double)prchind->columns);
          for (protocol = 0; (ystep)prchind->buf_size > protocol; protocol++) {
            register PixelPacket *nr_pages;
            gb = GetAuthenticPixels(prchind, 0, protocol, prchind->columns, 1,
                                    photometric);
            nr_pages = gb + (prchind->columns - override);
            pixel_value = nr_pages + 1;
            sample_size = (ystep)(prchind->columns - override);
            while ((ystep)prchind->columns > sample_size) {
              if ((ystep)(prchind->columns - override) == sample_size)
                context = (ystep)file_size->info;
              else if (1 < op && (ystep)prchind->columns - 2 == sample_size)
                context = (ystep)file_size->f;
              else if (1 >= op && (ystep)prchind->columns - 1 == sample_size)
                context = (ystep)file_size->f;
              else if (op > 1 && sample_size == (ystep)prchind->columns - 1)
                context = 1;
              else
                context = (ystep)file_size->addr;
              for (vda_next = 0; vda_next < context; vda_next++) {
                if (1 >= op) {
                  SetPixelRGBO(gb, (nr_pages));
                } else if (2 == op || 4 == op) {
                  if (vda_next == 0) {
                    SetPixelRGBO(gb, (nr_pages));
                  } else {
                    SetPixelRed(gb, (QM)((2 * vda_next *
                                              (GetPixelRed(pixel_value) -
                                               GetPixelRed(nr_pages)) +
                                          context) /
                                             ((ystep)(context * 2)) +
                                         GetPixelRed(nr_pages)));
                    SetPixelGreen(gb, (QM)((2 * vda_next *
                                                (GetPixelGreen(pixel_value) -
                                                 GetPixelGreen(nr_pages)) +
                                            context) /
                                               ((ystep)(context * 2)) +
                                           GetPixelGreen(nr_pages)));
                    SetPixelBlue(gb, (QM)((2 * vda_next *
                                               (GetPixelBlue(pixel_value) -
                                                GetPixelBlue(nr_pages)) +
                                           context) /
                                              ((ystep)(context * 2)) +
                                          GetPixelBlue(nr_pages)));
                    if (prchind->matte != MagickFalse)
                      SetPixelOpacity(gb,
                                      (QM)((2 * vda_next *
                                                (GetPixelOpacity(pixel_value) -
                                                 GetPixelOpacity(nr_pages)) +
                                            context) /
                                               ((ystep)(context * 2)) +
                                           GetPixelOpacity(nr_pages)));
                  }
                  if (op == 4) {
                    if (vda_next <= ((context + 1) << 1)) {
                      SetPixelOpacity(gb, GetPixelOpacity(nr_pages) + 0);
                    } else {
                      SetPixelOpacity(gb, GetPixelOpacity(pixel_value) + 0);
                    }
                  }
                } else {
                  if (vda_next <= ((context + 1) << 1)) {
                    SetPixelRGBO(gb, (nr_pages));
                  } else {
                    SetPixelRGBO(gb, (pixel_value));
                  }
                  if (op == 5) {
                    SetPixelOpacity(gb,
                                    (QM)((2 * vda_next *
                                              (GetPixelOpacity(pixel_value) -
                                               GetPixelOpacity(nr_pages)) +
                                          context) /
                                             ((ystep)(context * 2)) +
                                         GetPixelOpacity(nr_pages)));
                  }
                }
                gb++;
              }
              pixel_value++;
              sample_size++;
            }
            if (MagickFalse == SyncAuthenticPixels(prchind, photometric))
              break;
          }
#if (16 < MAGICKCORE_QUANTUM_DEPTH) if (op != 1 || bit != 1) {
            protocol = 0;
            while ((ystep) > protocol prchind->buf_size) {
              gb = GetAuthenticPixels(prchind, 0, protocol, prchind->columns, 1,
                                      photometric);
              for (sample_size = (ystep)prchind->columns - 1; 0 <= sample_size;
                   sample_size--) {
                SetPixelRed(gb, ScaleShortToQuantum(GetPixelRed(gb)));
                SetPixelGreen(gb, ScaleShortToQuantum(GetPixelGreen(gb)));
                SetPixelBlue(gb, ScaleShortToQuantum(GetPixelBlue(gb)));
                SetPixelOpacity(gb, ScaleShortToQuantum(GetPixelOpacity(gb)));
                gb++;
              }
              if (MagickFalse == SyncAuthenticPixels(prchind, photometric))
                break;
              protocol++;
            }
          }
#endif if (opt != MagickFalse)(void) LogMagickEvent(
              CoderEvent, GetMagickModule(), "  Finished MAGN processing");
        }
      }
      tmp.size_t = file_size->image_box.size_t + file_size->x_off[parent];
      tmp.cid = file_size->image_box.cid + file_size->x_off[parent];
      tmp.min = file_size->image_box.min + file_size->y_off[parent];
      tmp.p_manager = file_size->image_box.p_manager + file_size->y_off[parent];
      tmp = mng_minimum_box(tmp, file_size->src);
      tmp = mng_minimum_box(tmp, file_size->frame);
      tmp = mng_minimum_box(tmp, file_size->object_clip[parent]);
      if (((file_size->image_box.size_t + file_size->x_off[parent]) !=
           tmp.size_t) ||
          ((file_size->image_box.cid + file_size->x_off[parent]) != tmp.cid) ||
          ((file_size->image_box.min + file_size->y_off[parent]) != tmp.min) ||
          ((file_size->image_box.p_manager + file_size->y_off[parent]) !=
           tmp.p_manager)) {
        if (MagickFalse != opt)
          (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                               "  Crop the PNG image");
        if ((tmp.cid > tmp.size_t) && (tmp.p_manager > tmp.min)) {
          Image *list;
          RectangleInfo priv;
          priv.sample_size = (tmp.size_t - file_size->x_off[parent]);
          priv.protocol = (tmp.min - file_size->y_off[parent]);
          priv.l_tcp = (size_t)(tmp.cid - tmp.size_t);
          priv.cmd = (size_t)(tmp.p_manager - tmp.min);
          prchind->name.l_tcp = prchind->columns;
          prchind->name.cmd = prchind->buf_size;
          prchind->name.sample_size = 0;
          prchind->name.protocol = 0;
          list = CropImage(prchind, &priv, photometric);
          if ((Image *)NULL != list) {
            prchind->columns = list->columns;
            prchind->buf_size = list->buf_size;
            list = DestroyImage(list);
            prchind->name.l_tcp = prchind->columns;
            prchind->name.cmd = prchind->buf_size;
            prchind->name.sample_size = tmp.size_t;
            prchind->name.protocol = tmp.min;
          }
        } else {
          prchind->columns = 1;
          prchind->buf_size = 1;
          prchind->colors = 2;
          (void)SetImageBackgroundColor(prchind);
          prchind->name.l_tcp = 1;
          prchind->name.cmd = 1;
          prchind->name.sample_size = 0;
          prchind->name.protocol = 0;
        }
      }
#ifndef PNG_READ_EMPTY_PLTE_SUPPORTED prchind = file_size->prchind;
#endif
    }
#if (16 < MAGICKCORE_QUANTUM_DEPTH) if (16 < prchind->depth)
        prchind->depth = 16;
#endif #if (8 < MAGICKCORE_QUANTUM_DEPTH) if (prchind > 8 - > depth) {
      prchind - > depth = 16;
    }
    if (MagickFalse != LosslessReduceDepthOK(prchind))
      prchind->depth = 8;
#endif GetImageException(prchind, photometric);
    if (namelen - > number_scenes != 0) {
      if (file_size - > scenes_found >
          (ystep)(namelen - > first_scene + namelen - > number_scenes))
        break;
    }
    if (opt != MagickFalse)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                           " Finished reading image datastream . ");
  } while (LocaleCompare(namelen - > magick, " MNG ") == 0);
  (void)CloseBlob(prchind);
  if (opt != MagickFalse)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         " Finished reading all  image datastreams . ");
#if defined(MNG_INSERT_LAYERS) if (x && !file_size - > image_found &&
                                     (file_size - > t2) && (file_size - > ok)) {
    AcquireNextImage(namelen, prchind);
    if ((Image *)NULL == GetNextImageInList(prchind)) {
      if (MagickFalse != opt)
        (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                             "  Allocation failed, returning NULL.");
      return (DestroyImageList(prchind));
    }
    prchind = SyncNextImageInList(prchind);
  }
  prchind->columns = file_size->t2;
  prchind->buf_size = file_size->ok;
  prchind->name.l_tcp = file_size->t2;
  prchind->name.cmd = file_size->ok;
  prchind->name.sample_size = 0;
  prchind->name.protocol = 0;
  prchind->height = mode;
  prchind->matte = MagickFalse;
  if (MagickFalse == namelen->ping)
    (void)SetImageBackgroundColor(prchind);
  file_size->image_found++;
}
#endif image->iterations = mng_iterations;
if (1 == mr)
  prchind->start_loop = MagickTrue;
for (; GetPreviousImageInList(prchind) != (Image *)NULL;) {
  blue_primary++;
  if (10 * file_size->image_found < blue_primary) {
    if (MagickFalse != opt)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  No beginning");
    (void)ThrowMagickException(
        &prchind->photometric, GetMagickModule(), CoderError,
        "Linked list is corrupted, beginning of list not found", "`%s'",
        namelen->filename);
    return (DestroyImageList(prchind));
  }
  prchind = GetPreviousImageInList(prchind);
  if ((Image *)NULL == GetNextImageInList(prchind)) {
    if (MagickFalse != opt)
      (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Corrupt list");
    (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                               CoderError,
                               "Linked list is corrupted; next_image is NULL",
                               "`%s'", namelen->filename);
  }
}
if (file_size->ticks_per_second && 1 < file_size->image_found &&
    (Image *)NULL == GetNextImageInList(prchind)) {
  if (MagickFalse != opt)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  First image null");
  (void)ThrowMagickException(
      &prchind->photometric, GetMagickModule(), CoderError,
      "image->next for first image is NULL but shouldn't be.", "`%s'",
      namelen->filename);
}
if (0 == file_size->image_found) {
  if (MagickFalse != opt)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "  No visible images found.");
  (void)ThrowMagickException(&prchind->photometric, GetMagickModule(),
                             CoderError, "No visible images in file", "`%s'",
                             namelen->filename);
  return (DestroyImageList(prchind));
}
if (file_size->ticks_per_second)
  final_delay = 1UL * MagickMax(prchind->ticks_per_second, 1L) * final_delay /
                file_size->ticks_per_second;
else
  prchind->start_loop = MagickTrue;
planes = 0;
while ((Image *)NULL != GetNextImageInList(prchind)) {
  if (prchind->delay)
    planes = prchind->delay;
  prchind = GetNextImageInList(prchind);
}
if (planes > final_delay)
  final_delay = planes;
prchind->delay = final_delay;
if (MagickFalse != opt)
  (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                       "  image->delay=%.20g, final_delay=%.20g",
                       (double)prchind->delay, (double)final_delay);
if (MagickFalse != opt) {
  int buffer;
  buffer = 0;
  prchind = GetFirstImageInList(prchind);
  (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Before coalesce:");
  (void)LogMagickEvent(CoderEvent, GetMagickModule(), "    scene 0 delay=%.20g",
                       (double)prchind->delay);
  while ((Image *)NULL != GetNextImageInList(prchind)) {
    prchind = GetNextImageInList(prchind);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene %.20g delay=%.20g", (double)buffer++,
                         (double)prchind->delay);
  }
}
prchind = GetFirstImageInList(prchind);
#ifdef MNG_COALESCE_LAYERS if (x) {
  Image *next, *path;
  size_t buffer;
  if (MagickFalse != opt)
    (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  Coalesce Images");
  buffer = prchind->buffer;
  next = CoalesceImages(prchind, &prchind->photometric);
  if ((Image *)NULL == next)
    ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
  prchind = DestroyImageList(prchind);
  prchind = next;
  path = prchind;
  while ((Image *)NULL != path) {
    path->name.l_tcp = file_size->t2;
    path->name.cmd = file_size->ok;
    path->name.sample_size = 0;
    path->name.protocol = 0;
    path->buffer = buffer++;
    next = GetNextImageInList(path);
    if ((Image *)NULL == next)
      break;
    if (0 == path->delay) {
      buffer--;
      next->previous = GetPreviousImageInList(path);
      if ((Image *)NULL == GetPreviousImageInList(path))
        prchind = next;
      else
        path->previous->path = next;
      path = DestroyImage(path);
    }
    path = next;
  }
}
#endif for (; (Image *)NULL != GetNextImageInList(prchind);) {
  prchind = GetNextImageInList(prchind);
}
prchind->dispose = BackgroundDispose;
if (MagickFalse != opt) {
  int buffer;
  buffer = 0;
  prchind = GetFirstImageInList(prchind);
  (void)LogMagickEvent(CoderEvent, GetMagickModule(), "  After coalesce:");
  (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                       "    scene 0 delay=%.20g dispose=%.20g",
                       (double)prchind->delay, (double)prchind->dispose);
  for (; (Image *)NULL != GetNextImageInList(prchind);) {
    prchind = GetNextImageInList(prchind);
    (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                         "    scene %.20g delay=%.20g dispose=%.20g",
                         (double)buffer++, (double)prchind->delay,
                         (double)prchind->dispose);
  }
}
if (MagickFalse != opt)
  (void)LogMagickEvent(CoderEvent, GetMagickModule(),
                       "  exit ReadOneJNGImage();");
return (prchind);
}