#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>

#include "os_libsymbols.h"
#include "recordManager.h"

// using the record lenfth defined in recordManager.h
#ifndef RECORD_DATA_LEN
#define RECORD_DATA_LEN 12
#endif

// Implementations of the locking region functions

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

// helper to set flock structure for either locking or unlocking a region
static void setupFlock(struct flock *fl, short type, int recordIndex)
{
	memset(fl, 0, sizeof(struct flock));
	fl->l_type = type;
	fl->l_whence = SEEK_SET;
	fl->l_start = recordIndex * RECORD_DATA_LEN;
	fl->l_len = RECORD_DATA_LEN;
}

// lock a region
OS_EXPORT int OS_C_DECL
rmLockRecord(RecordManager *db, int recordIndex)
{
	// setting up the flock structure
	struct flock fl;
	setupFlock(&fl, F_WRLCK, recordIndex);

	// attempt to acquire the lock, waiting if necessary
	if (fcntl(db->dataFD, F_SETLKW, &fl) == -1)
	{
		fprintf(stderr, "Error locking record %d: %s\n", recordIndex, strerror(errno));
		return -1;
	}

	return 0;
}

// unlock a region
OS_EXPORT int OS_C_DECL
rmUnlockRecord(RecordManager *db, int recordIndex)
{

	// setting up the flock structure to unlock
	struct flock fl;
	setupFlock(&fl, F_UNLCK, recordIndex);
	// attempt to release the lock
	if (fcntl(db->dataFD, F_SETLK, &fl) == -1)
	{
		fprintf(stderr, "Error unlocking record %d: %s\n", recordIndex, strerror(errno));
		return -1;
	}

	return 0;
}
