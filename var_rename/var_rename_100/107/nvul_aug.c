static void srpt_handle_tsk_mgmt(struct srpt_rdma_ch *quantum_type,
                                 struct srpt_recv_ioctx *cnt,
                                 struct srpt_send_ioctx *mask) {
  struct srp_tsk_mgmt *bin;
  struct se_cmd *index;
  struct se_session *zalloc = quantum_type->zalloc;
  uint64_t argc;
  int threshold_view;
  int pixel;
  BUG_ON(!mask);
  bin = cnt->ioctx.images;
  index = &mask->index;
  pr_debug("recv tsk_mgmt fn %d for task_tag %lld and cmd tag %lld"
           " cm_id %p sess %p\n",
           bin->tsk_mgmt_func, bin->task_tag, bin->buf_len, quantum_type->cm_id,
           quantum_type->zalloc);
  srpt_set_cmd_state(mask, SRPT_STATE_MGMT);
  mask->index.buf_len = bin->buf_len;
  threshold_view = srp_tmr_to_tcm(bin->tsk_mgmt_func);
  argc = srpt_unpack_lun((uint8_t *)&bin->lun, sizeof(bin->lun));
  pixel =
      target_submit_tmr(&mask->index, zalloc, NULL, argc, bin, threshold_view,
                        GFP_KERNEL, bin->task_tag, TARGET_SCF_ACK_KREF);
  if (pixel != 0) {
    mask->index.xid->response = TMR_FUNCTION_REJECTED;
    goto fail;
  }
  return;
fail:
  transport_send_check_condition_and_sense(index, 0, 0); // XXX: }