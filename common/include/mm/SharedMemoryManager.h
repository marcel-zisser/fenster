#include "SharedMemoryObject.h"
#include "ustl/umap.h"


class SharedMemoryManager{
public:

    static SharedMemoryManager* instance();

    SharedMemoryManager();

    ustl::map<ustl::string, SharedMemoryObject*> &getShmMap();
    Mutex &getShmMapLock();
    
    bool exists(ustl::string path);
    bool exists(size_t id);

    void insertShmObject(ustl::string path, SharedMemoryObject *sm_object);
    void insertShmObject(size_t id, SharedMemoryObject *sm_object);
    void removeShmObj(ustl::string shm_obj);

private:
    static SharedMemoryManager* instance_;
    ustl::map<ustl::string, SharedMemoryObject*> shm_map_;
    ustl::map<size_t, SharedMemoryObject*> shm_anonymous_map_;

    Mutex shm_map_lock_;
    Mutex shm_map_anonymous_lock_;
};