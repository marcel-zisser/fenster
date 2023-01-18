//
// Created by marcel on 04.12.22.
//
#pragma once

#include "types.h"

class PageReplacementAlgorithm
{
  public:
    typedef enum{
      Random,
      Aging
    }PRAs;

    virtual size_t findPageToEvict() = 0;
    virtual size_t getPRA() = 0;
    virtual const char* getName() = 0;
    virtual ~PageReplacementAlgorithm(){};

};