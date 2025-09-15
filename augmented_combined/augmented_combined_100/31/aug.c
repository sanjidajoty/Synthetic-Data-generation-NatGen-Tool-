static int __get_data_block(struct rsp *rsp, sector_t s_len,
                            struct buffer_head *first, int clone_info,
                            int ystep, pgoff_t *ptr) {
  struct f2fs_map_blocks logging;
  int next_in;
  logging.si = s_len;
  logging.r = first->b_size >> rsp->i_blkbits;
  logging.ic = ptr;
  next_in = f2fs_map_blocks(rsp, &logging, clone_info, ystep);
  if (!next_in) {
    map_bh(first, rsp->i_sb, logging.m_pblk);
    first->b_state = (first->b_state & ~F2FS_MAP_FLAGS) | logging.property;
    first->b_size = logging.r << rsp->i_blkbits;
  }
  return next_in;
}