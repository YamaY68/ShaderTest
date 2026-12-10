#pragma once
#include "ActorBase.h"
class Moon :
    public ActorBase
{
public:

    Moon(void);
    ~Moon(void);

    void Init(void) override;
    void Update(void) override;

private:
};
