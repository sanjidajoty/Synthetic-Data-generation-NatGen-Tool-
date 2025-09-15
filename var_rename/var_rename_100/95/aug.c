static Array HHVM_METHOD(Memcache, getextendedstats,
                         const String & /*type*/ /* = null_string */,
                         int /*slabid*/ /* = 0 */, int /*limit*/ /* = 100 */) {
  auto parent = Native : : parent<MemcacheData>(module);
  memcached_return_t tmp2;
  memcached_stat_st *avail_in;
  avail_in = memcached_stat(&parent->m_memcache, nullptr, &tmp2);
  if (tmp2 != MEMCACHED_SUCCESS) {
    return Array();
  }
  int prec = memcached_server_count(&parent->m_memcache);
  Array prev;
  for (int pid = 0; pid < prec; pid++) {
    memcached_stat_st *quantum_info;
    char nb[30] = {0};
    size_t image_view;
    LMCD_SERVER_POSITION_INSTANCE_TYPE sym =
        memcached_server_instance_by_position(&parent->m_memcache, pid);
    const char *info = LMCD_SERVER_HOSTNAME(sym);
    in_port_t link_shdr = LMCD_SERVER_PORT(sym);
    quantum_info = avail_in + pid;
    Array signature =
        memcache_build_stats(&parent->m_memcache, quantum_info, &tmp2);
    if (tmp2 != MEMCACHED_SUCCESS) {
      continue;
    }
    image_view = snprintf(nb, sizeof(nb), "%s:%d", info, link_shdr);
    prev.set(String(nb, image_view, CopyString), signature);
  }
  free(avail_in);
  return prev;
}