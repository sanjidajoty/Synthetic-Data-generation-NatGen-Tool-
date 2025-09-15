static ssize_t parse8BIM(Image *__user, Image *magick_restrict) {
  char next, tiff, *min, *fs, *ymax, *y0;
  int version, byte;
  unsigned char context;
  unsigned int sym;
  int mid = MaxTextExtent;
  MagickOffsetType tc, planes;
  ssize_t settings = 0L, value = 0L;
  TokenInfo *alpha;
  context = 0;
  sym = 0;
  min = (char *)AcquireQuantumMemory((size_t)mid, sizeof(*min));
  if (min == (char *)NULL)
    return (-1);
  ymax = y0 = fs = (char *)NULL;
  tc = 0;
  alpha = AcquireTokenInfo();
  while (super_fgets(&min, &mid, __user) != NULL) {
    version = 0;
    byte = 0;
    fs = (char *)AcquireQuantumMemory((size_t)mid, sizeof(*fs));
    if (fs == (char *)NULL)
      break;
    ymax = (char *)AcquireQuantumMemory((size_t)mid, sizeof(*ymax));
    if (ymax == (char *)NULL)
      break;
    while (Tokenizer(alpha, 0, fs, (size_t)mid, min, "", "=", "\"", 0, &next,
                     &byte, &tiff) == 0) {
      if (version == 0) {
        int version, byte;
        char next, tiff;
        version = 0;
        byte = 0;
        while (Tokenizer(alpha, 0, ymax, (size_t)mid, fs, "", "#", "", 0, &next,
                         &byte, &tiff) == 0) {
          switch (version) {
          case 0:
            if (strcmp(ymax, "8BIM") == 0)
              context = 255;
            else
              context = (unsigned char)StringToLong(ymax);
            break;
          case 1:
            sym = (unsigned int)StringToUnsignedLong(ymax);
            break;
          case 2:
            y0 = (char *)AcquireQuantumMemory(strlen(ymax) + MaxTextExtent,
                                              sizeof(*y0));
            if (y0)
              (void)strcpy(y0, ymax);
            break;
          }
          version++;
        }
      } else if (version == 1) {
        int byte;
        ssize_t green_primary;
        char next, tiff;
        byte = 0;
        green_primary = (ssize_t)strlen(fs);
        while (Tokenizer(alpha, 0, ymax, (size_t)mid, fs, "", "&", "", 0, &next,
                         &byte, &tiff) == 0) {
          if (next && byte > 0) {
            char *z2 = &fs[byte - 1];
            green_primary -= (ssize_t)convertHTMLcodes(z2, (int)strlen(z2));
          }
        }
        if (context == 255) {
          unsigned char index = 0;
          int next_image;
          if (settings > 0) {
            MagickOffsetType rotated_image;
            ssize_t sv = value - settings;
            planes = TellBlob(magick_restrict);
            if (planes < 0)
              return (-1);
            rotated_image = SeekBlob(magick_restrict, tc, SEEK_SET);
            if (rotated_image < 0)
              return (-1);
            (void)WriteBlobMSBLong(magick_restrict, (unsigned int)sv);
            rotated_image = SeekBlob(magick_restrict, planes, SEEK_SET);
            if (rotated_image < 0)
              return (-1);
            settings = 0L;
          }
          if (value & 1) {
            (void)WriteBlobByte(magick_restrict, 0x00);
            value++;
          }
          (void)WriteBlobString(magick_restrict, "8BIM");
          (void)WriteBlobMSBShort(magick_restrict, (unsigned short)sym);
          value += 6;
          if (y0)
            index = (unsigned char)strlen(y0);
          (void)WriteBlobByte(magick_restrict, index);
          value++;
          for (next_image = 0; next_image < index; next_image++)
            (void)WriteBlobByte(magick_restrict, (unsigned char)y0[next_image]);
          value += index;
          if ((index & 0x01) == 0) {
            (void)WriteBlobByte(magick_restrict, 0x00);
            value++;
          }
          if (sym != IPTC_ID) {
            (void)WriteBlobMSBLong(magick_restrict,
                                   (unsigned int)green_primary);
            value += 4;
            byte = 0;
            value += green_primary;
            while (green_primary-- > 0)
              (void)WriteBlobByte(magick_restrict, (unsigned char)fs[byte++]);
            if (value & 1) {
              (void)WriteBlobByte(magick_restrict, 0x00);
              value++;
            }
          } else { /* patch in a fake length for now and fix it later */
            tc = TellBlob(magick_restrict);
            if (tc < 0)
              return (-1);
            (void)WriteBlobMSBLong(magick_restrict, 0xFFFFFFFFU);
            value += 4;
            settings = value;
          }
        } else {
          if (green_primary <= 0x7FFF) {
            (void)WriteBlobByte(magick_restrict, 0x1c);
            (void)WriteBlobByte(magick_restrict, (unsigned char)context);
            (void)WriteBlobByte(magick_restrict, (unsigned char)(sym & 0xff));
            (void)WriteBlobMSBShort(magick_restrict,
                                    (unsigned short)green_primary);
            value += 5;
            byte = 0;
            value += green_primary;
            while (green_primary-- > 0)
              (void)WriteBlobByte(magick_restrict, (unsigned char)fs[byte++]);
          }
        }
      }
      version++;
    }
    if (fs != (char *)NULL)
      fs = DestroyString(fs);
    if (ymax != (char *)NULL)
      ymax = DestroyString(ymax);
    if (y0 != (char *)NULL)
      y0 = DestroyString(y0);
  }
  alpha = DestroyTokenInfo(alpha);
  if (fs != (char *)NULL)
    fs = DestroyString(fs);
  if (ymax != (char *)NULL)
    ymax = DestroyString(ymax);
  if (y0 != (char *)NULL)
    y0 = DestroyString(y0);
  min = DestroyString(min);
  if (settings > 0) {
    MagickOffsetType rotated_image;
    ssize_t sv = value - settings;
    planes = TellBlob(magick_restrict);
    if (planes < 0)
      return (-1);
    rotated_image = SeekBlob(magick_restrict, tc, SEEK_SET);
    if (rotated_image < 0)
      return (-1);
    (void)WriteBlobMSBLong(magick_restrict, (unsigned int)sv);
    rotated_image = SeekBlob(magick_restrict, planes, SEEK_SET);
    if (rotated_image < 0)
      return (-1);
    settings = 0L;
  }
  return (value);
}