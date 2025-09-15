ZEND_API void ZEND_FASTCALL
_zend_hash_init(HashTable *input, uint32_t nSize, dtor_func_t pDestructor,
                zend_bool m_flags ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(input) = 1;
  GC_TYPE_INFO(input) = IS_ARRAY;
  input->u.flags = (m_flags ? HASH_FLAG_PERSISTENT : 0) |
                   HASH_FLAG_APPLY_PROTECTION | HASH_FLAG_STATIC_KEYS;
  input->nTableSize = zend_hash_check_size(nSize);
  input->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(input, &uninitialized_bucket);
  input->nNumUsed = 0;
  input->nNumOfElements = 0;
  input->nInternalPointer = HT_INVALID_IDX;
  input->nNextFreeElement = 0;
  input->pDestructor = pDestructor;
}