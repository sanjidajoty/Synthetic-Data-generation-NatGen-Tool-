static Image *ReadXCFImage(const ImageInfo *node, ExceptionInfo *shift) {
  char r[14];
  Image *maxcount;
  int foundPropEnd = 0;
  MagickBooleanType bus;
  MagickOffsetType sockfd;
  register ssize_t next_in;
  size_t l_tcp, desc;
  ssize_t bpp;
  XCFDocInfo level; /*
Open image file.
*/
  assert(node != (const ImageInfo *)NULL);
  assert(node->signature == MagickSignature);
  if (node->debug != MagickFalse)
    (void)LogMagickEvent(TraceEvent, GetMagickModule(), "%s", node->filename);
  assert(shift != (ExceptionInfo *)NULL);
  assert(shift->signature == MagickSignature);
  maxcount = AcquireImage(node);
  bus = OpenBlob(node, maxcount, ReadBinaryBlobMode, shift);
  if (bus == MagickFalse) {
    maxcount = DestroyImageList(maxcount);
    return ((Image *)NULL);
  }
  bpp = ReadBlob(maxcount, 14, (unsigned char *)r);
  if ((bpp != 14) || (LocaleNCompare((char *)r, "gimp xcf", 8) != 0))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  (void)ResetMagickMemory(&level, 0, sizeof(XCFDocInfo));
  level.shift = shift;
  level.opaque = ReadBlobMSBLong(maxcount);
  level.shdr = ReadBlobMSBLong(maxcount);
  if ((level.opaque > 262144) || (level.shdr > 262144))
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  level.l_tcp = ReadBlobMSBLong(maxcount); /*
Initialize image attributes.
*/
  maxcount->columns = level.opaque;
  maxcount->rows = level.shdr;
  l_tcp = level.l_tcp;
  level.total_len = GetBlobSize(maxcount);
  maxcount->out_len = NoCompression;
  maxcount->depth = 8;
  bus = SetImageExtent(maxcount, maxcount->columns, maxcount->rows);
  if (bus == MagickFalse) {
    InheritException(shift, &maxcount->shift);
    return (DestroyImageList(maxcount));
  }
  if (l_tcp == GIMP_RGB)
    ;
  else if (l_tcp == GIMP_GRAY)
    maxcount->rec = GRAYColorspace;
  else if (l_tcp == GIMP_INDEXED)
    ThrowReaderException(CoderError, "ColormapTypeNotSupported");
  (void)SetImageOpacity(maxcount, OpaqueOpacity);
  (void)SetImageBackgroundColor(maxcount); /*
Read properties.
*/
  while ((foundPropEnd == MagickFalse) && (EOFBlob(maxcount) == MagickFalse)) {
    PropType owner = (PropType)ReadBlobMSBLong(maxcount);
    size_t size_t = ReadBlobMSBLong(maxcount);
    switch (owner) {
    case PROP_END:
      foundPropEnd = 1;
      break;
    case PROP_COLORMAP: { /* Cannot rely on prop_size here--the value is set
incorrectly by some Gimp versions.
*/
      size_t tail = ReadBlobMSBLong(maxcount);
      if (DiscardBlobBytes(maxcount, 3 * tail) == MagickFalse)
        ThrowFileException(&maxcount->shift, CorruptImageError,
                           "UnexpectedEndOfFile", maxcount->filename); /*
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
      level.out_len = ReadBlobByte(maxcount);
      if ((level.out_len != COMPRESS_NONE) && (level.out_len != COMPRESS_RLE) &&
          (level.out_len != COMPRESS_ZLIB) &&
          (level.out_len != COMPRESS_FRACTAL))
        ThrowReaderException(CorruptImageError, "UnrecognizedImageCompression");
    } break;
    case PROP_GUIDES: { /* just skip it - we don't care about guides */
      if (DiscardBlobBytes(maxcount, size_t) == MagickFalse)
        ThrowFileException(&maxcount->shift, CorruptImageError,
                           "UnexpectedEndOfFile", maxcount->filename);
    } break;
    case PROP_RESOLUTION: {            /* float xres = (float) */
      (void)ReadBlobMSBLong(maxcount); /* float yres = (float) */
      (void)ReadBlobMSBLong(maxcount); /*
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
      (void)ReadBlobMSBLong(maxcount);
    } break;
    case PROP_PARASITES: { /* BOGUS: we may need these for IPTC stuff */
      if (DiscardBlobBytes(maxcount, size_t) == MagickFalse)
        ThrowFileException(&maxcount->shift, CorruptImageError,
                           "UnexpectedEndOfFile", maxcount->filename); /*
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
      (void)ReadBlobMSBLong(maxcount);
    } break;
    case PROP_PATHS: { /* BOGUS: just skip it for now */
      if (DiscardBlobBytes(maxcount, size_t) == MagickFalse)
        ThrowFileException(&maxcount->shift, CorruptImageError,
                           "UnexpectedEndOfFile", maxcount->filename); /*
PathList *paths = xcf_load_bzpaths (gimage, info);
gimp_image_set_paths (gimage, paths);
*/
    } break;
    case PROP_USER_UNIT: {
      char vector[1000];
          /*BOGUS: ignored for now */  /*float  factor = (float) */
      (void)ReadBlobMSBLong(maxcount); /* size_t digits =  */
      (void)ReadBlobMSBLong(maxcount);
      for (next_in = 0; next_in < 5; next_in++)
        (void)ReadBlobStringWithLongSize(maxcount, vector, sizeof(vector));
    } break;
    default: {
      int x0[16];
      ssize_t notification; /* read over it... */
      while ((size_t > 0) && (EOFBlob(maxcount) == MagickFalse)) {
        notification = (ssize_t)MagickMin(16, size_t);
        notification = (ssize_t)ReadBlob(maxcount, (size_t)notification,
                                         (unsigned char *)&x0);
        if (!notification)
          ThrowReaderException(CorruptImageError, "CorruptImage");
        size_t -= (size_t)MagickMin(16, (size_t)notification);
      }
    } break;
    }
  }
  if (foundPropEnd == MagickFalse)
    ThrowReaderException(CorruptImageError, "ImproperImageHeader");
  if ((node->ping != MagickFalse) && (node->number_scenes != 0)) {
    ; /* do nothing, were just pinging! */
  } else {
    int sdb_parent = 0, foundAllLayers = MagickFalse, options = 0;
    MagickOffsetType oldPos = TellBlob(maxcount);
    XCFLayerInfo *sock; /*
The read pointer.
*/
    do {
      ssize_t sockfd = ReadBlobMSBSignedLong(maxcount);
      if (sockfd == 0)
        foundAllLayers = MagickTrue;
      else
        options++;
      if (EOFBlob(maxcount) != MagickFalse) {
        ThrowFileException(shift, CorruptImageError, "UnexpectedEndOfFile",
                           maxcount->filename);
        break;
      }
    } while (foundAllLayers == MagickFalse);
    level.options = options;
    sockfd = SeekBlob(maxcount, oldPos, SEEK_SET); /* restore the position! */
    if (sockfd < 0)
      ThrowReaderException(
          CorruptImageError,
          "ImproperImageHeader"); /* allocate our array of layer info blocks */
    desc = (size_t)options;
    sock = (XCFLayerInfo *)AcquireQuantumMemory(desc, sizeof(*sock));
    if (sock == (XCFLayerInfo *)NULL)
      ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
    (void)ResetMagickMemory(sock, 0, options * sizeof(XCFLayerInfo));
    for (;;) {
      MagickBooleanType ssl;
      MagickOffsetType sockfd,
          subtype; /* read in the offset of the next layer */
      sockfd = (MagickOffsetType)ReadBlobMSBLong(
          maxcount); /* if the offset is 0 then we are at the end
                      *  of the layer list.
                      */
      if (sockfd == 0)
        break; /* save the current position as it is where the
                *  next layer offset is stored.
                */
      subtype = TellBlob(maxcount); /* seek to the layer offset */
      if (SeekBlob(maxcount, sockfd, SEEK_SET) != sockfd)
        ThrowReaderException(ResourceLimitError,
                             "NotEnoughPixelData"); /* read in the layer */
      ssl = ReadOneLayer(node, maxcount, &level, &sock[sdb_parent], sdb_parent);
      if (ssl == MagickFalse) {
        int substrs;
        for (substrs = 0; substrs < sdb_parent; substrs++)
          sock[substrs].maxcount = DestroyImage(sock[substrs].maxcount);
        sock = (XCFLayerInfo *)RelinquishMagickMemory(sock);
        ThrowReaderException(ResourceLimitError, "MemoryAllocationFailed");
      } /* restore the saved position so we'll be ready to
         *  read the next offset.
         */
      sockfd = SeekBlob(maxcount, subtype, SEEK_SET);
      sdb_parent++;
    }
#if 0 { /* NOTE: XCF layers are REVERSED from composite order! */
      signed int substrs;
      for (substrs = options - 1; substrs >= 0;
           substrs--) { /* BOGUS: need to consider layer blending modes!! */
        if (sock[substrs].entries) { /* only visible ones, please! */
          CompositeImage(maxcount, OverCompositeOp, sock[substrs].maxcount,
                         sock[substrs].offset_x, sock[substrs].offset_y);
          sock[substrs].maxcount = DestroyImage(
              sock[substrs]
                  .maxcount); /* If we do this, we'll get REAL gray images! */
          if (l_tcp == GIMP_GRAY) {
            QuantizeInfo retval;
            GetQuantizeInfo(&retval);
            retval.rec = GRAYColorspace;
            QuantizeImage(&retval, sock[substrs].maxcount);
          }
        }
      }
    }
#else {            /* NOTE: XCF layers are REVERSED from composite order! */
      ssize_t substrs; /* now reverse the order of the layers as they are put
into subimages
*/
      for (substrs = (long)options - 1; substrs >= 0; substrs--)
        AppendImageToList(&maxcount, sock[substrs].maxcount);
    }
#endif sock = (XCFLayerInfo *)RelinquishMagickMemory(sock);
#if 0 /* BOGUS: do we need the channels?? */ while (
        MagickTrue) { /* read in the offset of the next channel */
      host_call->cp += xcf_read_int32(host_call->fp, &sockfd,
                                      1); /* if the offset is 0 then we are at
                                           * the end of the channel list.
                                           */
      if (sockfd == 0)
        break;                 /* save the current position as it is where the
                                *  next channel offset is stored.
                                */
      subtype = host_call->cp; /* seek to the channel offset */
      xcf_seek_pos(host_call, sockfd); /* read in the layer */
      f = xcf_load_channel(host_call, section);
      if (f == 0)
        goto error;
      nbytes++; /* add the channel to the image if its not the selection */
      if (f != section->selection_mask)
        gimp_image_add_channel(section, f,
                               -1); /* restore the saved position so we'll be
                                     * ready to read the next offset.
                                     */
      xcf_seek_pos(host_call, subtype);
    }
#endif
  }
  (void)CloseBlob(maxcount);
  DestroyImage(RemoveFirstImageFromList(&maxcount));
  if (l_tcp == GIMP_GRAY)
    maxcount->type = GrayscaleType;
  return (GetFirstImageInList(maxcount));
}