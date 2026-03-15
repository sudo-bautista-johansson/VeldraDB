import ctypes
import os
import sys

# Try multiple locations to find the veldradb compiled DLL
def _find_library():
    # 1. Look in the same directory as the module (for pip install)
    local_dir = os.path.dirname(os.path.abspath(__file__))
    
    if sys.platform == "win32":
        names = ["veldra.dll", "libveldra.dll"]
    elif sys.platform == "darwin":
        names = ["libveldra.dylib"]
    else:
        names = ["libveldra.so"]

    # Check local first
    for name in names:
        path = os.path.join(local_dir, name)
        if os.path.exists(path):
            if sys.platform == "win32" and hasattr(os, "add_dll_directory"):
                os.add_dll_directory(local_dir)
            return path
            
    # 2. Try falling back to system PATH 
    return names[0] # Let the OS try to find it

_lib_path = _find_library()

try:
    _lib = ctypes.CDLL(_lib_path)
except Exception as e:
    print(f"Failed to load VeldraDB C++ Engine: {_lib_path}")
    print("Please ensure you have compiled the C++ engine (e.g. veldra.dll) and placed it along this module or in your PATH.")
    raise Exception(f"Failed to load VeldraDB library ({_lib_path}): {e}")

# Define C API types
class VeldraDB_Handle(ctypes.Structure):
    pass

class VeldraResult_Handle(ctypes.Structure):
    pass

# veldra_init() -> VeldraDB*
_lib.veldra_init.argtypes = []
_lib.veldra_init.restype = ctypes.POINTER(VeldraDB_Handle)

# veldra_query(VeldraDB*, const char*) -> VeldraResult*
_lib.veldra_query.argtypes = [ctypes.POINTER(VeldraDB_Handle), ctypes.c_char_p]
_lib.veldra_query.restype = ctypes.POINTER(VeldraResult_Handle)

# veldra_result_get_text(VeldraResult*) -> const char*
_lib.veldra_result_get_text.argtypes = [ctypes.POINTER(VeldraResult_Handle)]
_lib.veldra_result_get_text.restype = ctypes.c_char_p

# veldra_free_result(VeldraResult*)
_lib.veldra_free_result.argtypes = [ctypes.POINTER(VeldraResult_Handle)]
_lib.veldra_free_result.restype = None

# veldra_close(VeldraDB*)
_lib.veldra_close.argtypes = [ctypes.POINTER(VeldraDB_Handle)]
_lib.veldra_close.restype = None

# veldra_get_last_error() -> const char*
_lib.veldra_get_last_error.argtypes = []
_lib.veldra_get_last_error.restype = ctypes.c_char_p


class VeldraError(Exception):
    pass

class VeldraDB:
    """Pythonic wrapper around the VeldraDB C API"""
    
    def __init__(self):
        self._db = _lib.veldra_init()
        if not self._db:
            err = _lib.veldra_get_last_error().decode('utf-8')
            raise VeldraError(f"Initialization failed: {err}")

    def __del__(self):
        self.close()

    def close(self):
        if hasattr(self, '_db') and self._db:
            _lib.veldra_close(self._db)
            self._db = None

    def query(self, sql: str) -> str:
        """Execute a GQL query and return the string result output"""
        if not self._db:
            raise VeldraError("Database is closed")

        b_sql = sql.encode('utf-8')
        result_ptr = _lib.veldra_query(self._db, b_sql)
        
        if not result_ptr:
            err = _lib.veldra_get_last_error().decode('utf-8')
            raise VeldraError(f"Query failed: {err}")

        text_output = _lib.veldra_result_get_text(result_ptr).decode('utf-8')
        _lib.veldra_free_result(result_ptr)
        
        return text_output

# Example Usage:
if __name__ == "__main__":
    db = VeldraDB()
    print("Executing SPATIAL FIND query...")
    output = db.query("FIND entities NEAR (10.0, 0.0, 5.0) WITHIN 50.0 WHERE tag = 'enemy';")
    print(output)
    
    print("\nExecuting SPAWN query...")
    output2 = db.query("SPAWN PREFAB 'goblin' WITH health = 100, tag = 'enemy';")
    print(output2)
    
    db.close()
