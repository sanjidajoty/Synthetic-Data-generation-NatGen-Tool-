static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *source, wStream *name, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL ch = TRUE;
  if (0x0E != autodetectRspPdu->headerLength)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  if (8 > Stream_GetRemainingLength(name))
    return -1;
  Stream_Read_UINT32(name, source->autodetect->bandwidthMeasureTimeDelta);
  Stream_Read_UINT32(name, source->autodetect->bandwidthMeasureByteCount);
  if (0 >= source->autodetect->bandwidthMeasureTimeDelta)
    source->autodetect->netCharBandwidth = 0;
  else
    source->autodetect->netCharBandwidth =
        source->autodetect->bandwidthMeasureByteCount * 8 /
        source->autodetect->bandwidthMeasureTimeDelta;
  IFCALLRET(source->autodetect->BandwidthMeasureResults, ch, source->context,
            autodetectRspPdu->sequenceNumber);
  return ch;
}