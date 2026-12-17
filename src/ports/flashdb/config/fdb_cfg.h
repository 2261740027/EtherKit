#ifndef ETHERKIT_FDB_CFG_H_
#define ETHERKIT_FDB_CFG_H_

#define FDB_USING_KVDB
#define FDB_USING_FAL_MODE
#define FDB_WRITE_GRAN 1
#define FDB_PRINT(...) ((void) 0)

/* Boot reads are infrequent. Have FlashDB check the record CRC on lookup. */
#define FDB_KV_CACHE_TABLE_SIZE 0
#define FDB_SECTOR_CACHE_TABLE_SIZE 0

#endif
