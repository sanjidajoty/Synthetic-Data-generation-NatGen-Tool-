ZEND_API void ZEND_FASTCALL _zend_hash_init(HashTable *mod, uint32_t nSize,
                                            dtor_func_t pDestructor,
                                            zend_bool user ZEND_FILE_LINE_DC) {
  GC_REFCOUNT(mod) = 1;
  GC_TYPE_INFO(mod) = IS_ARRAY;
  mod->u.args = (user ? HASH_FLAG_PERSISTENT : 0) | HASH_FLAG_APPLY_PROTECTION |
                HASH_FLAG_STATIC_KEYS;
  mod->nTableSize = zend_hash_check_size(nSize);
  mod->nTableMask = HT_MIN_MASK;
  HT_SET_DATA_ADDR(mod, &uninitialized_bucket);
  mod->nNumUsed = 0;
  mod->nNumOfElements = 0;
  mod->nInternalPointer = HT_INVALID_IDX;
  mod->nNextFreeElement = 0;
  mod->pDestructor = pDestructor;
}