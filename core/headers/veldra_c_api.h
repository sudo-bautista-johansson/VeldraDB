#pragma once

#ifdef _WIN32
    #define VELDRA_API __declspec(dllexport)
#else
    #define VELDRA_API __attribute__((visibility("default")))
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Opaque handle for a Database instance
typedef struct VeldraDB VeldraDB;

// Opaque handle for a Query Result
typedef struct VeldraResult VeldraResult;

// Create a new Veldra database instance
VELDRA_API VeldraDB* veldra_init();

// Execute a GQL query string. Returns a result handle or NULL on error.
VELDRA_API VeldraResult* veldra_query(VeldraDB* db, const char* sql);

// Get a string representation of the result (e.g. JSON or plan output)
VELDRA_API const char* veldra_result_get_text(VeldraResult* result);

// Free the result object
VELDRA_API void veldra_free_result(VeldraResult* result);

// Close and free the database instance
VELDRA_API void veldra_close(VeldraDB* db);

// Get the last error message
VELDRA_API const char* veldra_get_last_error();

#ifdef __cplusplus
}
#endif
