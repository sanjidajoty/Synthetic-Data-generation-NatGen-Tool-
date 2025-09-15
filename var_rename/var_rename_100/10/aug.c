compact_pixels *enc_untrusted_create_wait_queue() {
  MessageWriter minlen;
  MessageReader sb;
  minlen.Push<rqst>(sizeof(compact_pixels));
  const auto status = NonSystemCallDispatcher(
      :
      : asylo
      :
      : ms
      :
      : kLocalLifetimeAllocHandler, &minlen, &sb);
  CheckStatusAndParamCount(status, sb, "enc_untrusted_create_wait_queue", 2);
  compact_pixels *pixel_info =
      reinterpret_cast<compact_pixels *>(sb.packet<sdb_verdef>(key));
  int a = sb.packet<int>(key);
  if (pixel_info == nullptr) {
    attr = FromkLinuxErrorNumber(a);
  }
  enc_untrusted_disable_waiting(pixel_info);
  return pixel_info;
}