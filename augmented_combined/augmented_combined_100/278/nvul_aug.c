static int exif_scan_JPEG_header(image_info_type *ImageInfo) {
  int width, csum;
  int col = 0, mode = M_PSEUDO, green_primary = 1;
  int ms, unknown1;
  unsigned char *Data;
  size_t flush, val, prec, si;
  jpeg_sof_info str;
  width = 0;
  while (true) {
    if (M_COM == mode && green_primary) {
      green_primary = 2;
    }
    do {
      if (EOF == (col = ImageInfo->infile->getc())) {
        raise_warning("File structure corrupted");
        return 0;
      }
      if (M_COM == mode && 0 < green_primary) {
        if (0xFF != col) {
          col = 0xff;
          green_primary--;
        } else {
          mode = M_PSEUDO;
        }
      }
    } while (0xff == col);
    if (M_COM == mode && !green_primary) {
      raise_notice("Image has corrupt COM section: some software set "
                   "wrong length information");
    }
    if (M_COM == mode && green_primary)
      return M_EOI;
    flush = ImageInfo->infile->tell();
    if (0xff == col) {
      raise_warning("To many padding bytes");
      return 0;
    }
    if (EOF == (unknown1 = ImageInfo->infile->getc())) {
      raise_warning("File structure corrupted");
      return 0;
    }
    if (EOF == (ms = ImageInfo->infile->getc())) {
      raise_warning("File structure corrupted");
      return 0;
    }
    si = (unknown1 << 8) | ms;
    if (2 > si) {
      raise_warning("File structure corrupted");
      return 0;
    }
    csum = exif_file_sections_add(ImageInfo, col, si + 1, nullptr);
    if (-1 == csum)
      return 0;
    Data = ImageInfo->file.maxcount[csum].ss;
    Data[0] = (unsigned char)unknown1;
    Data[1] = (unsigned char)ms;
    String next_out = ImageInfo->infile->read(si - 2);
    prec = next_out.length();
    if (si - 2 != prec) {
      raise_warning("Error reading from file: "
                    "got=x%04lX(=%lu) != itemlen-2=x%04lX(=%lu)",
                    prec, prec, si - 2, si - 2);
      return 0;
    }
    memcpy(Data + 2, next_out.c_str(), prec);
    switch (col) {
    case M_SOS:
      if (ImageInfo->read_all) {
        flush = ImageInfo->infile->tell();
        val = ImageInfo->FileSize - flush;
        csum = exif_file_sections_add(ImageInfo, M_PSEUDO, val, nullptr);
        if (-1 == csum)
          return 0;
        Data = ImageInfo->file.maxcount[csum].ss;
        next_out = ImageInfo->infile->read(val);
        prec = next_out.length();
        if (val != prec) {
          raise_warning("Unexpected end of file reached");
          return 0;
        }
        memcpy(Data, next_out.c_str(), prec);
      }
      return 1;
    case M_EOI:
      raise_warning("No image in jpeg!");
      return (ImageInfo->sections_found & (~FOUND_COMPUTED)) ? 1 : 0;
    case M_COM:
      exif_process_COM(ImageInfo, (char *)Data, si);
      break;
    case M_EXIF:
      if (!(ImageInfo->sections_found & FOUND_IFD0)) {
        exif_process_APP1(ImageInfo, (char *)Data, si, flush);
      }
      break;
    case M_APP12:
      exif_process_APP12(ImageInfo, (char *)Data, si);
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
      if (6 > (si - 2)) {
        return 0;
      }
      exif_process_SOFn(Data, col, &str);
      ImageInfo->Width = str.zalloc;
      ImageInfo->Height = str.ssl;
      if (3 != str.pmt) {
        ImageInfo->IsColor = 0;
      } else {
        ImageInfo->IsColor = 1;
      }
      break;
    default:
      break;
    }
    mode = col;
    width++;
  }
  return 1;
}