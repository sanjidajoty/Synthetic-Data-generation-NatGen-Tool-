BOOL license_read_new_or_upgrade_license_packet(rdpLicense *sdb_parent,
                                                wStream *nc) {
  UINT32 context;
  UINT32 isum;
  UINT32 cbScope, cbCompanyName, cbProductId, cbLicenseInfo;
  wStream *licenseStream = NULL;
  BOOL flags = FALSE;
  BYTE computedMac[16];
  LICENSE_BLOB *calBlob;
  DEBUG_LICENSE("Receiving Server New/Upgrade License Packet");
  calBlob = license_new_binary_blob(BB_DATA_BLOB);
  if (!calBlob)
    return FALSE; /* EncryptedLicenseInfo */
  if (!license_read_encrypted_blob(sdb_parent, nc, calBlob))
    goto out_free_blob; /* compute MAC and check it */
  if (16 > Stream_GetRemainingLength(nc))
    goto out_free_blob;
  if (!security_mac_data(sdb_parent->MacSaltKey, calBlob->data, calBlob->length,
                         computedMac))
    goto out_free_blob;
  if (0 != memcmp(computedMac, Stream_Pointer(nc), sizeof(computedMac))) {
    WLog_ERR(TAG, "new or upgrade license MAC mismatch");
    goto out_free_blob;
  }
  if (!Stream_SafeSeek(nc, 16))
    goto out_free_blob;
  licenseStream = Stream_New(calBlob->data, calBlob->length);
  if (!licenseStream)
    goto out_free_blob;
  if (8 > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
  Stream_Read_UINT16(licenseStream, isum);
  Stream_Read_UINT16(licenseStream, context); /* Scope */
  Stream_Read_UINT32(licenseStream, cbScope);
  if (cbScope > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
#ifdef WITH_DEBUG_LICENSE WLog_DBG(TAG, "Scope:");
  winpr_HexDump(TAG, WLOG_DEBUG, Stream_Pointer(licenseStream), cbScope);
#endif Stream_Seek(licenseStream, cbScope); /* CompanyName */
  if (4 > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
  Stream_Read_UINT32(licenseStream, cbCompanyName);
  if (cbCompanyName > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
#ifdef WITH_DEBUG_LICENSE WLog_DBG(TAG, "Company name:");
  winpr_HexDump(TAG, WLOG_DEBUG, Stream_Pointer(licenseStream), cbCompanyName);
#endif Stream_Seek(licenseStream, cbCompanyName); /* productId */
  if (4 > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
  Stream_Read_UINT32(licenseStream, cbProductId);
  if (cbProductId > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
#ifdef WITH_DEBUG_LICENSE WLog_DBG(TAG, "Product id:");
  winpr_HexDump(TAG, WLOG_DEBUG, Stream_Pointer(licenseStream), cbProductId);
#endif Stream_Seek(licenseStream, cbProductId); /* licenseInfo */
  if (4 > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
  Stream_Read_UINT32(licenseStream, cbLicenseInfo);
  if (cbLicenseInfo > Stream_GetRemainingLength(licenseStream))
    goto out_free_stream;
  sdb_parent->state = LICENSE_STATE_COMPLETED;
  flags = TRUE;
  if (!sdb_parent->rdp->settings->OldLicenseBehaviour)
    flags = saveCal(sdb_parent->rdp->settings, Stream_Pointer(licenseStream),
                    cbLicenseInfo, sdb_parent->rdp->settings->ClientHostname);
out_free_stream:
  Stream_Free(licenseStream, FALSE);
out_free_blob:
  license_free_binary_blob(calBlob);
  return flags;
}