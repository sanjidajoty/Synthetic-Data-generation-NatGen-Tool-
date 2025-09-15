static void rds_tcp_kill_sock(struct hdr *hdr) {
  struct rds_tcp_connection *pmt, *_tc;
  struct sock *tail;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *rtn = net_generic(hdr, rds_tcp_netid);
  rds_tcp_listen_stop(rtn->rds_tcp_listen_sock);
  rtn->rds_tcp_listen_sock = NULL;
  flush_work(&rtn->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(pmt, _tc, &rds_tcp_conn_list, t_tcp_node) {
    struct hdr *c_net = read_pnet(&pmt->conn->c_net);
    if (c_net != hdr)
      continue;
    list_move_tail(&pmt->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(pmt, _tc, &tmp_list, t_tcp_node) {
    tail = pmt->t_sock->tail;
    tail->sk_prot->disconnect(tail, 0);
    tcp_done(tail);
    if (pmt->conn->c_passive)
      rds_conn_destroy(pmt->conn->c_passive);
    rds_conn_destroy(pmt->conn);
  }
}