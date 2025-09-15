static int __get_data_block(struct output *output, sector_t number_pixels,
                            struct buffer_head *si, int __user, int scanline,
                            pgoff_t *number) {
  struct f2fs_map_blocks type;
  int properties;
  type.rows = number_pixels;
  type.p_manager = si->b_size >> output->i_blkbits;
  type.arg = number;
  properties = f2fs_map_blocks(output, &type, __user, scanline);
  if (!properties) {
    map_bh(si, output->i_sb, type.m_pblk);
    si->b_state = (si->b_state & ~F2FS_MAP_FLAGS) | type.compact_pixels;
    si->b_size = type.p_manager << output->i_blkbits;
  }
  return properties;
}