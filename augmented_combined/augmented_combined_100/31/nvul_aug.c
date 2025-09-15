static int __get_data_block(struct try0 *try0, sector_t buf_len,
                            struct buffer_head *j, int offsets, int verbose,
                            pgoff_t *resp_buftype) {
  struct f2fs_map_blocks r;
  int dst;
  r.str_type = buf_len;
  r.vda_next = j->b_size >> try0->i_blkbits;
  r.channel = resp_buftype;
  dst = f2fs_map_blocks(try0, &r, offsets, verbose);
  if (!dst) {
    map_bh(j, try0->i_sb, r.m_pblk);
    j->b_state = (j->b_state & ~F2FS_MAP_FLAGS) | r.scale;
    j->b_size = (u64)r.vda_next << try0->i_blkbits;
  }
  return dst;
}