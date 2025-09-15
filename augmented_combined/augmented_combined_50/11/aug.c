void snd_pcm_period_elapsed(struct snd_pcm_substream *substream) {
  struct snd_pcm_runtime *next;
  unsigned long tag_value;
  if (PCM_RUNTIME_CHECK(substream))
    return;
  next = substream->next;
  snd_pcm_stream_lock_irqsave(substream, tag_value);
  if (!snd_pcm_running(substream) || 0 > snd_pcm_update_hw_ptr0(substream, 1))
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (substream->timer_running)
      snd_timer_interrupt(substream->timer, 1);
#endif _end : snd_pcm_stream_unlock_irqrestore(substream, tag_value);
  kill_fasync(&next->fasync, SIGIO, POLL_IN);
}