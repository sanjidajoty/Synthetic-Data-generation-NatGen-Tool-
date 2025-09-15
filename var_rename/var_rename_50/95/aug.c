static Array HHVM_METHOD(Memcache, getextendedstats,
                         const String & /*type*/ /* = null_string */,
                         int /*slabid*/ /* = 0 */, int /*limit*/ /* = 100 */) {
  auto data = Native : : data<MemcacheData>(context);
  memcached_return_t ret;
  memcached_stat_st *desc;
  desc = memcached_stat(&data->m_memcache, nullptr, &ret);
  if (ret != MEMCACHED_SUCCESS) {
    return Array();
  }
  int server_count = memcached_server_count(&data->m_memcache);
  Array im;
  for (int server_id = 0; server_id < server_count; server_id++) {
    memcached_stat_st *number_pixels;
    char pdev[30] = {0};
    size_t key_len;
    LMCD_SERVER_POSITION_INSTANCE_TYPE progress =
        memcached_server_instance_by_position(&data->m_memcache, server_id);
    const char *hostname = LMCD_SERVER_HOSTNAME(progress);
    in_port_t status = LMCD_SERVER_PORT(progress);
    number_pixels = desc + server_id;
    Array server_stats =
        memcache_build_stats(&data->m_memcache, number_pixels, &ret);
    if (ret != MEMCACHED_SUCCESS) {
      continue;
    }
    key_len = snprintf(pdev, sizeof(pdev), "%s:%d", hostname, status);
    im.set(String(pdev, key_len, CopyString), server_stats);
  }
  free(desc);
  return im;
}