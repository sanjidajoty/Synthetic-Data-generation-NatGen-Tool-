static void ndpi_reset_packet_line_info(struct ndpi_packet_struct *pi) {
  pi->parsed_lines = 0, pi->empty_line_position_set = 0,
  pi->host_line.ptr = NULL, pi->host_line.retval = 0,
  pi->referer_line.ptr = NULL, pi->referer_line.retval = 0,
  pi->content_line.ptr = NULL, pi->content_line.retval = 0,
  pi->accept_line.ptr = NULL, pi->accept_line.retval = 0,
  pi->user_agent_line.ptr = NULL, pi->user_agent_line.retval = 0,
  pi->http_url_name.ptr = NULL, pi->http_url_name.retval = 0,
  pi->http_encoding.ptr = NULL, pi->http_encoding.retval = 0,
  pi->http_transfer_encoding.ptr = NULL, pi->http_transfer_encoding.retval = 0,
  pi->http_contentlen.ptr = NULL, pi->http_contentlen.retval = 0,
  pi->http_cookie.ptr = NULL, pi->http_cookie.retval = 0,
  pi->http_origin.retval = 0, pi->http_origin.ptr = NULL,
  pi->http_x_session_type.ptr = NULL, pi->http_x_session_type.retval = 0,
  pi->server_line.ptr = NULL, pi->server_line.retval = 0,
  pi->http_method.ptr = NULL, pi->http_method.retval = 0,
  pi->http_response.ptr = NULL, pi->http_response.retval = 0,
  pi->http_num_headers = 0;
}