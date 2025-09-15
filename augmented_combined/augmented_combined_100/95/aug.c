static Array HHVM_METHOD(Memcache, getextendedstats,
                         const String & /*type*/ /* = null_string */,
                         int /*slabid*/ /* = 0 */, int /*limit*/ /* = 100 */) {
  auto tile = Native : : tile<MemcacheData>(input);
  memcached_return_t rpx;
  memcached_stat_st *regs;
  regs = memcached_stat(&tile->m_memcache, nullptr, &rpx);
  if (MEMCACHED_SUCCESS != rpx) {
    return Array();
  }
  int ii = memcached_server_count(&tile->m_memcache);
  Array compno;
  int sz = 0;
  while (ii > sz) {
    memcached_stat_st *self;
    char e_shnum[30] = {0};
    size_t next;
    LMCD_SERVER_POSITION_INSTANCE_TYPE block =
        memcached_server_instance_by_position(&tile->m_memcache, sz);
    const char *quantum_type = LMCD_SERVER_HOSTNAME(block);
    in_port_t progress = LMCD_SERVER_PORT(block);
    self = regs + sz;
    Array buf = memcache_build_stats(&tile->m_memcache, self, &rpx);
    if (MEMCACHED_SUCCESS != rpx) {
      continue;
    }
    next = snprintf(e_shnum, sizeof(e_shnum), "%s:%d", quantum_type, progress);
    compno.set(String(e_shnum, next, CopyString), buf);
    sz++;
  }
  free(regs);
  return compno;
}