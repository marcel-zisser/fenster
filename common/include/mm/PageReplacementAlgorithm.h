//
// Created by marcel on 04.12.22.
//
#pragma once

#include "types.h"

class PageReplacementAlgorithm
{
  public:
    virtual size_t findPageToEvict() = 0;

};