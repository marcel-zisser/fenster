#include "MmapObject.h"
#include "Scheduler.h"
#include "UserThread.h"
#include "UserProcess.h"
#include "Loader.h"
#include "SharedMemoryObject.h"
#include "PageManager.h"
#include "Mutex.h"
#include "ArchMemory.h"
#include "FileDescriptor.h"
#include "File.h"
#include "DescriptorDecryptor.h"


MmapObject::MmapObject(size_t addr, size_t length, int prot, int flags, int fd __attribute__((unused)), size_t offset) : page_map_lock_("mmapobj::page_map_lock")
{
    assert(flags & MAP_ANONYMOUS && "dont call this constructor if you don't have an anonymous object");
    debug(SHARED_MEM, "Creating anonymous map\n");
    new (this) MmapObject(addr, length, prot, flags, -1, offset, nullptr, nullptr, nullptr);
}

MmapObject::MmapObject(size_t addr, size_t length, int prot, int flags, int fd, size_t offset, SharedMemoryObject* shm_obj, DescriptorDecryptor *descriptor)
                      : addr_start_(addr), prot_(prot), flags_(flags), fd_(fd), offset_(offset), shm_obj_(shm_obj), page_map_lock_("MmapObj::page_map_lock_")
{
    assert(!(flags & MAP_ANONYMOUS) && shm_obj != nullptr && "dont call this constructor if you don't have an shm_obj object");
    debug(SHARED_MEM, "Creating shm_obj map\n");
    new (this) MmapObject(addr, length, prot, flags, -1, offset, shm_obj, nullptr, descriptor);
}

MmapObject::MmapObject(size_t addr, size_t length, int prot, int flags, int fd __attribute__((unused)), size_t offset, FileDescriptor* file_obj, DescriptorDecryptor *descriptor) : page_map_lock_("mmapobj::page_map_lock")
{
    assert(!(flags & MAP_ANONYMOUS) && file_obj != nullptr && "dont call this constructor if you don't have an file_obj object");
    debug(SHARED_MEM, "Creating file_obj map %p\n", file_obj);
    new (this) MmapObject(addr, length, prot, flags, -1, offset, nullptr, file_obj, descriptor);
}

MmapObject::MmapObject(size_t addr, size_t length, int prot, int flags, int fd, size_t offset, SharedMemoryObject* shm_obj, FileDescriptor* file_obj, DescriptorDecryptor *descriptor)
                      : addr_start_(addr), prot_(prot), flags_(flags), fd_(fd), offset_(offset), 
                        shm_obj_(shm_obj), file_obj_(file_obj), real_length_(length), 
                        page_map_lock_("MmapObj::page_map_lock_"), descriptor_(descriptor)
{
    assert(!((file_obj_ != nullptr) && (shm_obj_ != nullptr)));
    UserProcess* currentProcess = ((UserThread*)currentThread)->getUserProcess();
    Loader* currentLoader = currentProcess->getLoader();

    page_aligned_length_ = length;
    if(shm_obj_ != nullptr){
        debug(SHARED_MEM, "Creating shared map with fd = %d at %p with length %ld\n", fd_, addr_start_, length);
    } else if(file_obj_ != nullptr){
        debug(SHARED_MEM, "Creating file map with fd = %d at %p with length %ld\n", fd_, addr_start_, length);
    }
    arch_mem_ = &currentLoader->arch_memory_;

    real_length_ = length;
    if(shm_obj_ != nullptr){
        debug(SHARED_MEM, "Creating shared map with fd = %d at %p with length %ld\n", fd_, addr_start_, length);
        shm_obj_->getMmapObjsLock().acquire();
        shm_obj_->getMmapObjs().push_back(this);
        shm_obj_->getMmapObjsLock().release();
    } else {
        debug(SHARED_MEM, "Created mmap obj with length %ld\n", length);
    }

    size_t remainder = length % PAGE_SIZE;
    size_t pages_to_map = length / PAGE_SIZE + (remainder ? 1 : 0);
    addr_end_ = addr_start_ + pages_to_map * PAGE_SIZE;

    size_t page_offset = offset_ / PAGE_SIZE;

    debug(SHARED_MEM, "%p -> %p\n", addr_start_, addr_end_);

    // TODO: guard page
    currentLoader->shm_addr_ += pages_to_map * PAGE_SIZE;
    debug(SHARED_MEM, "new brk %p \n", currentLoader->shm_addr_);

    size_t vpn = (addr) / PAGE_SIZE;

    debug(SHARED_MEM, "mapping %d pages\n", pages_to_map);

    // debug(SHARED_MEM, "size: %d\n", shm_obj_->getSharedPPNs().size());
    page_map_lock_.acquire();
    if(shm_obj_ != nullptr)
        shm_obj->getSharedPPNsLock().acquire();

    for (size_t i = 0; i < pages_to_map; i++)
    {
        // getPageMap().at(vpn) = -1;
        size_t ppn = -1;
        if(shm_obj_ != nullptr){
            ppn = shm_obj_->getSharedPPNs().at(i + page_offset);
        } 
        getPageMap().push_back({vpn, ppn});
        debug(SHARED_MEM, "push %ld -> %p -> %ld\n", vpn, vpn, ppn);
        vpn++;
    } 
    if(shm_obj_ != nullptr)
        shm_obj->getSharedPPNsLock().release();
    page_map_lock_.release();

}

MmapObject::MmapObject(MmapObject &mmap_obj) : MemoryObject(mmap_obj),
                      addr_start_(mmap_obj.addr_start_), prot_(mmap_obj.prot_), flags_(mmap_obj.flags_), 
                      fd_(mmap_obj.fd_), offset_(mmap_obj.offset_), shm_obj_(mmap_obj.shm_obj_), addr_end_(mmap_obj.addr_end_),
                      page_map_(mmap_obj.page_map_), page_map_lock_(mmap_obj.page_map_lock_.getName()),
                      descriptor_(mmap_obj.descriptor_)
 {    
    // TODO: copy archmemory pointer, bzw. point to the right one!
    debug(SHARED_MEM, "copy mmap obj: anonymous: %d\tshared: %d\tshm_obj: %d\n", flags_ & MAP_ANONYMOUS ? 1 : 0, flags_ & MAP_SHARED ? 1 : 0, shm_obj_ != nullptr);
    if(flags_ & MAP_ANONYMOUS && flags_ & MAP_SHARED){
        if(shm_obj_ == nullptr){

            shm_obj_ = new SharedMemoryObject();
            shm_obj_->ftruncate(mmap_obj.page_aligned_length_);
            mmap_obj.shm_obj_ = shm_obj_;

            shm_obj_->getReferencesLock().acquire();
            shm_obj_->increaseReferenceCount();
            shm_obj_->increaseReferenceCount();
            shm_obj_->getReferencesLock().release();
        }
    } else {
        if(shm_obj_ != nullptr){
            shm_obj_->getReferencesLock().acquire();
            shm_obj_->increaseReferenceCount();
            shm_obj_->getReferencesLock().release();
        }
    }
}

MmapObject::~MmapObject(){
    debug(SHARED_MEM, "destructing MmapObject\n");

    if(shm_obj_ != nullptr){
        shm_obj_->getMmapObjsLock().acquire();
        shm_obj_->getMmapObjs().remove(this);
        shm_obj_->getMmapObjsLock().release();
        
        shm_obj_->getReferencesLock().acquire();
        shm_obj_->decreaseReferenceCount();
        if(shm_obj_->getReferenceCount() == 0 && shm_obj_->isUnlinked()){
            shm_obj_->getReferencesLock().release();
            delete shm_obj_;
        } else {
            shm_obj_->getReferencesLock().release();
        }
    }
    
    if(shm_obj_ == nullptr){
        page_map_lock_.acquire();
        debug(SHARED_MEM, "left anonymous ppns: %d\n", getPageMap().size());
        for(auto ppn : getPageMap()){
            if(ppn.second != (size_t)-1){
                debug(USERPROCESS, "freeing d: %d \n", ppn.second);
                PageManager::instance()->freePPN(ppn.second);
            }
        } 
        getPageMap().clear();
        page_map_lock_.release();

    }
}

size_t MmapObject::getStartAddress(){
    return addr_start_;
}

size_t MmapObject::getEndAddress(){
    return addr_end_;
}

void MmapObject::setStartAddress(size_t start_addr){
    addr_start_ = start_addr;
}

void MmapObject::setEndAddress(size_t end_addr){
    addr_end_ = end_addr;
}

void MmapObject::setLength(size_t len){
    page_aligned_length_ = len;

    size_t remainder = len % PAGE_SIZE;
    real_length_ = len + remainder;
    // size_t pages_to_map = len / PAGE_SIZE + (remainder ? 1 : 0);
}

int MmapObject::getProt(){
    return prot_;
}

int MmapObject::getFlags(){
    return flags_;
}

size_t MmapObject::getRealLength(){
    return real_length_;
}

size_t MmapObject::getOffset(){
    return offset_;
}

SharedMemoryObject* MmapObject::getShmObj(){
    return shm_obj_;
}

FileDescriptor* MmapObject::getFileObj(){
    return file_obj_;
}

DescriptorDecryptor* MmapObject::getDescriptor(){
    return descriptor_;
}

bool MmapObject::isMapped(){
    return mapped_;
}

void MmapObject::setMapped(bool mapped){
    mapped_ = mapped;
}

ustl::map<size_t, size_t> &MmapObject::getPageMap()
{
    assert(page_map_lock_.isHeldBy(currentThread));
    return page_map_;
}

ustl::list<size_t> &MmapObject::getPPNsToFree(){  
    return ppns_to_free_;
}

void MmapObject::insertPPNToFree(size_t ppn){
    ppns_to_free_.push_back(ppn);
}

Mutex &MmapObject::getPageMapLock(){
    return page_map_lock_;
}

void MmapObject::writeToFile(size_t offset, size_t length){
    assert((shm_obj_ == nullptr && file_obj_ != nullptr) && "file object shouldn't be a nullptr!");
    if(getFlags() & MmapObject::MAP_SHARED){
        assert(offset % PAGE_SIZE == 0 && "offset should be page aligned");
        size_t vpn = (getStartAddress() + offset) / PAGE_SIZE;

        // TODO: really don't understand why I have to set offset - length ... maybe an error in ftruncate?
        if(length > file_obj_->getFile()->getSize()){
            length = file_obj_->getFile()->getSize();
        }
        size_t file_offset = 0;
        while((int)length > 0){
            debug(SHARED_MEM, "vpn: %ld ppn: %ld len: %ld\n", vpn, page_map_.at(vpn), length);
            if(page_map_.at(vpn) == (size_t)-1)
            {
                vpn++;
                length -= PAGE_SIZE;
                file_offset += PAGE_SIZE;
                continue;
            }
            size_t actual_writing_bytes = length;
            if(length >= PAGE_SIZE){
                actual_writing_bytes = PAGE_SIZE;
            }
            file_obj_->getFile()->lseek(file_offset, SEEK_SET);
            // offset += file_offset;
            debug(SHARED_MEM, "writing addr: %p, len: %ld, off: %ld\n", getStartAddress() + offset + file_offset, actual_writing_bytes, file_offset);
            debug(SHARED_MEM, "start addr: %p, off: %ld\n", getStartAddress(), offset + file_offset);
            int32 ret = file_obj_->getFile()->write((char*)getStartAddress() + offset + file_offset, actual_writing_bytes, 0); 
            ((char*)(getStartAddress() + offset))[20] = 0;
            debug(SHARED_MEM, "%s\n", getStartAddress() + offset);
            length -= PAGE_SIZE;
            file_offset += PAGE_SIZE;
            debug(SHARED_MEM, "remaining: %ld, written: %d, offset: %ld\n", length, ret, file_offset);
            vpn++;
        }
    }
}
