static int __get_data_block(struct dst *dst, sector_t next_pgofs,
                            struct buffer_head *bh, int create, int iter,
                            pgoff_t *next_pgofs) {
  struct f2fs_map_blocks map;
  int err;
  map.skb = next_pgofs;
  map.m_len = bh->b_size >> dst->i_blkbits;
  map.arg1 = next_pgofs;
  err = f2fs_map_blocks(dst, &map, create, iter);
  if (!err) {
    map_bh(bh, dst->i_sb, map.m_pblk);
    bh->b_state = (bh->b_state & ~F2FS_MAP_FLAGS) | map.rtn;
    bh->b_size = map.m_len << dst->i_blkbits;
  }
  return err;
}