#pragma once
#include "ActorBase.h"
class Water :
    public ActorBase
{
public:

	Water(void);
    ~Water(void);

    void Init(void) override;
    void Update(void) override;

};

