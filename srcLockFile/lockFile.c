#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <sys/file.h>

#include "os_libsymbols.h"
#include "recordManager.h"

// Implementations of the locking whole file functions
// same API as lock region, but locks the whole file

// open the database
OS_EXPORT int OS_C_DECL
rmOpenDb(RecordManager *db, char *name)
{
	// Open the database file
	db->dataFD = open(name, O_RDWR | O_CREAT);
	if (db->dataFD < 0)
	{
		fprintf(stderr, "Error opening database file '%s': %s\n", name, strerror(errno));
		return -1;
	}
	db->dataName = strdup(name);
	return 0;
}

// close the database
OS_EXPORT void OS_C_DECL
rmCloseDb(RecordManager *db)
{
	if (db->dataFD >= 0)
	{
		close(db->dataFD);
		db->dataFD = -1;
	}
	if (db->dataName != NULL)
	{
		free(db->dataName);
		db->dataName = NULL;
	}
}

// lock a file
OS_EXPORT int OS_C_DECL
rmLockRecord(RecordManager *db, int recordIndex)
{
   // ignoring the recordIndex since we are locking the whole file

   // using flock to lock the whole file (simpler than fcntl for regions)
   if (flock(db->dataFD, LOCK_EX) < 0)
   {
       fprintf(stderr, "Error locking file '%s': %s\n", db->dataName, strerror(errno));
       return -1;
   }

	return 0;
}

// unlock a file
OS_EXPORT int OS_C_DECL
rmUnlockRecord(RecordManager *db, int recordIndex)
{
   // ignoring the recordIndex since we are unlocking the whole file

   // using flock to unlock the whole file (simpler than fcntl for regions)
   if (flock(db->dataFD, LOCK_UN) < 0)
   {
       fprintf(stderr, "Error unlocking file '%s': %s\n", db->dataName, strerror(errno));
       return -1;
   }


	return 0;
}
