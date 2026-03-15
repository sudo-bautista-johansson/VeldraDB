#include "../headers/storage.h"

namespace veldradb {
namespace storage {

BufferPoolManager::BufferPoolManager(size_t pool_size, std::shared_ptr<PageManager> disk_manager) 
    : pool_size_(pool_size), disk_manager_(disk_manager) {
    if (pool_size == 0) {
        throw std::invalid_argument("El buffer de VeldraDB no puede ser tamano 0");
    }
    
    // Pre-alocar toda la memoria estática en sistema que VeldraDB usará para caché
    pages_.resize(pool_size_);
    access_time_.resize(pool_size_, 0);
}

BufferPoolManager::~BufferPoolManager() {
    flush_all_pages();
}

Page* BufferPoolManager::fetch_page(PageID page_id) {
    std::lock_guard<std::mutex> lock(latch_);
    
    // Increment local clock
    current_time_++;

    auto it = page_table_.find(page_id);
    if (it != page_table_.end()) {
        // HIT en memoria:
        size_t frame_index = it->second;
        Page* page = &pages_[frame_index];
        page->pin_count++;
        access_time_[frame_index] = current_time_;
        return page;
    }

    // MISS en memoria:
    Page* victim = nullptr;
    if (!find_victim_page(&victim)) {
        // No hay slots disponibles y están todos pinned (en uso intensivo multithread)
        throw std::runtime_error("No hay victimas viables en el Buffer Pool, memoria exhausta.");
    }

    size_t frame_index = std::distance(pages_.data(), victim);

    // Si la victima fue modificada, tirarla al disco
    if (victim->is_dirty) {
        disk_manager_->write_page(victim->id, reinterpret_cast<const char*>(victim->data));
        victim->is_dirty = false;
    }

    // Remover la página antigua de la tabla Hash
    if (victim->id != INVALID_PAGE) {
        page_table_.erase(victim->id);
    }
    
    // Resetear a blanca y mapearla con el nuevo ID
    victim->reset();
    victim->id = page_id;
    page_table_[page_id] = frame_index;
    
    // Leer sus datos puros y duros desde el archivo físico a RAM
    try {
        disk_manager_->read_page(page_id, reinterpret_cast<char*>(victim->data));
    } catch(const std::exception& e) {
        // Revertir estado si fallo I/O
        page_table_.erase(page_id);
        throw e;
    }

    victim->pin_count = 1;
    access_time_[frame_index] = current_time_;
    
    return victim;
}

bool BufferPoolManager::unpin_page(PageID page_id, bool is_dirty) {
    std::lock_guard<std::mutex> lock(latch_);
    
    auto it = page_table_.find(page_id);
    if (it == page_table_.end()) {
        return false; // Página no existe en memoria (o ya eviccionada ilógicamente)
    }

    size_t frame_index = it->second;
    Page* page = &pages_[frame_index];

    if (page->pin_count <= 0) {
        return false; // Error: Tratando de despinear una página libre
    }

    page->pin_count--;
    
    // Si alguien la marcó sucia, persistirá como sucia (OR bitwise logico)
    if (is_dirty) {
        page->is_dirty = true;
    }
    
    return true;
}

void BufferPoolManager::flush_all_pages() {
    std::lock_guard<std::mutex> lock(latch_);
    for (size_t i = 0; i < pool_size_; ++i) {
        Page* page = &pages_[i];
        if (page->id != INVALID_PAGE && page->is_dirty) {
            disk_manager_->write_page(page->id, reinterpret_cast<const char*>(page->data));
            page->is_dirty = false;
        }
    }
}

Page* BufferPoolManager::new_page(PageID* out_page_id) {
    std::lock_guard<std::mutex> lock(latch_);
    current_time_++;

    // Pregunta a PageManager por un slot virgen al fondo del archivo
    PageID new_page_id = disk_manager_->allocate_page();
    
    Page* victim = nullptr;
    if (!find_victim_page(&victim)) {
        return nullptr;
    }

    size_t frame_index = std::distance(pages_.data(), victim);

    // Eviccionar si es necesario
    if (victim->is_dirty) {
        disk_manager_->write_page(victim->id, reinterpret_cast<const char*>(victim->data));
        victim->is_dirty = false;
    }
    
    if (victim->id != INVALID_PAGE) {
        page_table_.erase(victim->id);
    }
    
    victim->reset();
    victim->id = new_page_id;
    page_table_[new_page_id] = frame_index;
    
    victim->pin_count = 1;
    access_time_[frame_index] = current_time_;

    if (out_page_id) {
        *out_page_id = new_page_id;
    }
    
    return victim;
}

// Implementación de LRU simplista 
bool BufferPoolManager::find_victim_page(Page** victim) {
    uint32_t min_time = UINT32_MAX;
    int min_idx = -1;

    for (size_t i = 0; i < pool_size_; ++i) {
        if (pages_[i].pin_count == 0) { // Solo páginas libres pueden ser dropeadas
            // Eviccionar primero las que estén en INVALID_PAGE (slots vacíos originales de RAM)
            if (pages_[i].id == INVALID_PAGE) {
                *victim = &pages_[i];
                return true;
            }
            
            if (access_time_[i] < min_time) {
                min_time = access_time_[i];
                min_idx = static_cast<int>(i);
            }
        }
    }

    if (min_idx != -1) {
        *victim = &pages_[min_idx];
        return true;
    }

    return false; // Memoria exhausta (todas estan pineadas)
}

} // namespace storage
} // namespace veldradb
