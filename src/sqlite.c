//   ____  __   __        ______        __
//  / __ \/ /__/ /__ ___ /_  __/__ ____/ /
// / /_/ / / _  / -_|_-<_ / / / -_) __/ _ \
// \____/_/\_,_/\__/___(@)_/  \__/\__/_// /
//  ~~~ oldes.huhuman at gmail.com ~~~ /_/
//
// Project: Rebol/SQLite extension
// SPDX-License-Identifier: MIT
// ===========================================================================
// Entry points for the Rebol/SQLite extension module.
//
//   REB_EXT defined ... standalone sqlite-x64.rebx
//   REB_EXT absent .... compiled into the host
//
// One-time setup lives in Sqlite_Init(), called from the generated `_init`
// command when the module body evaluates - not from the entry points, so
// that `Options: [delay]` can postpone it until the module is imported.
//
// The entry points themselves (RX_Init, RX_Quit, RX_Abi, RX_Call of the
// library build, OS_Init_Ext_Sqlite of the embedded one) are generated into
// gen-sqlite.c. The library's RX_Quit calls Sqlite_Quit() - see `c-quit:` in
// the specification.
//

#include "gen-sqlite.h"
#include "sqlite.h"

// Symbols of the registered SQLite handle types. Declared in the generated
// header (from the spec's `c-header:`), defined here.
REBCNT Handle_SQLiteDB   = 0;
REBCNT Handle_SQLiteSTMT = 0;

// Temporary buffer used to pass exception messages back to the Rebol side.
char error_buffer[255];


// Registers the SQLiteDB and SQLiteSTMT handle types and starts SQLite up.
// Runs when the module body evaluates, so it happens at the same point in
// both build modes - and only on first import under `delay`.
//
// The get_path/set_path accessors are what make `db/filename` and `stmt/sql`
// work; the fields they accept come from the `handles:` block of the
// specification.
//
// Returns plain TRUE/FALSE, NOT an RXR_* code: RXR_FALSE is 3, which is
// truthy in C. The generated handler raises an error on FALSE, so the import fails.
int Sqlite_Init(void) {
	REBHSP spec;

	CLEARS(&spec);
	spec.size     = sizeof(SQLITE_CONTEXT);
	spec.free     = SQLiteDBHandle_free;
	spec.get_path = SQLiteDB_get_path;
	spec.set_path = SQLiteDB_set_path;
	Handle_SQLiteDB = RL_REGISTER_HANDLE_SPEC((REBYTE*)"sqlite-db", &spec, sizeof(spec));
	if (!IS_HANDLE_REGISTERED(Handle_SQLiteDB)) return FALSE;

	CLEARS(&spec);
	spec.size     = sizeof(SQLITE_STMT);
	spec.free     = SQLiteSTMTHandle_free;
	spec.get_path = SQLiteSTMT_get_path;
	// no settable fields on a statement
	Handle_SQLiteSTMT = RL_REGISTER_HANDLE_SPEC((REBYTE*)"sqlite-stmt", &spec, sizeof(spec));
	if (!IS_HANDLE_REGISTERED(Handle_SQLiteSTMT)) return FALSE;
	sqlite3_initialize();
	return TRUE;
}



// Called from the generated RX_Quit of the library build (`c-quit:` in the
// specification) - an embedded extension is never quit. Returns 0 when done.
int Sqlite_Quit(void) {
	debug_print("SQLite extension shutdown.\n", NULL);
	sqlite3_shutdown();
	return 0;
}