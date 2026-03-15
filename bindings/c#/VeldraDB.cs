using System;
using System.Runtime.InteropServices;

namespace Veldra
{
    /// <summary>
    /// VeldraDB native bindings.
    /// Needs veldra.dll, libveldra.so, or libveldra.dylib accessible.
    /// </summary>
    public class VeldraDB : IDisposable
    {
        private const string LibName = "veldra";

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr veldra_init();

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl, CharSet = CharSet.Ansi)]
        private static extern IntPtr veldra_query(IntPtr db, string sql);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr veldra_result_get_text(IntPtr result);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern void veldra_free_result(IntPtr result);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern void veldra_close(IntPtr db);

        [DllImport(LibName, CallingConvention = CallingConvention.Cdecl)]
        private static extern IntPtr veldra_get_last_error();

        private IntPtr _dbHandle;
        private bool _disposed = false;

        public VeldraDB()
        {
            _dbHandle = veldra_init();
            if (_dbHandle == IntPtr.Zero)
            {
                string error = GetLastError();
                throw new Exception("Failed to initialize VeldraDB: " + error);
            }
        }

        public string Query(string sql)
        {
            if (_disposed)
                throw new ObjectDisposedException("VeldraDB");

            IntPtr resultPtr = veldra_query(_dbHandle, sql);
            if (resultPtr == IntPtr.Zero)
            {
                string error = GetLastError();
                throw new Exception("Query failed: " + error);
            }

            IntPtr textPtr = veldra_result_get_text(resultPtr);
            string output = Marshal.PtrToStringAnsi(textPtr);
            
            veldra_free_result(resultPtr);

            return output;
        }

        private static string GetLastError()
        {
            IntPtr errPtr = veldra_get_last_error();
            if (errPtr != IntPtr.Zero)
                return Marshal.PtrToStringAnsi(errPtr);
            return "Unknown Error";
        }

        public void Dispose()
        {
            Dispose(true);
            GC.SuppressFinalize(this);
        }

        protected virtual void Dispose(bool disposing)
        {
            if (!_disposed)
            {
                if (_dbHandle != IntPtr.Zero)
                {
                    veldra_close(_dbHandle);
                    _dbHandle = IntPtr.Zero;
                }
                _disposed = true;
            }
        }

        ~VeldraDB()
        {
            Dispose(false);
        }
    }
}
