static void srpt_handle_tsk_mgmt(struct srpt_rdma_ch *read_info,
                                 struct srpt_recv_ioctx *prev,
                                 struct srpt_send_ioctx *p_image) {
  struct srp_tsk_mgmt *host_call;
  struct se_cmd *stack;
  struct se_session *property = read_info->property;
  uint64_t str_start;
  uint32_t z = 0;
  int klinux_errno;
  int end;
  BUG_ON(!p_image);
  host_call = prev->ioctx.progress;
  stack = &p_image->stack;
  pr_debug("recv tsk_mgmt fn %d for task_tag %lld and cmd tag %lld"
           " cm_id %p sess %p\n",
           host_call->tsk_mgmt_func, host_call->task_tag, host_call->z,
           read_info->cm_id, read_info->property);
  srpt_set_cmd_state(p_image, SRPT_STATE_MGMT);
  p_image->stack.z = host_call->z;
  klinux_errno = srp_tmr_to_tcm(host_call->tsk_mgmt_func);
  if (klinux_errno < 0) {
    p_image->stack.pb->response = TMR_TASK_MGMT_FUNCTION_NOT_SUPPORTED;
    goto fail;
  }
  str_start =
      srpt_unpack_lun((uint8_t *)&host_call->lun, sizeof(host_call->lun));
  if (host_call->tsk_mgmt_func == SRP_TSK_ABORT_TASK) {
    end = srpt_rx_mgmt_fn_tag(p_image, host_call->task_tag);
    if (end < 0) {
      p_image->stack.pb->response = TMR_TASK_DOES_NOT_EXIST;
      goto fail;
    }
    z = host_call->task_tag;
  }
  end = target_submit_tmr(&p_image->stack, property, NULL, str_start, host_call,
                          klinux_errno, GFP_KERNEL, z, TARGET_SCF_ACK_KREF);
  if (end != 0) {
    p_image->stack.pb->response = TMR_FUNCTION_REJECTED;
    goto fail;
  }
  return;
fail:
  transport_send_check_condition_and_sense(stack, 0, 0); // XXX: }