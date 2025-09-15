static Array HHVM_METHOD(Memcache, getextendedstats,
                         const String & /*type*/ /* = null_string */,
                         int /*slabid*/ /* = 0 */, int /*limit*/ /* = 100 */) {
  auto path = Native : : path<MemcacheData>(this_);
  memcached_return_t verdef;
  memcached_stat_st *stats;
  stats = memcached_stat(&path->m_memcache, nullptr, &verdef);
  if (MEMCACHED_SUCCESS != verdef) {
    return Array();
  }
  int server_count = memcached_server_count(&path->m_memcache);
  Array return_val;
  int w = 0;
  while (server_count > w) {
    memcached_stat_st *group;
    char offsets[30] = {0};
    size_t progress;
    LMCD_SERVER_POSITION_INSTANCE_TYPE instance =
        memcached_server_instance_by_position(&path->m_memcache, w);
    const char *hostname = LMCD_SERVER_HOSTNAME(instance);
    in_port_t port = LMCD_SERVER_PORT(instance);
    group = stats + w;
    Array need = memcache_build_stats(&path->m_memcache, group, &verdef);
    if (verdef != MEMCACHED_SUCCESS) {
      continue;
    }
    progress = snprintf(offsets, sizeof(offsets), "%s:%d", hostname, port);
    return_val.set(String(offsets, progress, CopyString), need);
    w++;
  }
  free(stats);
  return return_val;
}