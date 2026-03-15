#include "../../core/headers/veldra_c_api.h"

// Define to correctly link Lua depending on compiling environment.
// Usually Lua includes look like this:
extern "C" {
    #include <lua.h>
    #include <lualib.h>
    #include <lauxlib.h>
}

#include <iostream>

// Name of the userdata metatable mapping
#define VELDRA_MT "VeldraDB_MT"

extern "C" {

// VeldraDB mapping structure inside Lua
typedef struct {
    VeldraDB* db;
} l_veldradb;

// veldra.new() -> db
static int l_veldra_new(lua_State* L) {
    VeldraDB* instance = veldra_init();
    if (!instance) {
        return luaL_error(L, "Failed to initialize VeldraDB: %s", veldra_get_last_error());
    }

    // Allocate userdata in Lua
    l_veldradb* ud = (l_veldradb*)lua_newuserdata(L, sizeof(l_veldradb));
    ud->db = instance;

    // Set the metatable so Lua knows what methods to call
    luaL_getmetatable(L, VELDRA_MT);
    lua_setmetatable(L, -2);

    return 1; // Return the userdata object
}

// db:query("FIND entities...") -> string
static int l_veldra_query(lua_State* L) {
    l_veldradb* ud = (l_veldradb*)luaL_checkudata(L, 1, VELDRA_MT);
    luaL_argcheck(L, ud->db != nullptr, 1, "VeldraDB instance closed");

    const char* sql = luaL_checkstring(L, 2);

    VeldraResult* result = veldra_query(ud->db, sql);
    if (!result) {
        return luaL_error(L, "Query failed: %s", veldra_get_last_error());
    }

    const char* text_output = veldra_result_get_text(result);
    lua_pushstring(L, text_output);

    veldra_free_result(result);

    return 1; // Return the string result
}

// db:close()
static int l_veldra_close(lua_State* L) {
    l_veldradb* ud = (l_veldradb*)luaL_checkudata(L, 1, VELDRA_MT);
    if (ud->db) {
        veldra_close(ud->db);
        ud->db = nullptr;
    }
    return 0; // Return nil
}

// __gc metamethod (Garbage collector)
static int l_veldra_gc(lua_State* L) {
    return l_veldra_close(L);
}

// Global methods under the `veldra` table
static const struct luaL_Reg veldra_methods[] = {
    {"new", l_veldra_new},
    {NULL, NULL}
};

// OO instance methods
static const struct luaL_Reg db_methods[] = {
    {"query", l_veldra_query},
    {"close", l_veldra_close},
    {NULL, NULL}
};

// ── Entry Point para cargar el módulo en Lua ──

#ifdef _WIN32
    __declspec(dllexport)
#else
    __attribute__((visibility("default")))
#endif
int luaopen_veldra(lua_State* L) {
    // Register metatable for VeldraDB instances
    luaL_newmetatable(L, VELDRA_MT);

    // Set `__index` to itself to allow Lua method calls like object:method()
    lua_pushvalue(L, -1);
    lua_setfield(L, -2, "__index");

    // Push __gc to automate memory free when Lua discards the variable
    lua_pushcfunction(L, l_veldra_gc);
    lua_setfield(L, -2, "__gc");

    // Register instance functions
    luaL_setfuncs(L, db_methods, 0);
    lua_pop(L, 1);

    // Register global library functions
    luaL_newlib(L, veldra_methods);

    return 1;
}

} // extern "C"
