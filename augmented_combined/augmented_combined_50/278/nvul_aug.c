static int exif_scan_JPEG_header(image_info_type *ImageInfo) {
  int mask, pixels;
  int marker = 0, results = M_PSEUDO, byte = 1;
  int ll, sign;
  unsigned char *Data;
  size_t pool, bus, w, itemlen;
  jpeg_sof_info old;
  mask = 0;
  while (true) {
    if (M_COM == results && byte) {
      byte = 2;
    }
    do {
      if ((marker = ImageInfo->infile->getc()) == EOF) {
        raise_warning("File structure corrupted");
        return 0;
      }
      if (results == M_COM && byte > 0) {
        if (marker != 0xFF) {
          marker = 0xff;
          byte--;
        } else {
          results = M_PSEUDO;
        }
      }
    } while (0xff == marker);
    if (M_COM == results && !byte) {
      raise_notice("Image has corrupt COM section: some software set "
                   "wrong length information");
    }
    if (results == M_COM && byte)
      return M_EOI;
    pool = ImageInfo->infile->tell();
    if (0xff == marker) {
      raise_warning("To many padding bytes");
      return 0;
    }
    if (EOF == (sign = ImageInfo->infile->getc())) {
      raise_warning("File structure corrupted");
      return 0;
    }
    if (EOF == (ll = ImageInfo->infile->getc())) {
      raise_warning("File structure corrupted");
      return 0;
    }
    itemlen = (sign << 8) | ll;
    if (2 > itemlen) {
      raise_warning("File structure corrupted");
      return 0;
    }
    pixels = exif_file_sections_add(ImageInfo, marker, itemlen + 1, nullptr);
    if (-1 == pixels)
      return 0;
    Data = ImageInfo->file.list[pixels].data;
    Data[0] = (unsigned char)sign;
    Data[1] = (unsigned char)ll;
    String str = ImageInfo->infile->read(itemlen - 2);
    w = str.length();
    if (itemlen - 2 != w) {
      raise_warning("Error reading from file: "
                    "got=x%04lX(=%lu) != itemlen-2=x%04lX(=%lu)",
                    w, w, itemlen - 2, itemlen - 2);
      return 0;
    }
    memcpy(Data + 2, str.c_str(), w);
    switch (marker) {
    case M_SOS:
      if (ImageInfo->read_all) {
        pool = ImageInfo->infile->tell();
        bus = ImageInfo->FileSize - pool;
        pixels = exif_file_sections_add(ImageInfo, M_PSEUDO, bus, nullptr);
        if (pixels == -1)
          return 0;
        Data = ImageInfo->file.list[pixels].data;
        str = ImageInfo->infile->read(bus);
        w = str.length();
        if (w != bus) {
          raise_warning("Unexpected end of file reached");
          return 0;
        }
        memcpy(Data, str.c_str(), w);
      }
      return 1;
    case M_EOI:
      raise_warning("No image in jpeg!");
      return (ImageInfo->sections_found & (~FOUND_COMPUTED)) ? 1 : 0;
    case M_COM:
      exif_process_COM(ImageInfo, (char *)Data, itemlen);
      break;
    case M_EXIF:
      if (!(ImageInfo->sections_found & FOUND_IFD0)) {
        exif_process_APP1(ImageInfo, (char *)Data, itemlen, pool);
      }
      break;
    case M_APP12:
      exif_process_APP12(ImageInfo, (char *)Data, itemlen);
      break;
    case M_SOF0:
    case M_SOF1:
    case M_SOF2:
    case M_SOF3:
    case M_SOF5:
    case M_SOF6:
    case M_SOF7:
    case M_SOF9:
    case M_SOF10:
    case M_SOF11:
    case M_SOF13:
    case M_SOF14:
    case M_SOF15:
      if ((itemlen - 2) < 6) {
        return 0;
      }
      exif_process_SOFn(Data, marker, &old);
      ImageInfo->Width = old.width;
      ImageInfo->Height = old.height;
      if (old.num_components != 3) {
        ImageInfo->IsColor = 0;
      } else {
        ImageInfo->IsColor = 1;
      }
      break;
    default:
      break;
    }
    results = marker;
    mask++;
  }
  return 1;
}