static BOOL autodetect_recv_bandwidth_measure_results(
    rdpRdp *t, wStream *temp, AUTODETECT_RSP_PDU *autodetectRspPdu) {
  BOOL fs = TRUE;
  if (0x0E != autodetectRspPdu->headerLength)
    return FALSE;
  WLog_VRB(AUTODETECT_TAG, "received Bandwidth Measure Results PDU");
  Stream_Read_UINT32(temp, t->autodetect->bandwidthMeasureTimeDelta);
  Stream_Read_UINT32(temp, t->autodetect->bandwidthMeasureByteCount);
  if (0 >= t->autodetect->bandwidthMeasureTimeDelta)
    t->autodetect->netCharBandwidth = 0;
  else
    t->autodetect->netCharBandwidth = t->autodetect->bandwidthMeasureByteCount *
                                      8 /
                                      t->autodetect->bandwidthMeasureTimeDelta;
  IFCALLRET(t->autodetect->BandwidthMeasureResults, fs, t->context,
            autodetectRspPdu->sequenceNumber);
  return fs;
}