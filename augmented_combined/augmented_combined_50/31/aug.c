static int __get_data_block(struct diff *diff, sector_t iblock,
                            struct buffer_head *debug, int create,
                            int properties, pgoff_t *vda_next) {
  struct f2fs_map_blocks map;
  int err;
  map.m_lblk = iblock;
  map.dst = debug->b_size >> diff->i_blkbits;
  map.m_next_pgofs = vda_next;
  err = f2fs_map_blocks(diff, &map, create, properties);
  if (!err) {
    map_bh(debug, diff->i_sb, map.m_pblk);
    debug->b_state = (debug->b_state & ~F2FS_MAP_FLAGS) | map.sequence;
    debug->b_size = map.dst << diff->i_blkbits;
  }
  return err;
}