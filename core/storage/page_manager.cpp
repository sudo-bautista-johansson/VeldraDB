#include "../headers/storage.h"

namespace veldradb {
namespace storage {

PageManager::PageManager(const std::string& filepath) : filepath_(filepath) {
    // Abrir o crear en binario, in/out
    file_.open(filepath, std::ios::in | std::ios::out | std::ios::binary);

    if (!file_.is_open()) {
        // Truncate para forzar su creación
        file_.clear();
        file_.open(filepath, std::ios::out | std::ios::binary | std::ios::trunc);
        file_.close();
        
        // Re-apertura final regular
        file_.open(filepath, std::ios::in | std::ios::out | std::ios::binary);
        if (!file_.is_open()) {
            throw std::runtime_error("No se pudo iniciar el PageManager en: " + filepath);
        }
    }

    // Calcular la cantidad máx de páginas según el tamaño físico del archivo actual
    file_.seekg(0, std::ios::end);
    size_t file_bytes = file_.tellg();
    num_pages_ = file_bytes / PAGE_SIZE;
}

PageManager::~PageManager() {
    std::lock_guard<std::mutex> lock(io_mutex_);
    if (file_.is_open()) {
        file_.close();
    }
}

void PageManager::read_page(PageID page_id, char* page_data) {
    std::lock_guard<std::mutex> lock(io_mutex_);
    
    if (page_id >= num_pages_) {
        throw std::runtime_error("Intentando leer PageID fuera de limites");
    }

    size_t offset = page_id * PAGE_SIZE;
    file_.seekg(offset, std::ios::beg);
    file_.read(page_data, PAGE_SIZE);

    if (file_.bad()) {
        throw std::runtime_error("I/O Error fatal durante lectura de disco en Page: " + std::to_string(page_id));
    }
}

void PageManager::write_page(PageID page_id, const char* page_data) {
    std::lock_guard<std::mutex> lock(io_mutex_);
    
    // Si intentamos escribir un ID que es justo el final del archivo, expandimos el fichero automáticamente
    if (page_id >= num_pages_) {
        if (page_id > num_pages_) {
            throw std::runtime_error("Error: Writes salteados detectados a Disco. Posible corrupcion.");
        }
        num_pages_++; // Update boundary
    }

    size_t offset = page_id * PAGE_SIZE;
    file_.seekp(offset, std::ios::beg);
    file_.write(page_data, PAGE_SIZE);

    if (file_.bad()) {
        throw std::runtime_error("I/O Error fatal durante escritura al disco");
    }
    
    file_.flush(); // Flush hardware de sistema operativo
}

PageID PageManager::allocate_page() {
    std::lock_guard<std::mutex> lock(io_mutex_);
    PageID new_id = num_pages_;
    num_pages_++;
    
    // Escribimos al menos 0's vacíos al final para pre-asignar bloque a VeldraDB
    char empty[PAGE_SIZE] = {0};
    
    file_.seekp(new_id * PAGE_SIZE, std::ios::beg);
    file_.write(empty, PAGE_SIZE);
    file_.flush();
    
    return new_id;
}

} // namespace storage
} // namespace veldradb
