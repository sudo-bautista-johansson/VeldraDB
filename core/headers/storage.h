#pragma once

#include <string>
#include <vector>
#include <fstream>
#include <unordered_map>
#include <memory>
#include <cstdint>
#include <mutex>
#include <stdexcept>
#include <cstring>

namespace veldradb {
namespace storage {

// Constantes globales de disco
constexpr size_t PAGE_SIZE = 4096;      // 4KB por página
using PageID = uint32_t;
constexpr PageID INVALID_PAGE = UINT32_MAX;

// ─────────────────────────────────────────
//  Estructura de una Página (En Memoria)
// ─────────────────────────────────────────

struct Page {
    PageID id = INVALID_PAGE;
    bool is_dirty = false;
    int pin_count = 0;
    
    // El bloque RAW de memoria mapeado de disco
    uint8_t data[PAGE_SIZE];

    Page() {
        reset();
    }

    void reset() {
        id = INVALID_PAGE;
        is_dirty = false;
        pin_count = 0;
        std::memset(data, 0, PAGE_SIZE);
    }
};

// ─────────────────────────────────────────
//  PageManager (Manejo Duro del Disco)
// ─────────────────────────────────────────

class PageManager {
public:
    explicit PageManager(const std::string& filepath);
    ~PageManager();

    // Prevent copy
    PageManager(const PageManager&) = delete;
    PageManager& operator=(const PageManager&) = delete;

    // Lee una página desde el disco hacia el buffer de memoria
    void read_page(PageID page_id, char* page_data);

    // Escribe la página sucia desde el buffer hacia el disco
    void write_page(PageID page_id, const char* page_data);

    // Asigna/expande una página nueva y lógica al final del archivo
    PageID allocate_page();

    // Devuelve el tamaño lógico actual (cantidad de páginas)
    size_t get_num_pages() const { return num_pages_; }

private:
    std::string filepath_;
    std::fstream file_;
    size_t num_pages_ = 0;
    std::mutex io_mutex_;
};

// ─────────────────────────────────────────
//  BufferPool (LRU Cache en RAM)
// ─────────────────────────────────────────

class BufferPoolManager {
public:
    BufferPoolManager(size_t pool_size, std::shared_ptr<PageManager> disk_manager);
    ~BufferPoolManager();

    // Pide una página (la lee del disco si no está en RAM) y le sube el PIN (uso)
    Page* fetch_page(PageID page_id);

    // Baja el PIN indicando que terminamos de usarla. Se marca is_dirty si hubo writes.
    bool unpin_page(PageID page_id, bool is_dirty);

    // Fuerza flush al disco de todas las páginas dirty
    void flush_all_pages();

    // Crear una página totalmente nueva (asigna disco, carga a RAM)
    Page* new_page(PageID* out_page_id);

private:
    bool find_victim_page(Page** victim);
    
    size_t pool_size_;
    std::shared_ptr<PageManager> disk_manager_;
    std::vector<Page> pages_;

    // Mapa ID -> Indice de vector `pages_` para acceso veloz O(1)
    std::unordered_map<PageID, size_t> page_table_;

    // Para el LRU simple, mantenemos una lista enlazada de accesos o contadores
    std::vector<uint32_t> access_time_;
    uint32_t current_time_ = 0;

    std::mutex latch_;
};

} // namespace storage
} // namespace veldradb
