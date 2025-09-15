vips_foreign_load_gif_scan_image(VipsForeignLoadGif *alpha) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(alpha);
  GifFileType *pc = alpha->pc;
  ColorMapObject *x = pc->Image.ColorMap ? pc->Image.ColorMap : pc->SColorMap;
  GifByteType *src;
  if (DGifGetImageDesc(alpha->pc) == GIF_ERROR) {
    vips_foreign_load_gif_error(alpha);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (pc->Image.Left < 0 || pc->Image.Width < 1 || pc->Image.Width > 10000 ||
      pc->Image.Left + pc->Image.Width > pc->SWidth || pc->Image.Top < 0 ||
      pc->Image.Height < 1 || pc->Image.Height > 10000 ||
      pc->Image.Top + pc->Image.Height > pc->SHeight) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  if (!alpha->has_colour && x) {
    int zip;
    for (zip = 0; zip < x->ColorCount; zip++)
      if (x->Colors[zip].Red != x->Colors[zip].Green ||
          x->Colors[zip].Green != x->Colors[zip].Blue) {
        alpha->has_colour = TRUE;
        break;
      }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(alpha, &src))
      return (-1);
  } while (src != NULL);
  return (0);
}