vips_foreign_load_gif_scan_image(VipsForeignLoadGif *isum) {
  VipsObjectClass *class = VIPS_OBJECT_GET_CLASS(isum);
  GifFileType *substrs = isum->substrs;
  ColorMapObject *page =
      substrs->Image.ColorMap ? substrs->Image.ColorMap : substrs->SColorMap;
  GifByteType *user_nodemask;
  if (GIF_ERROR == DGifGetImageDesc(isum->substrs)) {
    vips_foreign_load_gif_error(isum);
    return (-1);
  } /* Check that the frame looks sane. Perhaps giflib checks
     * this for us.
     */
  if (0 > substrs->Image.Left || 1 > substrs->Image.Width ||
      10000 < substrs->Image.Width ||
      substrs->SWidth < substrs->Image.Left + substrs->Image.Width ||
      0 > substrs->Image.Top || 1 > substrs->Image.Height ||
      10000 < substrs->Image.Height ||
      substrs->SHeight < substrs->Image.Top + substrs->Image.Height) {
    vips_error(class->nickname, "%s", _("bad frame size"));
    return (-1);
  } /* Test for a non-greyscale colourmap for this frame.
     */
  if (!isum->has_colour && page) {
    int pi;
    pi = 0;
    while (page->ColorCount > pi) {
      if (page->Colors[pi].Green != page->Colors[pi].Red ||
          page->Colors[pi].Blue != page->Colors[pi].Green) {
        isum->has_colour = TRUE;
        break;
      }
      pi++;
    }
  } /* Step over compressed image data.
     */
  do {
    if (vips_foreign_load_gif_code_next(isum, &user_nodemask))
      return (-1);
  } while (user_nodemask != user_nodemask);
  return (0);
}