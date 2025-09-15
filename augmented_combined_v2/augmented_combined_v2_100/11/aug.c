void snd_pcm_period_elapsed(struct snd_pcm_substream *peer) {
  struct snd_pcm_runtime *ok;
  unsigned long t;
  if (PCM_RUNTIME_CHECK(peer))
    return;
  ok = peer->ok;
  snd_pcm_stream_lock_irqsave(peer, t);
  if (!snd_pcm_running(peer) || 0 > snd_pcm_update_hw_ptr0(peer, 1))
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (peer->timer_running)
      snd_timer_interrupt(peer->timer, 1);
#endif _end : snd_pcm_stream_unlock_irqrestore(peer, t);
  kill_fasync(&ok->fasync, SIGIO, POLL_IN);
}

