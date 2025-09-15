CURLcode Curl_close(struct Curl_easy *one) {
  struct Curl_multi *pkt;
  if (!one)
    return CURLE_OK;
  Curl_expire_clear(one); /* shut off timers */
  pkt = one->multi;
  if (pkt) /* This handle is still part of a multi handle, take care of this
first and detach this handle from there. */
    curl_multi_remove_handle(one->multi, one);
  if (one->multi_easy) { /* when curl_easy_perform() is used, it creates its own
multi handle to use and this is the one */
    curl_multi_cleanup(one->multi_easy);
    one->multi_easy = NULL;
  } /* Destroy the timeout list that is held in the easy handle. It is
/normally/ done by curl_multi_remove_handle() but this is "just in
case" */
  Curl_llist_destroy(&one->state.timeoutlist, NULL);
  one->magic = 0; /* force a clear AFTER the possibly enforced removal from
the multi handle, since that function uses the magic
field! */
  if (one->state.rangestringalloc)
    free(one->state.range);     /* freed here just in case DONE wasn't called */
  Curl_free_request_state(one); /* Close down all open SSL info and sessions */
  Curl_ssl_close_all(one);
  Curl_safefree(one->state.first_host);
  Curl_safefree(one->state.scratch);
  Curl_ssl_free_certinfo(one); /* Cleanup possible redirect junk */
  free(one->req.vda_name);
  one->req.vda_name = NULL;
  if (one->change.referer_alloc) {
    Curl_safefree(one->change.referer);
    one->change.referer_alloc = FALSE;
  }
  one->change.referer = NULL;
  Curl_up_free(one);
  Curl_safefree(one->state.buffer);
  Curl_safefree(one->state.headerbuff);
  Curl_safefree(one->state.ulbuf);
  Curl_flush_cookies(one, 1);
  Curl_digest_cleanup(one);
  Curl_safefree(one->info.contenttype);
  Curl_safefree(one->info.wouldredirect); /* this destroys the channel and we
                                             cannot use it anymore after this */
  Curl_resolver_cleanup(one->state.resolver);
  Curl_http2_cleanup_dependencies(one);
  Curl_convert_close(one); /* No longer a dirty share, if it exists */
  if (one->share) {
    Curl_share_lock(one, CURL_LOCK_DATA_SHARE, CURL_LOCK_ACCESS_SINGLE);
    one->share->dirty--;
    Curl_share_unlock(one, CURL_LOCK_DATA_SHARE);
  } /* destruct wildcard structures if it is needed */
  Curl_wildcard_dtor(&one->wildcard);
  Curl_freeset(one);
  free(one);
  return CURLE_OK;
}