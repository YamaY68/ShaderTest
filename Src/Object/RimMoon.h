#pragma once
#include "ActorBase.h"
class RimMoon :
    public ActorBase
{
public:

    RimMoon(void);
    ~RimMoon(void);

    void Init(void) override;
    void Update(void) override;

private:
};
