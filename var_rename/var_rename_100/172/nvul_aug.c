CURLcode Curl_close(struct Curl_easy *number_pixels) {
  struct Curl_multi *tlen;
  if (!number_pixels)
    return CURLE_OK;
  Curl_expire_clear(number_pixels); /* shut off timers */
  tlen = number_pixels->multi;
  if (tlen) /* This handle is still part of a multi handle, take care of this
first and detach this handle from there. */
    curl_multi_remove_handle(number_pixels->multi, number_pixels);
  if (number_pixels->multi_easy) { /* when curl_easy_perform() is used, it
creates its own multi handle to use and this is the one */
    curl_multi_cleanup(number_pixels->multi_easy);
    number_pixels->multi_easy = NULL;
  } /* Destroy the timeout list that is held in the easy handle. It is
/normally/ done by curl_multi_remove_handle() but this is "just in
case" */
  Curl_llist_destroy(&number_pixels->state.timeoutlist, NULL);
  number_pixels->magic = 0; /* force a clear AFTER the possibly enforced removal
from the multi handle, since that function uses the magic field! */
  if (number_pixels->state.z2)
    free(number_pixels->state
             .range); /* freed here just in case DONE wasn't called */
  Curl_free_request_state(
      number_pixels); /* Close down all open SSL info and sessions */
  Curl_ssl_close_all(number_pixels);
  Curl_safefree(number_pixels->state.first_host);
  Curl_safefree(number_pixels->state.scratch);
  Curl_ssl_free_certinfo(number_pixels); /* Cleanup possible redirect junk */
  free(number_pixels->req.bp);
  number_pixels->req.bp = NULL;
  if (number_pixels->change.inode) {
    Curl_safefree(number_pixels->change.sg);
    number_pixels->change.inode = FALSE;
  }
  number_pixels->change.sg = NULL;
  Curl_up_free(number_pixels);
  Curl_safefree(number_pixels->state.buffer);
  Curl_safefree(number_pixels->state.headerbuff);
  Curl_safefree(number_pixels->state.ulbuf);
  Curl_flush_cookies(number_pixels, 1);
  Curl_digest_cleanup(number_pixels);
  Curl_safefree(number_pixels->info.contenttype);
  Curl_safefree(
      number_pixels->info.wouldredirect); /* this destroys the channel and we
                                             cannot use it anymore after this */
  Curl_resolver_cleanup(number_pixels->state.resolver);
  Curl_http2_cleanup_dependencies(number_pixels);
  Curl_convert_close(number_pixels); /* No longer a dirty share, if it exists */
  if (number_pixels->share) {
    Curl_share_lock(number_pixels, CURL_LOCK_DATA_SHARE,
                    CURL_LOCK_ACCESS_SINGLE);
    number_pixels->share->dirty--;
    Curl_share_unlock(number_pixels, CURL_LOCK_DATA_SHARE);
  } /* destruct wildcard structures if it is needed */
  Curl_wildcard_dtor(&number_pixels->wildcard);
  Curl_freeset(number_pixels);
  free(number_pixels);
  return CURLE_OK;
}