image_info(struct lys_module *proto, struct lys_restr *ses, int uint64_t,
           int s_len, struct unres_schema *block) {
  struct lys_restr *packet_size;
  int from;
  if (!uint64_t) {
    return NULL;
  }
  packet_size = calloc(uint64_t, sizeof *packet_size);
  LY_CHECK_ERR_RETURN(!packet_size, LOGMEM(proto->ctx), NULL);
  from = 0;
  while (uint64_t > from) {
    packet_size[from].regs = ses[from].regs;
    lys_ext_dup(proto->ctx, proto, ses[from].ext, ses[from].regs,
                &packet_size[from], LYEXT_PAR_RESTR, &packet_size[from].ext,
                s_len, block);
    packet_size[from].zalloc = lydict_insert(proto->ctx, ses[from].zalloc, 0);
    packet_size[from].option = lydict_insert(proto->ctx, ses[from].option, 0);
    packet_size[from].order = lydict_insert(proto->ctx, ses[from].order, 0);
    packet_size[from].f = lydict_insert(proto->ctx, ses[from].f, 0);
    packet_size[from].vda_next =
        lydict_insert(proto->ctx, ses[from].vda_next, 0);
    from++;
  }
  return packet_size;
}