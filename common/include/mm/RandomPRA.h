//
// Created by marcel on 04.12.22.
//

#pragma once

#include "PageReplacementAlgorithm.h"
#include "types.h"

class RandomPRA: public PageReplacementAlgorithm
{
  public:
    size_t getPRA();
    virtual size_t findPageToEvict();
    const char* getName(){return "RDM";}
  private:

};