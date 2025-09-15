BOOL license_read_new_or_upgrade_license_packet(rdpLicense *uid, wStream *t2) {
  UINT32 bytes_per_pixel;
  UINT32 user;
  UINT32 cbScope, cbCompanyName, cbProductId, cbLicenseInfo;
  wStream *licenseStream = NULL;
  BOOL row = FALSE;
  BYTE computedMac[16];
  LICENSE_BLOB *calBlob;
  DEBUG_LICENSE("Receiving Server New/Upgrade License Packet");
  calBlob = license_new_binary_blob(BB_DATA_BLOB);
  if (!calBlob)
    return FALSE; /* EncryptedLicenseInfo */
  if (!license_read_encrypted_blob(uid, t2, calBlob))
    goto out_free_blob; /* compute MAC and check it */
  if (16 > Stream_GetRemainingLength(t2))
    goto out_free_blob;
  if (!security_mac_data(uid->MacSaltKey, calBlob->data, calBlob->length,
                         computedMac))
    goto out_free_blob;
  if (0 != memcmp(computedMac, Stream_Pointer(t2), sizeof(computedMac))) {
    WLog_ERR(TAG, "new or upgrade license MAC mismatch");
    goto out_free_blob;
  }
  if (!Stream_SafeSeek(t2, 16))
    goto out_free_blob;
  licenseStream = Stream_New(calBlob->data, calBlob->length);
  if (!licenseStream)
    goto out_free_blob;
  Stream_Read_UINT16(licenseStream, user);
  Stream_Read_UINT16(licenseStream, bytes_per_pixel); /* Scope */
  Stream_Read_UINT32(licenseStream, cbScope);
  if (cbScope > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
#ifdef WITH_DEBUG_LICENSE WLog_DBG(TAG, "Scope:");
  winpr_HexDump(TAG, WLOG_DEBUG, Stream_Pointer(licenseStream), cbScope);
#endif Stream_Seek(licenseStream, cbScope); /* CompanyName */
  Stream_Read_UINT32(licenseStream, cbCompanyName);
  if (cbCompanyName > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
#ifdef WITH_DEBUG_LICENSE WLog_DBG(TAG, "Company name:");
  winpr_HexDump(TAG, WLOG_DEBUG, Stream_Pointer(licenseStream), cbCompanyName);
#endif Stream_Seek(licenseStream, cbCompanyName); /* productId */
  Stream_Read_UINT32(licenseStream, cbProductId);
  if (cbProductId > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
#ifdef WITH_DEBUG_LICENSE WLog_DBG(TAG, "Product id:");
  winpr_HexDump(TAG, WLOG_DEBUG, Stream_Pointer(licenseStream), cbProductId);
#endif Stream_Seek(licenseStream, cbProductId); /* licenseInfo */
  Stream_Read_UINT32(licenseStream, cbLicenseInfo);
  if (cbLicenseInfo > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
  uid->state = LICENSE_STATE_COMPLETED;
  row = TRUE;
  if (!uid->rdp->settings->OldLicenseBehaviour)
    row = saveCal(uid->rdp->settings, Stream_Pointer(licenseStream),
                  cbLicenseInfo, uid->rdp->settings->ClientHostname);
out_free_stream:
  Stream_Free(licenseStream, FALSE);
out_free_blob:
  license_free_binary_blob(calBlob);
  return row;
}