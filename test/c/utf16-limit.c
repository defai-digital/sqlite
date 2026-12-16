/*
** The author disclaims copyright to this source code.  In place of
** a legal notice, here is a blessing:
**
**    May you do good and not evil.
**    May you find forgiveness for yourself and forgive others.
**    May you share freely, never taking more than you give.
*/
#include "sqlite3.h"
#include <stdio.h>

#ifndef SQLITE_OMIT_UTF16
static void testFunc(sqlite3_context *ctx, int argc, sqlite3_value **argv){
  (void)argc;
  (void)argv;
  sqlite3_result_int(ctx, 1);
}

static int testColl(void *unused, int n1, const void *s1, int n2,
                    const void *s2){
  (void)unused;
  (void)s1;
  (void)s2;
  return (n1>n2)-(n1<n2);
}

static int checkResult(sqlite3 *db, const char *api, int rc){
  int err = sqlite3_errcode(db);
  if( rc==SQLITE_TOOBIG && err==SQLITE_TOOBIG ) return 0;
  fprintf(stderr, "%s returned %d with error code %d\n", api, rc, err);
  return 1;
}
#endif

int main(void){
#ifndef SQLITE_OMIT_UTF16
  sqlite3 *db = 0;
  unsigned short zName[65];
  int i, rc, err;
  if( sqlite3_open(":memory:", &db)!=SQLITE_OK ){
    sqlite3_close(db);
    return 1;
  }
  for(i=0; i<64; i++) zName[i] = 'a';
  zName[64] = 0;

  /* 128 UTF-16 bytes exceed this limit while the UTF-8 name is valid. */
  sqlite3_limit(db, SQLITE_LIMIT_LENGTH, 100);
  rc = sqlite3_create_function16(db, zName, 0, SQLITE_UTF16,
                                 0, testFunc, 0, 0);
  err = checkResult(db, "sqlite3_create_function16()", rc);
  rc = sqlite3_create_collation16(db, zName, SQLITE_UTF16, 0, testColl);
  err |= checkResult(db, "sqlite3_create_collation16()", rc);
  rc = sqlite3_create_function16(db, 0, 0, SQLITE_UTF16, 0, testFunc, 0, 0);
  err |= rc!=SQLITE_MISUSE;
  rc = sqlite3_create_collation16(db, 0, SQLITE_UTF16, 0, testColl);
  err |= rc!=SQLITE_MISUSE;
  zName[1] = 0;
  rc = sqlite3_create_function16(db, zName, 0, SQLITE_UTF16,
                                 0, testFunc, 0, 0);
  err |= rc!=SQLITE_OK;
  rc = sqlite3_create_collation16(db, zName, SQLITE_UTF16, 0, testColl);
  err |= rc!=SQLITE_OK;
  err |= sqlite3_close(db)!=SQLITE_OK;
  return err;
#else
  return 0;
#endif
}
