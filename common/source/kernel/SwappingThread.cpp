//
// Created by nico on 01.12.22.
//
#include "SwappingThread.h"
#include "Scheduler.h"
#include "debug.h"

SwappingThread::SwappingThread() : Thread(0, "SwappingThread", Thread::KERNEL_THREAD)
{
  swapping_device_ = BDManager::getInstance()->getDeviceByNumber(3);
  debug(SWAPPING_THREAD, "Swapping Thread Created\n");

}

SwappingThread::~SwappingThread()
{
  assert(false && "SwappingThread destruction means that you probably have accessed an invalid pointer somewhere.");
}

void SwappingThread::kill()
{
  assert(false && "SwappingThread destruction means that you probably have accessed an invalid pointer somewhere.");
}

void SwappingThread::Run()
{
  while (1)
  {

    char test[] = "hiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegriasdihiserwasderegrias";
    char buffer[512];
    swapping_device_->writeData(0, 512, test);
    swapping_device_->readData(0, 512, buffer);
    debug(SWAPPING_THREAD, "Buffer %s\n", buffer);
    Scheduler::instance()->yield();
  }
}

