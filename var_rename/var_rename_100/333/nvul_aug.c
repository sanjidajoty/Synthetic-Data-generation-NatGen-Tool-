static Image *ReadXCFImage(const ImageInfo *str, ExceptionInfo *subtype) {
  char tv[14];
  Image *pc;
  int foundPropEnd = 0;
  MagickBooleanType quantum_type;
  MagickOffsetType aux;
  register ssize_t sections;
  size_t skb, result;
  ssize_t ldblk;
  XCFDocInfo pdev; /*
Open image file.
*/
  assert(str != (const ImageInfo *)NULL);
  assert(str->signature == MagickSignature);
  if (str->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", str->filename);
  assert(subtype != (ExceptionInfo *)NULL);
  assert(subtype->signature == MagickSignature);
  pc = AcquireImage(str);
  quantum_type = OpenBlob(str, pc, ReadBinaryBlobMode, subtype);
  if (quantum_type == MagickFalse) {
    pc = DestroyImageList(pc);
    return ((Image *)NULL);
  }
  ldblk = ReadBlob(pc, 14, (unsigned char *)tv);
  if ((ldblk != 14) || (LocaleNCompare((char *)tv, "gimp xcf", 8) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ResetMagickMemory(&pdev, 0, sizeof(XCFDocInfo));
  pdev.subtype = subtype;
  pdev.err = ReadBlobMSBLong(pc);
  pdev.port = ReadBlobMSBLong(pc);
  if ((pdev.err > 262144) || (pdev.port > 262144))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  pdev.skb = ReadBlobMSBLong(pc); /*
Initialize image attributes.
*/
  pc->columns = pdev.err;
  pc->rows = pdev.port;
  skb = pdev.skb;
  pdev.mid = GetBlobSize(pc);
  pc->rm = NoCompression;
  pc->depth = 8;
  quantum_type = SetImageExtent(pc, pc->columns, pc->rows);
  if (quantum_type == MagickFalse) {
    InheritException(subtype, &pc->subtype);
    return (DestroyImageList(pc));
  }
  if (skb == GIMP_RGB)
    ;
  else if (skb == GIMP_GRAY)
    pc->index = GRAYColorspace;
  else if (skb == GIMP_INDEXED)
    ThrowReaderException(CoderError, "ColormapTypeNotSupported");
  (void)SetImageOpacity(pc, OpaqueOpacity);
  (void)SetImageBackgroundColor(pc); /*
Read properties.
*/
  while ((foundPropEnd == MagickFalse) && (EOFBlob(pc) == MagickFalse)) {
    PropType z = (PropType)ReadBlobMSBLong(pc);
    size_t sz = ReadBlobMSBLong(pc);
    switch (z) {
    case PROP_END:
      foundPropEnd = 1;
      break;
    case PROP_COLORMAP: { /* Cannot rely on prop_size here--the value is set
incorrectly by some Gimp versions.
*/
      size_t sequence = ReadBlobMSBLong(pc);
      if (DiscardBlobBytes(pc, 3 * sequence) == MagickFalse)
        ThrowFileException(&pc->subtype, CorruptImageError,
                           "UnexpectedEndOfFile", pc->filename); /*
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
      pdev.rm = ReadBlobByte(pc);
      if ((pdev.rm != COMPRESS_NONE) && (pdev.rm != COMPRESS_RLE) &&
          (pdev.rm != COMPRESS_ZLIB) && (pdev.rm != COMPRESS_FRACTAL))
        ThrowReaderException(CorruptImageError, "UnrecognizedImageCompression");
    } break;
    case PROP_GUIDES: { /* just skip it - we don't care about guides */
      if (DiscardBlobBytes(pc, sz) == MagickFalse)
        ThrowFileException(&pc->subtype, CorruptImageError,
                           "UnexpectedEndOfFile", pc->filename);
    } break;
    case PROP_RESOLUTION: {      /* float xres = (float) */
      (void)ReadBlobMSBLong(pc); /* float yres = (float) */
      (void)ReadBlobMSBLong(pc); /*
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
      (void)ReadBlobMSBLong(pc);
    } break;
    case PROP_PARASITES: { /* BOGUS: we may need these for IPTC stuff */
      if (DiscardBlobBytes(pc, sz) == MagickFalse)
        ThrowFileException(&pc->subtype, CorruptImageError,
                           "UnexpectedEndOfFile", pc->filename); /*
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
      (void)ReadBlobMSBLong(pc);
    } break;
    case PROP_PATHS: { /* BOGUS: just skip it for now */
      if (DiscardBlobBytes(pc, sz) == MagickFalse)
        ThrowFileException(&pc->subtype, CorruptImageError,
                           "UnexpectedEndOfFile", pc->filename); /*
PathList *paths = xcf_load_bzpaths (gimage, info);
gimp_image_set_paths (gimage, paths);
*/
    } break;
    case PROP_USER_UNIT: {
      char metadata[1000];
          /*BOGUS: ignored for now */ /*float  factor = (float) */
      (void)ReadBlobMSBLong(pc);      /* size_t digits =  */
      (void)ReadBlobMSBLong(pc);
      for (sections = 0; sections < 5; sections++)
        (void)ReadBlobStringWithLongSize(pc, metadata, sizeof(metadata));
    } break;
    default: {
      int channels[16];
      ssize_t mod; /* read over it... */
      while ((sz > 0) && (EOFBlob(pc) == MagickFalse)) {
        mod = (ssize_t)MagickMin(16, sz);
        mod = (ssize_t)ReadBlob(pc, (size_t)mod, (unsigned char *)&channels);
        if (!mod)
          ThrowReaderException(CorruptImageError, "CorruptImage");
        sz -= (size_t)MagickMin(16, (size_t)mod);
      }
    } break;
    }
  }
  if (foundPropEnd == MagickFalse)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if ((str->ping != MagickFalse) && (str->number_scenes != 0)) {
    ; /* do nothing, were just pinging! */
  } else {
    int opaque = 0, foundAllLayers = MagickFalse, ssl = 0;
    MagickOffsetType oldPos = TellBlob(pc);
    XCFLayerInfo *status; /*
The read pointer.
*/
    do {
      ssize_t aux = ReadBlobMSBSignedLong(pc);
      if (aux == 0)
        foundAllLayers = MagickTrue;
      else
        ssl++;
      if (EOFBlob(pc) != MagickFalse) {
        ThrowFileException(subtype, CorruptImageError, "UnexpectedEndOfFile",
                           pc->filename);
        break;
      }
    } while (foundAllLayers == MagickFalse);
    pdev.ssl = ssl;
    aux = SeekBlob(pc, oldPos, SEEK_SET); /* restore the position! */
    if (aux < 0)
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* allocate our array of layer info blocks */
    result = (size_t)ssl;
    status = (XCFLayerInfo *)AcquireQuantumMemory(result, sizeof(*status));
    if (status == (XCFLayerInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(status, 0, ssl * sizeof(XCFLayerInfo));
    for (;;) {
      MagickBooleanType nb;
      MagickOffsetType aux, proceed; /* read in the offset of the next layer */
      aux = (MagickOffsetType)ReadBlobMSBLong(
          pc); /* if the offset is 0 then we are at the end
                *  of the layer list.
                */
      if (aux == 0)
        break;                /* save the current position as it is where the
                               *  next layer offset is stored.
                               */
      proceed = TellBlob(pc); /* seek to the layer offset */
      if (SeekBlob(pc, aux, SEEK_SET) != aux)
        ThrowReaderException(ResourceLimitError,
                             "NotEnoughPixelData"); /* read in the layer */
      nb = ReadOneLayer(str, pc, &pdev, &status[opaque], opaque);
      if (nb == MagickFalse) {
        int image2;
        for (image2 = 0; image2 < opaque; image2++)
          status[image2].pc = DestroyImage(status[image2].pc);
        status = (XCFLayerInfo *)RelinquishMagickMemory(status);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      } /* restore the saved position so we'll be ready to
         *  read the next offset.
         */
      aux = SeekBlob(pc, proceed, SEEK_SET);
      opaque++;
    }
#if 0 { /* NOTE: XCF layers are REVERSED from composite order! */
      signed int image2;
      for (image2 = ssl - 1; image2 >= 0;
           image2--) { /* BOGUS: need to consider layer blending modes!! */
        if (status[image2].pkt) { /* only visible ones, please! */
          CompositeImage(pc, OverCompositeOp, status[image2].pc,
                         status[image2].offset_x, status[image2].offset_y);
          status[image2].pc = DestroyImage(
              status[image2]
                  .pc); /* If we do this, we'll get REAL gray images! */
          if (skb == GIMP_GRAY) {
            QuantizeInfo scale;
            GetQuantizeInfo(&scale);
            scale.index = GRAYColorspace;
            QuantizeImage(&scale, status[image2].pc);
          }
        }
      }
    }
#else {           /* NOTE: XCF layers are REVERSED from composite order! */
      ssize_t image2; /* now reverse the order of the layers as they are put
into subimages
*/
      for (image2 = (long)ssl - 1; image2 >= 0; image2--)
        AppendImageToList(&pc, status[image2].pc);
    }
#endif status = (XCFLayerInfo *)RelinquishMagickMemory(status);
#if 0 /* BOGUS: do we need the channels?? */ while (
        MagickTrue) { /* read in the offset of the next channel */
      id->cp +=
          xcf_read_int32(id->fp, &aux, 1); /* if the offset is 0 then we are at
                                            * the end of the channel list.
                                            */
      if (aux == 0)
        break;               /* save the current position as it is where the
                              *  next channel offset is stored.
                              */
      proceed = id->cp;      /* seek to the channel offset */
      xcf_seek_pos(id, aux); /* read in the layer */
      anal = xcf_load_channel(id, vda_next);
      if (anal == 0)
        goto error;
      hdr++; /* add the channel to the image if its not the selection */
      if (anal != vda_next->selection_mask)
        gimp_image_add_channel(vda_next, anal,
                               -1); /* restore the saved position so we'll be
                                     * ready to read the next offset.
                                     */
      xcf_seek_pos(id, proceed);
    }
#endif
  }
  (void)CloseBlob(pc);
  if (GetNextImageInList(pc) != (Image *)NULL)
    DestroyImage(RemoveFirstImageFromList(&pc));
  if (skb == GIMP_GRAY)
    pc->type = GrayscaleType;
  return (GetFirstImageInList(pc));
}