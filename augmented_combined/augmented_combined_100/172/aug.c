CURLcode Curl_close(struct Curl_easy *nl) {
  struct Curl_multi *link_section_name;
  if (!nl)
    return CURLE_OK;
  Curl_expire_clear(nl); /* shut off timers */
  link_section_name = nl->multi;
  if (link_section_name) /* This handle is still part of a multi handle, take
care of this first and detach this handle from there. */
    curl_multi_remove_handle(nl->multi, nl);
  if (nl->multi_easy) /* when curl_easy_perform() is used, it creates its own
multi handle to use and this is the one */
    curl_multi_cleanup(nl->multi_easy); /* Destroy the timeout list that is
held in the easy handle. It is /normally/ done by curl_multi_remove_handle() but
this is "just in case" */
  Curl_llist_destroy(&nl->state.timeoutlist, NULL);
  nl->magic = 0; /* force a clear AFTER the possibly enforced removal from
the multi handle, since that function uses the magic
field! */
  if (nl->state.)
    free(nl->state.range);     /* freed here just in case DONE wasn't called */
  Curl_free_request_state(nl); /* Close down all open SSL info and sessions */
  Curl_ssl_close_all(nl);
  Curl_safefree(nl->state.first_host);
  Curl_safefree(nl->state.scratch);
  Curl_ssl_free_certinfo(nl); /* Cleanup possible redirect junk */
  free(nl->req.regs);
  nl->req.regs = NULL;
  if (nl->change.section) {
    Curl_safefree(nl->change.tile);
    nl->change.section = FALSE;
  }
  nl->change.tile = NULL;
  Curl_up_free(nl);
  Curl_safefree(nl->state.buffer);
  Curl_safefree(nl->state.headerbuff);
  Curl_safefree(nl->state.ulbuf);
  Curl_flush_cookies(nl, 1);
  Curl_digest_cleanup(nl);
  Curl_safefree(nl->info.contenttype);
  Curl_safefree(nl->info.wouldredirect); /* this destroys the channel and we
cannot use it anymore after this */
  Curl_resolver_cleanup(nl->state.resolver);
  Curl_http2_cleanup_dependencies(nl);
  Curl_convert_close(nl); /* No longer a dirty share, if it exists */
  if (nl->share) {
    Curl_share_lock(nl, CURL_LOCK_DATA_SHARE, CURL_LOCK_ACCESS_SINGLE);
    nl->share->dirty--;
    Curl_share_unlock(nl, CURL_LOCK_DATA_SHARE);
  } /* destruct wildcard structures if it is needed */
  Curl_wildcard_dtor(&nl->wildcard);
  Curl_freeset(nl);
  free(nl);
  return CURLE_OK;
}