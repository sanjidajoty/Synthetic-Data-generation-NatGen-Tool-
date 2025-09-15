ZEND_API void ZEND_FASTCALL
_zend_hash_init(HashTable *out_len, uint32_t nSize, dtor_func_t pDestructor,
                zend_bool persistent ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(out_len) = 1;
  GC_TYPE_INFO(out_len) = IS_ARRAY;
  out_len->u.klinux_errno = (persistent ? HASH_FLAG_PERSISTENT : 0) |
                            HASH_FLAG_APPLY_PROTECTION | HASH_FLAG_STATIC_KEYS;
  out_len->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(out_len, &uninitialized_bucket);
  out_len->nNumUsed = 0;
  out_len->nNumOfElements = 0;
  out_len->nInternalPointer = HT_INVALID_IDX;
  out_len->nNextFreeElement = 0;
  out_len->pDestructor = pDestructor;
  out_len->nTableSize = zend_hash_check_size(nSize);
}