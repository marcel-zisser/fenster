#include "MmapObject.h"
#include "Scheduler.h"
#include "UserThread.h"
#include "UserProcess.h"
#include "Loader.h"
#include "SharedMemoryObject.h"
#include "PageManager.h"

MmapObject::MmapObject(size_t addr, size_t length, int prot, int flags, int fd __attribute__((unused)), size_t offset) 
{
    setLength(length);
    assert(flags & MAP_ANONYMOUS && "dont call this constructor if you don't have an anonymous object");
    debug(SHARED_MEM, "Creating anonymous map\n");
    new (this) MmapObject(addr, length, prot, flags, -1, offset, nullptr);
}

MmapObject::MmapObject(size_t addr, size_t length, int prot, int flags, int fd, size_t offset, SharedMemoryObject* shm_obj)
                      : addr_start_(addr), prot_(prot), flags_(flags), fd_(fd), offset_(offset), shm_obj_(shm_obj)
{
    UserProcess* currentProcess = ((UserThread*)currentThread)->getUserProcess();
    Loader* currentLoader = currentProcess->getLoader();

    if(shm_obj_ != nullptr){
        debug(SHARED_MEM, "Creating shared map with fd = %d at %p with length %ld\n", fd_, addr_start_, length);
        length_ = length;
    }
    addr_end_ = addr_start_ + length;

    size_t remainder = length % PAGE_SIZE;
    size_t pages_to_map = length / PAGE_SIZE + (remainder ? 1 : 0);

    size_t vpn = addr / PAGE_SIZE;

    debug(SHARED_MEM, "mapping %d pages\n", pages_to_map);

    for (size_t i = 0; i < pages_to_map; i++)
    {
        size_t ppn = shm_obj_->getSharedPPNs().at(i);
        bool mapped = currentLoader->arch_memory_.mapPage(vpn, ppn, 1);
        assert(mapped);

        ArchMemoryMapping m = currentLoader->arch_memory_.resolveMapping(vpn);
        if(flags & MAP_SHARED){
            m.pt[m.pti].shared = 1;
        }
        vpn++;
    } 
}

size_t MmapObject::getStartAddress(){
    return addr_start_;
}

size_t MmapObject::getEndAddress(){
    return addr_end_;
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
