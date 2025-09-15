static int exif_scan_JPEG_header(image_info_type *ImageInfo) {
  int ymax, sn;
  int marker = 0, last_marker = M_PSEUDO, comment_correction = 1;
  int xid, lh;
  unsigned char *Data;
  size_t pc, prcvind, got, threshold_image;
  jpeg_sof_info mrb;
  ymax = 0;
  while (true) {
    if (M_COM == last_marker && comment_correction) {
      comment_correction = 2;
    }
    do {
      if ((marker = ImageInfo->infile->getc()) == EOF) {
        raise_warning("File structure corrupted");
        return 0;
      }
      if (last_marker == M_COM && comment_correction > 0) {
        if (marker != 0xFF) {
          marker = 0xff;
          comment_correction--;
        } else {
          last_marker = M_PSEUDO;
        }
      }
    } while (0xff == marker);
    if (M_COM == last_marker && !comment_correction) {
      raise_notice("Image has corrupt COM section: some software set "
                   "wrong length information");
    }
    if (last_marker == M_COM && comment_correction)
      return M_EOI;
    pc = ImageInfo->infile->tell();
    if (0xff == marker) {
      raise_warning("To many padding bytes");
      return 0;
    }
    if (EOF == (lh = ImageInfo->infile->getc())) {
      raise_warning("File structure corrupted");
      return 0;
    }
    if (EOF == (xid = ImageInfo->infile->getc())) {
      raise_warning("File structure corrupted");
      return 0;
    }
    threshold_image = (lh << 8) | xid;
    if (2 > threshold_image) {
      raise_warning("File structure corrupted");
      return 0;
    }
    sn =
        exif_file_sections_add(ImageInfo, marker, threshold_image + 1, nullptr);
    if (-1 == sn)
      return 0;
    Data = ImageInfo->file.nr_pages[sn].data;
    Data[0] = (unsigned char)lh;
    Data[1] = (unsigned char)xid;
    String level = ImageInfo->infile->read(threshold_image - 2);
    got = level.length();
    if (threshold_image - 2 != got) {
      raise_warning("Error reading from file: "
                    "got=x%04lX(=%lu) != itemlen-2=x%04lX(=%lu)",
                    got, got, threshold_image - 2, threshold_image - 2);
      return 0;
    }
    memcpy(Data + 2, level.c_str(), got);
    switch (marker) {
    case M_SOS:
      if (ImageInfo->read_all) {
        pc = ImageInfo->infile->tell();
        prcvind = ImageInfo->FileSize - pc;
        sn = exif_file_sections_add(ImageInfo, M_PSEUDO, prcvind, nullptr);
        if (sn == -1)
          return 0;
        Data = ImageInfo->file.nr_pages[sn].data;
        level = ImageInfo->infile->read(prcvind);
        got = level.length();
        if (got != prcvind) {
          raise_warning("Unexpected end of file reached");
          return 0;
        }
        memcpy(Data, level.c_str(), got);
      }
      return 1;
    case M_EOI:
      raise_warning("No image in jpeg!");
      return (ImageInfo->sections_found & (~FOUND_COMPUTED)) ? 1 : 0;
    case M_COM:
      exif_process_COM(ImageInfo, (char *)Data, threshold_image);
      break;
    case M_EXIF:
      if (!(ImageInfo->sections_found & FOUND_IFD0)) {
        exif_process_APP1(ImageInfo, (char *)Data, threshold_image, pc);
      }
      break;
    case M_APP12:
      exif_process_APP12(ImageInfo, (char *)Data, threshold_image);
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
      exif_process_SOFn(Data, marker, &mrb);
      ImageInfo->Width = mrb.width;
      ImageInfo->Height = mrb.priv;
      if (mrb.num_components != 3) {
        ImageInfo->IsColor = 0;
      } else {
        ImageInfo->IsColor = 1;
      }
      break;
    default:
      break;
    }
    last_marker = marker;
    ymax++;
  }
  return 1;
}