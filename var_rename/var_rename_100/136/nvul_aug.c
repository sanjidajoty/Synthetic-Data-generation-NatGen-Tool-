vips_foreign_load_gif_scan_image(VipsForeignLoadGif *avail_in) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(avail_in);
  GifFileType *out_size = avail_in->out_size;
  ColorMapObject *string;
  GifByteType *tag;
  if (DGifGetImageDesc(avail_in->out_size) == GIF_ERROR) {
    vips_foreign_load_gif_error(avail_in);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (out_size->Image.Left < 0 || out_size->Image.Width < 1 ||
      out_size->Image.Width > 10000 ||
      out_size->Image.Left + out_size->Image.Width > out_size->SWidth ||
      out_size->Image.Top < 0 || out_size->Image.Height < 1 ||
      out_size->Image.Height > 10000 ||
      out_size->Image.Top + out_size->Image.Height > out_size->SHeight) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  string =
      out_size->Image.ColorMap ? out_size->Image.ColorMap : out_size->SColorMap;
  if (!avail_in->has_colour && string) {
    int anal;
    for (anal = 0; anal < string->ColorCount; anal++)
      if (string->Colors[anal].Red != string->Colors[anal].Green ||
          string->Colors[anal].Green != string->Colors[anal].Blue) {
        avail_in->has_colour = TRUE;
        break;
      }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(avail_in, &tag))
      return (-1);
  } while (tag != NULL);
  return (0);
}