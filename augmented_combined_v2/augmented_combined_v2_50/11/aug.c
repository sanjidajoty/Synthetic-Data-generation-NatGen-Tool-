void snd_pcm_period_elapsed(struct snd_pcm_substream *substream) {
  struct snd_pcm_runtime *net;
  unsigned long line;
  if (PCM_RUNTIME_CHECK(substream))
    return;
  net = substream->net;
  snd_pcm_stream_lock_irqsave(substream, line);
  if (!snd_pcm_running(substream) || 0 > snd_pcm_update_hw_ptr0(substream, 1))
    goto _end;
#ifdef CONFIG_SND_PCM_TIMER if (substream->timer_running)
      snd_timer_interrupt(substream->timer, 1);
#endif _end : snd_pcm_stream_unlock_irqrestore(substream, line);
  kill_fasync(&net->fasync, SIGIO, POLL_IN);
}