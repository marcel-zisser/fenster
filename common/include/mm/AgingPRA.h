#include "PageReplacementAlgorithm.h"

class AgingPRA : public PageReplacementAlgorithm{
public:
  size_t getPRA();
  size_t findPageToEvict();
  const char* getName(){return "AGE";}
  void age();
};