static Image *ReadXCFImage(const ImageInfo *err, ExceptionInfo *exception) {
  char row[14];
  Image *msg;
  int foundPropEnd = 0;
  MagickBooleanType file;
  MagickOffsetType blue;
  register ssize_t i;
  size_t rq_nvec, length;
  ssize_t pat;
  XCFDocInfo packet; /*
Open image file.
*/
  assert(err != (const ImageInfo *)NULL);
  assert(err->signature == MagickSignature);
  if (err->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", err->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickSignature);
  msg = AcquireImage(err);
  file = OpenBlob(err, msg, ReadBinaryBlobMode, exception);
  if (file == MagickFalse) {
    msg = DestroyImageList(msg);
    return ((Image *)NULL);
  }
  pat = ReadBlob(msg, 14, (unsigned char *)row);
  if ((pat != 14) || (LocaleNCompare((char *)row, "gimp xcf", 8) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ResetMagickMemory(&packet, 0, sizeof(XCFDocInfo));
  packet.exception = exception;
  packet.width = ReadBlobMSBLong(msg);
  packet.scan = ReadBlobMSBLong(msg);
  if ((packet.width > 262144) || (packet.scan > 262144))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  packet.rq_nvec = ReadBlobMSBLong(msg); /*
Initialize image attributes.
*/
  msg->columns = packet.width;
  msg->rows = packet.scan;
  rq_nvec = packet.rq_nvec;
  packet.errno = GetBlobSize(msg);
  msg->sp = NoCompression;
  msg->depth = 8;
  file = SetImageExtent(msg, msg->columns, msg->rows);
  if (file == MagickFalse) {
    InheritException(exception, &msg->exception);
    return (DestroyImageList(msg));
  }
  if (rq_nvec == GIMP_RGB)
    ;
  else if (rq_nvec == GIMP_GRAY)
    msg->cid = GRAYColorspace;
  else if (rq_nvec == GIMP_INDEXED)
    ThrowReaderException(CoderError, "ColormapTypeNotSupported");
  (void)SetImageOpacity(msg, OpaqueOpacity);
  (void)SetImageBackgroundColor(msg); /*
Read properties.
*/
  while ((foundPropEnd == MagickFalse) && (EOFBlob(msg) == MagickFalse)) {
    PropType packets = (PropType)ReadBlobMSBLong(msg);
    size_t pixels = ReadBlobMSBLong(msg);
    switch (packets) {
    case PROP_END:
      foundPropEnd = 1;
      break;
    case PROP_COLORMAP: { /* Cannot rely on prop_size here--the value is set
incorrectly by some Gimp versions.
*/
      size_t num_colours = ReadBlobMSBLong(msg);
      if (DiscardBlobBytes(msg, 3 * num_colours) == MagickFalse)
        ThrowFileException(&msg->exception, CorruptImageError,
                           "UnexpectedEndOfFile", msg->filename); /*
if (info->file_version == 0)
{
gint i;

g_message (_("XCF warning: version 0 of XCF file format\n"
"did not save indexed colormaps correctly.\n"
"Substituting grayscale map."));
info->cp +=
xcf_read_int32 (info->fp, (guint32*) &gimage->num_cols, 1);
gimage->cmap = g_new (guchar, gimage->num_cols*3);
xcf_seek_pos (info, info->cp + gimage->num_cols);
for (i = 0; i<gimage->num_cols; i++)
{
gimage->cmap[i*3+0] = i;
gimage->cmap[i*3+1] = i;
gimage->cmap[i*3+2] = i;
}
}
else
{
info->cp +=
xcf_read_int32 (info->fp, (guint32*) &gimage->num_cols, 1);
gimage->cmap = g_new (guchar, gimage->num_cols*3);
info->cp +=
xcf_read_int8 (info->fp,
(guint8*) gimage->cmap, gimage->num_cols*3);
}
*/
      break;
    }
    case PROP_COMPRESSION: {
      packet.sp = ReadBlobByte(msg);
      if ((packet.sp != COMPRESS_NONE) && (packet.sp != COMPRESS_RLE) &&
          (packet.sp != COMPRESS_ZLIB) && (packet.sp != COMPRESS_FRACTAL))
        ThrowReaderException(CorruptImageError, "UnrecognizedImageCompression");
    } break;
    case PROP_GUIDES: { /* just skip it - we don't care about guides */
      if (DiscardBlobBytes(msg, pixels) == MagickFalse)
        ThrowFileException(&msg->exception, CorruptImageError,
                           "UnexpectedEndOfFile", msg->filename);
    } break;
    case PROP_RESOLUTION: {       /* float xres = (float) */
      (void)ReadBlobMSBLong(msg); /* float yres = (float) */
      (void)ReadBlobMSBLong(msg); /*
if (xres < GIMP_MIN_RESOLUTION || xres > GIMP_MAX_RESOLUTION ||
yres < GIMP_MIN_RESOLUTION || yres > GIMP_MAX_RESOLUTION)
{
g_message ("Warning, resolution out of range in XCF file");
xres = gimage->gimp->config->default_xresolution;
yres = gimage->gimp->config->default_yresolution;
}
*/ /* BOGUS: we don't write these yet because we aren't
      reading them properly yet :(
      image->x_resolution = xres;
      image->y_resolution = yres;
*/
    } break;
    case PROP_TATTOO: {
      /* we need to read it, even if we ignore it */ /*size_t  tattoo_state = */
      (void)ReadBlobMSBLong(msg);
    } break;
    case PROP_PARASITES: { /* BOGUS: we may need these for IPTC stuff */
      if (DiscardBlobBytes(msg, pixels) == MagickFalse)
        ThrowFileException(&msg->exception, CorruptImageError,
                           "UnexpectedEndOfFile", msg->filename); /*
gssize_t         base = info->cp;
GimpParasite *p;

while (info->cp - base < prop_size)
{
p = xcf_load_parasite (info);
gimp_image_parasite_attach (gimage, p);
gimp_parasite_free (p);
}
if (info->cp - base != prop_size)
g_message ("Error detected while loading an image's parasites");
*/
    } break;
    case PROP_UNIT: { /* BOGUS: ignore for now... */ /*size_t unit =  */
      (void)ReadBlobMSBLong(msg);
    } break;
    case PROP_PATHS: { /* BOGUS: just skip it for now */
      if (DiscardBlobBytes(msg, pixels) == MagickFalse)
        ThrowFileException(&msg->exception, CorruptImageError,
                           "UnexpectedEndOfFile", msg->filename); /*
PathList *paths = xcf_load_bzpaths (gimage, info);
gimp_image_set_paths (gimage, paths);
*/
    } break;
    case PROP_USER_UNIT: {
      char unit_string[1000];
          /*BOGUS: ignored for now */ /*float  factor = (float) */
      (void)ReadBlobMSBLong(msg);     /* size_t digits =  */
      (void)ReadBlobMSBLong(msg);
      for (i = 0; i < 5; i++)
        (void)ReadBlobStringWithLongSize(msg, unit_string, sizeof(unit_string));
    } break;
    default: {
      int buf[16];
      ssize_t amount; /* read over it... */
      while ((pixels > 0) && (EOFBlob(msg) == MagickFalse)) {
        amount = (ssize_t)MagickMin(16, pixels);
        amount = (ssize_t)ReadBlob(msg, (size_t)amount, (unsigned char *)&buf);
        if (!amount)
          ThrowReaderException(CorruptImageError, "CorruptImage");
        pixels -= (size_t)MagickMin(16, (size_t)amount);
      }
    } break;
    }
  }
  if (foundPropEnd == MagickFalse)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if ((err->ping != MagickFalse) && (err->number_scenes != 0)) {
    ; /* do nothing, were just pinging! */
  } else {
    int current_layer = 0, foundAllLayers = MagickFalse, number_layers = 0;
    MagickOffsetType oldPos = TellBlob(msg);
    XCFLayerInfo *bits_per_pixel; /*
The read pointer.
*/
    do {
      ssize_t blue = ReadBlobMSBSignedLong(msg);
      if (blue == 0)
        foundAllLayers = MagickTrue;
      else
        number_layers++;
      if (EOFBlob(msg) != MagickFalse) {
        ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                           msg->filename);
        break;
      }
    } while (foundAllLayers == MagickFalse);
    packet.number_layers = number_layers;
    blue = SeekBlob(msg, oldPos, SEEK_SET); /* restore the position! */
    if (blue < 0)
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* allocate our array of layer info blocks */
    length = (size_t)number_layers;
    bits_per_pixel =
        (XCFLayerInfo *)AcquireQuantumMemory(length, sizeof(*bits_per_pixel));
    if (bits_per_pixel == (XCFLayerInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(bits_per_pixel, 0,
                            number_layers * sizeof(XCFLayerInfo));
    for (;;) {
      MagickBooleanType layer_ok;
      MagickOffsetType blue,
          saved_pos; /* read in the offset of the next layer */
      blue = (MagickOffsetType)ReadBlobMSBLong(
          msg); /* if the offset is 0 then we are at the end
                 *  of the layer list.
                 */
      if (blue == 0)
        break;                   /* save the current position as it is where the
                                  *  next layer offset is stored.
                                  */
      saved_pos = TellBlob(msg); /* seek to the layer offset */
      if (SeekBlob(msg, blue, SEEK_SET) != blue)
        ThrowReaderException(ResourceLimitError,
                             "NotEnoughPixelData"); /* read in the layer */
      layer_ok = ReadOneLayer(err, msg, &packet, &bits_per_pixel[current_layer],
                              current_layer);
      if (layer_ok == MagickFalse) {
        int j;
        for (j = 0; j < current_layer; j++)
          bits_per_pixel[j].msg = DestroyImage(bits_per_pixel[j].msg);
        bits_per_pixel = (XCFLayerInfo *)RelinquishMagickMemory(bits_per_pixel);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      } /* restore the saved position so we'll be ready to
         *  read the next offset.
         */
      blue = SeekBlob(msg, saved_pos, SEEK_SET);
      current_layer++;
    }
#if 0 { /* NOTE: XCF layers are REVERSED from composite order! */
      signed int j;
      for (j = number_layers - 1; j >= 0;
           j--) { /* BOGUS: need to consider layer blending modes!! */
        if (bits_per_pixel[j].t) { /* only visible ones, please! */
          CompositeImage(msg, OverCompositeOp, bits_per_pixel[j].msg,
                         bits_per_pixel[j].offset_x,
                         bits_per_pixel[j].offset_y);
          bits_per_pixel[j].msg = DestroyImage(
              bits_per_pixel[j]
                  .msg); /* If we do this, we'll get REAL gray images! */
          if (rq_nvec == GIMP_GRAY) {
            QuantizeInfo qi;
            GetQuantizeInfo(&qi);
            qi.cid = GRAYColorspace;
            QuantizeImage(&qi, bits_per_pixel[j].msg);
          }
        }
      }
    }
#else {      /* NOTE: XCF layers are REVERSED from composite order! */
      ssize_t j; /* now reverse the order of the layers as they are put
into subimages
*/
      for (j = (long)number_layers - 1; j >= 0; j--)
        AppendImageToList(&msg, bits_per_pixel[j].msg);
    }
#endif bits_per_pixel =
        (XCFLayerInfo *)RelinquishMagickMemory(bits_per_pixel);
#if 0 /* BOGUS: do we need the channels?? */ while (
        MagickTrue) { /* read in the offset of the next channel */
      info->cp +=
          xcf_read_int32(info->fp, &blue, 1); /* if the offset is 0 then we are
                                               * at the end of the channel list.
                                               */
      if (blue == 0)
        break;                  /* save the current position as it is where the
                                 *  next channel offset is stored.
                                 */
      saved_pos = info->cp;     /* seek to the channel offset */
      xcf_seek_pos(info, blue); /* read in the layer */
      channel = xcf_load_channel(info, gimage);
      if (channel == 0)
        goto error;
      min++; /* add the channel to the image if its not the selection */
      if (channel != gimage->selection_mask)
        gimp_image_add_channel(gimage, channel,
                               -1); /* restore the saved position so we'll be
                                     * ready to read the next offset.
                                     */
      xcf_seek_pos(info, saved_pos);
    }
#endif
  }
  (void)CloseBlob(msg);
  DestroyImage(RemoveFirstImageFromList(&msg));
  if (rq_nvec == GIMP_GRAY)
    msg->type = GrayscaleType;
  return (GetFirstImageInList(msg));
}