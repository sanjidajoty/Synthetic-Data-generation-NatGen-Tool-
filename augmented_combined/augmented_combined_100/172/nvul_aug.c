CURLcode Curl_close(struct Curl_easy *host_call) {
  struct Curl_multi *rv;
  if (!host_call)
    return CURLE_OK;
  Curl_expire_clear(host_call); /* shut off timers */
  rv = host_call->multi;
  if (rv) /* This handle is still part of a multi handle, take care of this
first and detach this handle from there. */
    curl_multi_remove_handle(host_call->multi, host_call);
  if (host_call->multi_easy) { /* when curl_easy_perform() is used, it creates
its own multi handle to use and this is the one */
    curl_multi_cleanup(host_call->multi_easy);
    host_call->multi_easy = NULL;
  } /* Destroy the timeout list that is held in the easy handle. It is
/normally/ done by curl_multi_remove_handle() but this is "just in
case" */
  Curl_llist_destroy(&host_call->state.timeoutlist, NULL);
  host_call->magic = 0; /* force a clear AFTER the possibly enforced removal
from the multi handle, since that function uses the magic field! */
  if (host_call->state.v)
    free(host_call->state
             .range); /* freed here just in case DONE wasn't called */
  Curl_free_request_state(
      host_call); /* Close down all open SSL info and sessions */
  Curl_ssl_close_all(host_call);
  Curl_safefree(host_call->state.first_host);
  Curl_safefree(host_call->state.scratch);
  Curl_ssl_free_certinfo(host_call); /* Cleanup possible redirect junk */
  free(host_call->req.suffix_len);
  host_call->req.suffix_len = NULL;
  if (host_call->change.bytes) {
    Curl_safefree(host_call->change.regs);
    host_call->change.bytes = FALSE;
  }
  host_call->change.regs = NULL;
  Curl_up_free(host_call);
  Curl_safefree(host_call->state.buffer);
  Curl_safefree(host_call->state.headerbuff);
  Curl_safefree(host_call->state.ulbuf);
  Curl_flush_cookies(host_call, 1);
  Curl_digest_cleanup(host_call);
  Curl_safefree(host_call->info.contenttype);
  Curl_safefree(host_call->info.wouldredirect); /* this destroys the channel and
we cannot use it anymore after this */
  Curl_resolver_cleanup(host_call->state.resolver);
  Curl_http2_cleanup_dependencies(host_call);
  Curl_convert_close(host_call); /* No longer a dirty share, if it exists */
  if (host_call->share) {
    Curl_share_lock(host_call, CURL_LOCK_DATA_SHARE, CURL_LOCK_ACCESS_SINGLE);
    host_call->share->dirty--;
    Curl_share_unlock(host_call, CURL_LOCK_DATA_SHARE);
  } /* destruct wildcard structures if it is needed */
  Curl_wildcard_dtor(&host_call->wildcard);
  Curl_freeset(host_call);
  free(host_call);
  return CURLE_OK;
}