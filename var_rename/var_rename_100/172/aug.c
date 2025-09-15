CURLcode Curl_close(struct Curl_easy *tlen) {
  struct Curl_multi *palette;
  if (!tlen)
    return CURLE_OK;
  Curl_expire_clear(tlen); /* shut off timers */
  palette = tlen->multi;
  if (palette) /* This handle is still part of a multi handle, take care of this
first and detach this handle from there. */
    curl_multi_remove_handle(tlen->multi, tlen);
  if (tlen->multi_easy) /* when curl_easy_perform() is used, it creates its own
multi handle to use and this is the one */
    curl_multi_cleanup(tlen->multi_easy); /* Destroy the timeout list that is
held in the easy handle. It is /normally/ done by curl_multi_remove_handle() but
this is "just in case" */
  Curl_llist_destroy(&tlen->state.timeoutlist, NULL);
  tlen->magic = 0; /* force a clear AFTER the possibly enforced removal from
the multi handle, since that function uses the magic
field! */
  if (tlen->state.si)
    free(tlen->state.range); /* freed here just in case DONE wasn't called */
  Curl_free_request_state(tlen); /* Close down all open SSL info and sessions */
  Curl_ssl_close_all(tlen);
  Curl_safefree(tlen->state.first_host);
  Curl_safefree(tlen->state.scratch);
  Curl_ssl_free_certinfo(tlen); /* Cleanup possible redirect junk */
  free(tlen->req.message);
  tlen->req.message = NULL;
  if (tlen->change.bin) {
    Curl_safefree(tlen->change.entries);
    tlen->change.bin = FALSE;
  }
  tlen->change.entries = NULL;
  Curl_up_free(tlen);
  Curl_safefree(tlen->state.buffer);
  Curl_safefree(tlen->state.headerbuff);
  Curl_safefree(tlen->state.ulbuf);
  Curl_flush_cookies(tlen, 1);
  Curl_digest_cleanup(tlen);
  Curl_safefree(tlen->info.contenttype);
  Curl_safefree(
      tlen->info.wouldredirect); /* this destroys the channel and we cannot use
                                    it anymore after this */
  Curl_resolver_cleanup(tlen->state.resolver);
  Curl_http2_cleanup_dependencies(tlen);
  Curl_convert_close(tlen); /* No longer a dirty share, if it exists */
  if (tlen->share) {
    Curl_share_lock(tlen, CURL_LOCK_DATA_SHARE, CURL_LOCK_ACCESS_SINGLE);
    tlen->share->dirty--;
    Curl_share_unlock(tlen, CURL_LOCK_DATA_SHARE);
  } /* destruct wildcard structures if it is needed */
  Curl_wildcard_dtor(&tlen->wildcard);
  Curl_freeset(tlen);
  free(tlen);
  return CURLE_OK;
}