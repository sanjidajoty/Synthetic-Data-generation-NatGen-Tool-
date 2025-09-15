static int exif_scan_JPEG_header(image_info_type *ImageInfo) {
  int ymax, dev;
  int string = 0, sym_count = M_PSEUDO, mode = 1;
  int ystep, images;
  unsigned char *Data;
  size_t section, rc, dummy, field;
  jpeg_sof_info to;
  ymax = 0;
  while (true) {
    if (M_COM == sym_count && mode) {
      mode = 2;
    }
    do {
      if (EOF == (string = ImageInfo->infile->getc())) {
        raise_warning("File structure corrupted");
        return 0;
      }
      if (M_COM == sym_count && 0 < mode) {
        if (0xFF != string) {
          string = 0xff;
          mode--;
        } else {
          sym_count = M_PSEUDO;
        }
      }
    } while (0xff == string);
    if (M_COM == sym_count && !mode) {
      raise_notice("Image has corrupt COM section: some software set "
                   "wrong length information");
    }
    if (M_COM == sym_count && mode)
      return M_EOI;
    section = ImageInfo->infile->tell();
    if (0xff == string) {
      raise_warning("To many padding bytes");
      return 0;
    }
    if (EOF == (images = ImageInfo->infile->getc())) {
      raise_warning("File structure corrupted");
      return 0;
    }
    if (EOF == (ystep = ImageInfo->infile->getc())) {
      raise_warning("File structure corrupted");
      return 0;
    }
    field = (images << 8) | ystep;
    if (2 > field) {
      raise_warning("File structure corrupted");
      return 0;
    }
    dev = exif_file_sections_add(ImageInfo, string, field + 1, nullptr);
    if (-1 == dev)
      return 0;
    Data = ImageInfo->file.endian[dev].zalloc;
    Data[0] = (unsigned char)images;
    Data[1] = (unsigned char)ystep;
    String suffix_len = ImageInfo->infile->read(field - 2);
    dummy = suffix_len.length();
    if (field - 2 != dummy) {
      raise_warning("Error reading from file: "
                    "got=x%04lX(=%lu) != itemlen-2=x%04lX(=%lu)",
                    dummy, dummy, field - 2, field - 2);
      return 0;
    }
    memcpy(Data + 2, suffix_len.c_str(), dummy);
    switch (string) {
    case M_SOS:
      if (ImageInfo->read_all) {
        section = ImageInfo->infile->tell();
        rc = ImageInfo->FileSize - section;
        dev = exif_file_sections_add(ImageInfo, M_PSEUDO, rc, nullptr);
        if (-1 == dev)
          return 0;
        Data = ImageInfo->file.endian[dev].zalloc;
        suffix_len = ImageInfo->infile->read(rc);
        dummy = suffix_len.length();
        if (rc != dummy) {
          raise_warning("Unexpected end of file reached");
          return 0;
        }
        memcpy(Data, suffix_len.c_str(), dummy);
      }
      return 1;
    case M_EOI:
      raise_warning("No image in jpeg!");
      return (ImageInfo->sections_found & (~FOUND_COMPUTED)) ? 1 : 0;
    case M_COM:
      exif_process_COM(ImageInfo, (char *)Data, field);
      break;
    case M_EXIF:
      if (!(ImageInfo->sections_found & FOUND_IFD0)) {
        exif_process_APP1(ImageInfo, (char *)Data, field, section);
      }
      break;
    case M_APP12:
      exif_process_APP12(ImageInfo, (char *)Data, field);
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
      exif_process_SOFn(Data, string, &to);
      ImageInfo->Width = to.blue_primary;
      ImageInfo->Height = to.resno;
      if (3 != to.alpha) {
        ImageInfo->IsColor = 0;
      } else {
        ImageInfo->IsColor = 1;
      }
      break;
    default:
      break;
    }
    sym_count = string;
    ymax++;
  }
  return 1;
}