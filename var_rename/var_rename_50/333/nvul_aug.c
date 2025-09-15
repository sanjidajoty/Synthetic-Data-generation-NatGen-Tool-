static Image *ReadXCFImage(const ImageInfo *image_info,
                           ExceptionInfo *exception) {
  char avail_out[14];
  Image *marker;
  int foundPropEnd = 0;
  MagickBooleanType status;
  MagickOffsetType token;
  register ssize_t i;
  size_t, reg;
  ssize_t count;
  XCFDocInfo doc_info; /*
Open image file.
*/
  assert(image_info != (const ImageInfo *)NULL);
  assert(image_info->signature == MagickSignature);
  if (image_info->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s",
                         image_info->filename);
  assert(exception != (ExceptionInfo *)NULL);
  assert(exception->signature == MagickSignature);
  marker = AcquireImage(image_info);
  status = OpenBlob(image_info, marker, ReadBinaryBlobMode, exception);
  if (status == MagickFalse) {
    marker = DestroyImageList(marker);
    return ((Image *)NULL);
  }
  count = ReadBlob(marker, 14, (unsigned char *)avail_out);
  if ((count != 14) || (LocaleNCompare((char *)avail_out, "gimp xcf", 8) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ResetMagickMemory(&doc_info, 0, sizeof(XCFDocInfo));
  doc_info.exception = exception;
  doc_info.pixel_info = ReadBlobMSBLong(marker);
  doc_info.height = ReadBlobMSBLong(marker);
  if ((doc_info.pixel_info > 262144) || (doc_info.height > 262144))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  doc_info.= ReadBlobMSBLong(marker); /*
Initialize image attributes.
*/
  marker->columns = doc_info.pixel_info;
  marker->rows = doc_info.height;
  = doc_info.;
  doc_info.rv = GetBlobSize(marker);
  marker->compression = NoCompression;
  marker->depth = 8;
  status = SetImageExtent(marker, marker->columns, marker->rows);
  if (status == MagickFalse) {
    InheritException(exception, &marker->exception);
    return (DestroyImageList(marker));
  }
  if (== GIMP_RGB)
    ;
  else if (== GIMP_GRAY)
    marker->colorspace = GRAYColorspace;
  else if (== GIMP_INDEXED)
    ThrowReaderException(CoderError, "ColormapTypeNotSupported");
  (void)SetImageOpacity(marker, OpaqueOpacity);
  (void)SetImageBackgroundColor(marker); /*
Read properties.
*/
  while ((foundPropEnd == MagickFalse) && (EOFBlob(marker) == MagickFalse)) {
    PropType name_len = (PropType)ReadBlobMSBLong(marker);
    size_t prop_size = ReadBlobMSBLong(marker);
    switch (name_len) {
    case PROP_END:
      foundPropEnd = 1;
      break;
    case PROP_COLORMAP: { /* Cannot rely on prop_size here--the value is set
incorrectly by some Gimp versions.
*/
      size_t channels = ReadBlobMSBLong(marker);
      if (DiscardBlobBytes(marker, 3 * channels) == MagickFalse)
        ThrowFileException(&marker->exception, CorruptImageError,
                           "UnexpectedEndOfFile", marker->filename); /*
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
      doc_info.compression = ReadBlobByte(marker);
      if ((doc_info.compression != COMPRESS_NONE) &&
          (doc_info.compression != COMPRESS_RLE) &&
          (doc_info.compression != COMPRESS_ZLIB) &&
          (doc_info.compression != COMPRESS_FRACTAL))
        ThrowReaderException(CorruptImageError, "UnrecognizedImageCompression");
    } break;
    case PROP_GUIDES: { /* just skip it - we don't care about guides */
      if (DiscardBlobBytes(marker, prop_size) == MagickFalse)
        ThrowFileException(&marker->exception, CorruptImageError,
                           "UnexpectedEndOfFile", marker->filename);
    } break;
    case PROP_RESOLUTION: {          /* float xres = (float) */
      (void)ReadBlobMSBLong(marker); /* float yres = (float) */
      (void)ReadBlobMSBLong(marker); /*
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
      (void)ReadBlobMSBLong(marker);
    } break;
    case PROP_PARASITES: { /* BOGUS: we may need these for IPTC stuff */
      if (DiscardBlobBytes(marker, prop_size) == MagickFalse)
        ThrowFileException(&marker->exception, CorruptImageError,
                           "UnexpectedEndOfFile", marker->filename); /*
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
      (void)ReadBlobMSBLong(marker);
    } break;
    case PROP_PATHS: { /* BOGUS: just skip it for now */
      if (DiscardBlobBytes(marker, prop_size) == MagickFalse)
        ThrowFileException(&marker->exception, CorruptImageError,
                           "UnexpectedEndOfFile", marker->filename); /*
PathList *paths = xcf_load_bzpaths (gimage, info);
gimp_image_set_paths (gimage, paths);
*/
    } break;
    case PROP_USER_UNIT: {
      char unit_string[1000];
          /*BOGUS: ignored for now */ /*float  factor = (float) */
      (void)ReadBlobMSBLong(marker);  /* size_t digits =  */
      (void)ReadBlobMSBLong(marker);
      for (i = 0; i < 5; i++)
        (void)ReadBlobStringWithLongSize(marker, unit_string,
                                         sizeof(unit_string));
    } break;
    default: {
      int avail_in[16];
      ssize_t rt; /* read over it... */
      while ((prop_size > 0) && (EOFBlob(marker) == MagickFalse)) {
        rt = (ssize_t)MagickMin(16, prop_size);
        rt = (ssize_t)ReadBlob(marker, (size_t)rt, (unsigned char *)&avail_in);
        if (!rt)
          ThrowReaderException(CorruptImageError, "CorruptImage");
        prop_size -= (size_t)MagickMin(16, (size_t)rt);
      }
    } break;
    }
  }
  if (foundPropEnd == MagickFalse)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if ((image_info->ping != MagickFalse) && (image_info->number_scenes != 0)) {
    ; /* do nothing, were just pinging! */
  } else {
    int mng_info = 0, foundAllLayers = MagickFalse, number_layers = 0;
    MagickOffsetType oldPos = TellBlob(marker);
    XCFLayerInfo *den; /*
The read pointer.
*/
    do {
      ssize_t token = ReadBlobMSBSignedLong(marker);
      if (token == 0)
        foundAllLayers = MagickTrue;
      else
        number_layers++;
      if (EOFBlob(marker) != MagickFalse) {
        ThrowFileException(exception, CorruptImageError, "UnexpectedEndOfFile",
                           marker->filename);
        break;
      }
    } while (foundAllLayers == MagickFalse);
    doc_info.number_layers = number_layers;
    token = SeekBlob(marker, oldPos, SEEK_SET); /* restore the position! */
    if (token < 0)
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* allocate our array of layer info blocks */
    reg = (size_t)number_layers;
    den = (XCFLayerInfo *)AcquireQuantumMemory(reg, sizeof(*den));
    if (den == (XCFLayerInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(den, 0, number_layers * sizeof(XCFLayerInfo));
    for (;;) {
      MagickBooleanType layer_ok;
      MagickOffsetType token,
          saved_pos; /* read in the offset of the next layer */
      token = (MagickOffsetType)ReadBlobMSBLong(
          marker); /* if the offset is 0 then we are at the end
                    *  of the layer list.
                    */
      if (token == 0)
        break; /* save the current position as it is where the
                *  next layer offset is stored.
                */
      saved_pos = TellBlob(marker); /* seek to the layer offset */
      if (SeekBlob(marker, token, SEEK_SET) != token)
        ThrowReaderException(ResourceLimitError,
                             "NotEnoughPixelData"); /* read in the layer */
      layer_ok =
          ReadOneLayer(image_info, marker, &doc_info, &den[mng_info], mng_info);
      if (layer_ok == MagickFalse) {
        int j;
        for (j = 0; j < mng_info; j++)
          den[j].marker = DestroyImage(den[j].marker);
        den = (XCFLayerInfo *)RelinquishMagickMemory(den);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      } /* restore the saved position so we'll be ready to
         *  read the next offset.
         */
      token = SeekBlob(marker, saved_pos, SEEK_SET);
      mng_info++;
    }
#if 0 { /* NOTE: XCF layers are REVERSED from composite order! */
      signed int j;
      for (j = number_layers - 1; j >= 0;
           j--) {        /* BOGUS: need to consider layer blending modes!! */
        if (den[j].bp) { /* only visible ones, please! */
          CompositeImage(marker, OverCompositeOp, den[j].marker,
                         den[j].offset_x, den[j].offset_y);
          den[j].marker = DestroyImage(
              den[j].marker); /* If we do this, we'll get REAL gray images! */
          if (== GIMP_GRAY) {
            QuantizeInfo qi;
            GetQuantizeInfo(&qi);
            qi.colorspace = GRAYColorspace;
            QuantizeImage(&qi, den[j].marker);
          }
        }
      }
    }
#else {      /* NOTE: XCF layers are REVERSED from composite order! */
      ssize_t j; /* now reverse the order of the layers as they are put
into subimages
*/
      for (j = (long)number_layers - 1; j >= 0; j--)
        AppendImageToList(&marker, den[j].marker);
    }
#endif den = (XCFLayerInfo *)RelinquishMagickMemory(den);
#if 0 /* BOGUS: do we need the channels?? */ while (
        MagickTrue) { /* read in the offset of the next channel */
      text->cp += xcf_read_int32(text->fp, &token,
                                 1); /* if the offset is 0 then we are at the
                                      * end of the channel list.
                                      */
      if (token == 0)
        break;                   /* save the current position as it is where the
                                  *  next channel offset is stored.
                                  */
      saved_pos = text->cp;      /* seek to the channel offset */
      xcf_seek_pos(text, token); /* read in the layer */
      channel = xcf_load_channel(text, compact_pixels);
      if (channel == 0)
        goto error;
      string++; /* add the channel to the image if its not the selection */
      if (channel != compact_pixels->selection_mask)
        gimp_image_add_channel(compact_pixels, channel,
                               -1); /* restore the saved position so we'll be
                                     * ready to read the next offset.
                                     */
      xcf_seek_pos(text, saved_pos);
    }
#endif
  }
  (void)CloseBlob(marker);
  if (GetNextImageInList(marker) != (Image *)NULL)
    DestroyImage(RemoveFirstImageFromList(&marker));
  if (== GIMP_GRAY)
    marker->type = GrayscaleType;
  return (GetFirstImageInList(marker));
}