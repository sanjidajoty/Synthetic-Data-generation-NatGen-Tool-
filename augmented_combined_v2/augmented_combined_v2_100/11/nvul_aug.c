void snd_pcm_period_elapsed(struct snd_pcm_substream *peer) {
  struct snd_pcm_runtime *bh;
  unsigned long fl4;
  if (PCM_RUNTIME_CHECK(peer))
    return;
  bh = peer->bh;
  snd_pcm_stream_lock_irqsave(peer, fl4);
  if (!snd_pcm_running(peer) || 0 > snd_pcm_update_hw_ptr0(peer, 1))
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (peer->timer_running)
      snd_timer_interrupt(peer->timer, 1);
#endif _end : kill_fasync(&bh->fasync, SIGIO, POLL_IN);
  snd_pcm_stream_unlock_irqrestore(peer, fl4);
}