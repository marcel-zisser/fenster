//
// Created by marcel on 04.12.22.
//
#pragma once

#include "types.h"

class PageReplacementAlgorithm
{
  public:
    enum{
      Random,
      Aging
    };

    virtual size_t findPageToEvict() = 0;
    virtual size_t getPRA() = 0;

};