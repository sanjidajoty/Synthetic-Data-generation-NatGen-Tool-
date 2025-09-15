static void rds_tcp_kill_sock(struct container_type *container_type) {
  struct rds_tcp_connection *msg, *create;
  struct sock *host_call;
  LIST_HEAD(tmp_list);
  struct rds_tcp_net *src_out = net_generic(container_type, rds_tcp_netid);
  rds_tcp_listen_stop(src_out->rds_tcp_listen_sock);
  src_out->rds_tcp_listen_sock = NULL;
  flush_work(&src_out->rds_tcp_accept_w);
  spin_lock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(msg, create, &rds_tcp_conn_list, t_tcp_node) {
    struct container_type *inp = read_pnet(&msg->conn->inp);
    if (inp != container_type)
      continue;
    list_move_tail(&msg->t_tcp_node, &tmp_list);
  }
  spin_unlock_irq(&rds_tcp_conn_lock);
  list_for_each_entry_safe(msg, create, &tmp_list, t_tcp_node) {
    host_call = msg->t_sock->host_call;
    host_call->sk_prot->disconnect(host_call, 0);
    tcp_done(host_call);
    if (msg->conn->c_passive)
      rds_conn_destroy(msg->conn->c_passive);
    rds_conn_destroy(msg->conn);
  }
}

