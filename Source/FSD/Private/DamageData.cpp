#include "DamageData.h"

FDamageData::FDamageData() {
    this->DamageClass = NULL;
    this->Instigator = NULL;
    this->DamageCauser = NULL;
    this->DamageModifier = 0.00f;
    this->ArmorPenetration = 0.00f;
    this->IsFriendlyFire = false;
}

