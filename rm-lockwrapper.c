#include <errno.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>

#include "os_defs.h"
#include "recordManager.h"

/* Load the module and prepare for calls */
LockModuleRef
loadLockModule(char *lockModuleName)
{
	// only if module name does not specify which system lib, add suffix
	//  check if it already has .so or .dylib
	const char *suffix = strrchr(lockModuleName, '.');
	if (suffix == NULL || (strcmp(suffix, ".so") != 0 && strcmp(suffix, ".dylib") != 0))
	{
		// add suffix
		char fullModuleName[256];

		// if linux for loading shared libraries
		#ifdef OS_LINUX
				// add .so at the end
				snprintf(fullModuleName, sizeof(fullModuleName), "lib/lib%s.so", lockModuleName);
				void *libHandle = dlopen(fullModuleName, RTLD_NOW);

				if (!libHandle)
				{
					fprintf(stderr, "Error loading lock module '%s': %s\n",
							lockModuleName, dlerror());
					return NULL;
				}

				//fprintf(stderr, "Loaded lock module: %s\n", fullModuleName);
				return libHandle;
		#elif defined(OS_DARWIN)
				// add .dylib at the end
				snprintf(fullModuleName, sizeof(fullModuleName), "lib/lib%s.dylib", lockModuleName);
				void *libHandle = dlopen(fullModuleName, RTLD_NOW);
				
				if (!libHandle)
				{
					fprintf(stderr, "Error loading lock module '%s': %s\n",
							lockModuleName, dlerror());
					return NULL;
				}

				//fprintf(stderr, "Loaded lock module: %s\n", fullModuleName);
				return libHandle;
		#else
				// other OS not implemented
				//fprintf(stderr, "Error: OS not supported for lock module loading\n");
				return NULL;
		#endif
	}
	else
	{
		// already has suffix, load directly
		void *libHandle = dlopen(lockModuleName, RTLD_NOW);
		if (!libHandle)
		{
			fprintf(stderr, "Error loading lock module '%s': %s\n",
					  lockModuleName, dlerror());
			return NULL;
		}

		//fprintf(stderr, "Loaded lock module: %s\n", lockModuleName);
		return libHandle;
	}
}

/** clean up and unload lock module */
void unloadLockModule(LockModuleRef lockModule)
{
	if (lockModule != NULL)
	{
		dlclose(lockModule);
	}
}

/**
 ** Open up the database using the module we have loaded
 **/
int rmOpenDatabase(LockModuleRef lockModule, char *name, RecordManager *db)
{

	// calling the open function from the loaded module
	// get the symbol for the open function
	openRecordManagerFN openFn = (openRecordManagerFN)dlsym(lockModule, "rmOpenDb");
	if (openFn == NULL)
	{
		fprintf(stderr, "Error: cannot find symbol 'rmOpenDb' in lock module: %s\n",
				  dlerror());
		return -1;
	}

	// call the open function
	if (openFn(db, name) < 0){
		fprintf(stderr, "Error: failed to open database '%s' using lock module\n", name);
		return -1;
	}

	//test print
	//printf("Database '%s' opened successfully with dataFD=%d\n", db->dataName, db->dataFD);

	return 1;
}

/** close up the database */
int rmCloseDatabase(LockModuleRef lockModule, RecordManager *db)
{

	// calling the close function from the loaded module
	// get the symbol for the close function
	closeRecordManagerFN closeFn = (closeRecordManagerFN)dlsym(lockModule, "rmCloseDb");
	if (closeFn == NULL)
	{
		fprintf(stderr, "Error: cannot find symbol 'rmCloseDb' in lock module: %s\n",
				  dlerror());
		return -1;
	}

	// call the close function
	closeFn(db);

	return (-1);
}

/** call for the locking activity to happen via the library */
int rmRequestLock(LockModuleRef lockModule, RecordManager *db, int recordId)
{
	int status = -1;
	
	// getting the symbol for the lock function
	lockRecordFn lockFn = (lockRecordFn)dlsym(lockModule, "rmLockRecord");
	if (lockFn == NULL)
	{
		fprintf(stderr, "Error: cannot find symbol 'rmLockRecord' in lock module: %s\n",
				  dlerror());
		return status;
	}

	// call the lock function
	status = lockFn(db, recordId);

	return status;
}

/** call for the locking activity to happen via the library */
int rmReleaseLock(LockModuleRef lockModule, RecordManager *db, int recordId)
{
	int status = -1;
	
	// getting the symbol for the unlock function
	unlockRecordFn unlockFn = (unlockRecordFn)dlsym(lockModule, "rmUnlockRecord");
	if (unlockFn == NULL)
	{
		fprintf(stderr, "Error: cannot find symbol 'rmUnlockRecord' in lock module: %s\n",
				  dlerror());	
		return status;
	}

	// call the unlock function
	status = unlockFn(db, recordId);

	return status;
}
