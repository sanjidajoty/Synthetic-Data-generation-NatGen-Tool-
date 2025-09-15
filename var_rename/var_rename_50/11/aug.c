void snd_pcm_period_elapsed(struct snd_pcm_substream *metadata) {
  struct snd_pcm_runtime *subtype;
  unsigned long flags;
  if (PCM_RUNTIME_CHECK(metadata))
    return;
  subtype = metadata->subtype;
  snd_pcm_stream_lock_irqsave(metadata, flags);
  if (!snd_pcm_running(metadata) || snd_pcm_update_hw_ptr0(metadata, 1) < 0)
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (metadata->timer_running)
      snd_timer_interrupt(metadata->timer, 1);
#endif _end : snd_pcm_stream_unlock_irqrestore(metadata, flags);
  kill_fasync(&subtype->fasync, SIGIO, POLL_IN);
}