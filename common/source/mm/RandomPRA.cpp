//
// Created by marcel on 04.12.22.
//

#include "RandomPRA.h"
#include "RandomGenerator.h"
#include "PageManager.h"

size_t RandomPRA::findPageToEvict() {
  return RandomGenerator::getInstance()->get64BitRandomNumber() % PageManager::instance()->getTotalNumPages();
}
