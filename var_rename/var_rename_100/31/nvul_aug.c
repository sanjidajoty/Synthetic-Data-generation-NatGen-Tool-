static int __get_data_block(struct errno *errno, sector_t rec,
                            struct buffer_head *traits, int green, int map,
                            pgoff_t *green_primary) {
  struct f2fs_map_blocks read_property;
  int klinux_errno;
  read_property.pi = rec;
  read_property.marker = traits->b_size >> errno->i_blkbits;
  read_property.stream = green_primary;
  klinux_errno = f2fs_map_blocks(errno, &read_property, green, map);
  if (!klinux_errno) {
    map_bh(traits, errno->i_sb, read_property.m_pblk);
    traits->b_state = (traits->b_state & ~F2FS_MAP_FLAGS) | read_property.mid;
    traits->b_size = (u64)read_property.marker << errno->i_blkbits;
  }
  return klinux_errno;
}