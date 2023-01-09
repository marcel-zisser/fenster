#include "MmapObject.h"
#include "Scheduler.h"
#include "UserThread.h"
#include "UserProcess.h"
#include "Loader.h"
#include "SharedMemoryObject.h"
#include "PageManager.h"

MmapObject::MmapObject(size_t addr, size_t length, int prot, int flags, int fd __attribute__((unused)), size_t offset) 
{
    assert(flags & MAP_ANONYMOUS && "dont call this constructor if you don't have an anonymous object");
    debug(SHARED_MEM, "Creating anonymous map\n");
    new (this) MmapObject(addr, length, prot, flags, -1, offset, nullptr);
}

MmapObject::MmapObject(size_t addr, size_t length, int prot, int flags, int fd, size_t offset, SharedMemoryObject* shm_obj)
                      : addr_start_(addr), prot_(prot), flags_(flags), fd_(fd), offset_(offset), shm_obj_(shm_obj)
{
    UserProcess* currentProcess = ((UserThread*)currentThread)->getUserProcess();
    Loader* currentLoader = currentProcess->getLoader();

    length_ = length;
    if(shm_obj_ != nullptr){
        debug(SHARED_MEM, "Creating shared map with fd = %d at %p with length %ld\n", fd_, addr_start_, length);
    } else {
        // ftruncate(length);
    }

    size_t remainder = length % PAGE_SIZE;
    size_t pages_to_map = length / PAGE_SIZE + (remainder ? 1 : 0);
    addr_end_ = addr_start_ + length;

    debug(SHARED_MEM, "%p -> %p\n", addr_start_, addr_end_);

    // TODO: guard page
    currentLoader->shm_addr_ += pages_to_map * PAGE_SIZE;

    size_t vpn = addr / PAGE_SIZE;

    debug(SHARED_MEM, "mapping %d pages\n", pages_to_map);

    ustl::list<size_t> temp_private_ppns;

    // debug(SHARED_MEM, "size: %d\n", shm_obj_->getSharedPPNs().size());
    for (size_t i = 0; i < pages_to_map; i++)
    {
        // getPageMap().at(vpn) = -1;
        size_t ppn = -1;
        if(shm_obj_ != nullptr){
            ppn = shm_obj_->getSharedPPNs().at(i);
        }
        getPageMap().push_back({vpn, ppn});
        debug(SHARED_MEM, "push %ld -> %p -> %ld\n", vpn, vpn, ppn);
        
        if(flags & MAP_SHARED){
            // if(!currentLoader->arch_memory_.isPageMapped(vpn)){
            //     bool mapped = currentLoader->arch_memory_.mapPage(vpn, ppn, 1);
            //     assert(mapped && "page already mapped");
            // }
            // ArchMemoryMapping m = currentLoader->arch_memory_.resolveMapping(vpn);
            // m.pt[m.pti].shared = 1;
        } else if(flags & MAP_PRIVATE){

            size_t new_ppn = PageManager::instance()->allocPPN();
            size_t old_ppn = -1;
            if(shm_obj_ != nullptr)
                old_ppn = shm_obj_->getSharedPPNs().at(i);
            else 
                old_ppn = getPageMap().at(vpn);
            temp_private_ppns.push_back(new_ppn);
            if(old_ppn != (size_t)-1){
                auto *new_page = (uint64_t *)currentLoader->arch_memory_.getIdentAddressOfPPN(new_ppn);
                auto *old_page = (uint64_t *)currentLoader->arch_memory_.getIdentAddressOfPPN(old_ppn);
                memcpy(new_page, old_page, PAGE_SIZE);
                bool mapped = currentLoader->arch_memory_.mapPage(vpn, new_ppn, 1);
                assert(mapped && "page already mapped");
                ArchMemoryMapping m = currentLoader->arch_memory_.resolveMapping(vpn);
                m.pt[m.pti].map_private = 1;
            }
        }
        vpn++;
    } 

    if(flags & MAP_PRIVATE){
        // getPageMap().clear();
        // ustl::copy(temp_private_ppns.begin(), temp_private_ppns.end(), ustl::back_inserter(getPageMap()));
        // for(auto ppn : temp_private_ppns){
        //     getPageMap
        // }
    }
}

MmapObject::MmapObject(MmapObject &mmap_obj) : MemoryObject(mmap_obj),
                      addr_start_(mmap_obj.addr_start_), prot_(mmap_obj.prot_), flags_(mmap_obj.flags_), 
                      fd_(mmap_obj.fd_), offset_(mmap_obj.offset_), shm_obj_(mmap_obj.shm_obj_), addr_end_(mmap_obj.addr_end_),
                      page_map_(mmap_obj.page_map_)
 {    
    debug(SHARED_MEM, "copy mmap obj: anonymous: %d\tshared: %d\tshm_obj: %d\n", flags_ & MAP_ANONYMOUS ? 1 : 0, flags_ & MAP_SHARED ? 1 : 0, shm_obj_ != nullptr);
    if(flags_ & MAP_ANONYMOUS && flags_ & MAP_SHARED){
        if(shm_obj_ == nullptr){

            shm_obj_ = new SharedMemoryObject();
            shm_obj_->ftruncate(mmap_obj.length_);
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
        shm_obj_->getReferencesLock().acquire();
        shm_obj_->decreaseReferenceCount();
        if(shm_obj_->getReferenceCount() == 0 && shm_obj_->isUnlinked()){
            // SharedMemoryManager::instance()->getShmMapLock().acquire();
            // SharedMemoryManager::instance()->getShmMap().erase(shm_obj->getPath());
            // SharedMemoryManager::instance()->getShmMapLock().release();
            shm_obj_->getReferencesLock().release();
            delete shm_obj_;
        } else {
            shm_obj_->getReferencesLock().release();
        }
    }
    
    if(shm_obj_ == nullptr){
        debug(SHARED_MEM, "left anonymous ppns: %d\n", getPageMap().size());
        for(auto ppn : getPageMap()){
            if(ppn.second != (size_t)-1){
                debug(USERPROCESS, "freeing d: %d \n", ppn.second);
                PageManager::instance()->freePPN(ppn.second);
            }
            getPageMap().erase(ppn.first);
        } 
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

int MmapObject::getProt(){
    return prot_;
}

int MmapObject::getFlags(){
    return flags_;
}

SharedMemoryObject* MmapObject::getShmObj(){
    return shm_obj_;
}

bool MmapObject::isMapped(){
    return mapped_;
}

void MmapObject::setMapped(bool mapped){
    mapped_ = mapped;
}

ustl::map<size_t, size_t> &MmapObject::getPageMap()
{
    if(!(flags_ & MAP_ANONYMOUS) && shm_obj_ != nullptr){
        // debug(SHARED_MEM, "mmap ppns size: %ld\t shm_obj ppns size: %ld\n", shared_ppns_.size(), shm_obj_->getSharedPPNs().size());
        // assert(0 && "are you sure that you want need the Mmap ppns and not the shm_obj_ ppns?");
    }
//   assert(shared_ppns_lock_.isHeldBy(currentThread));    
    return page_map_;
}

ustl::list<size_t> &MmapObject::getPPNsToFree(){  
    return ppns_to_free_;
}

void MmapObject::insertPPNToFree(size_t ppn){
    ppns_to_free_.push_back(ppn);
}
