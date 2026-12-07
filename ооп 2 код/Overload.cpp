#include "Overload.h"

bool Overload::intercept_ability(){
    is_triggered_ = true;
    return true;
}

bool Overload::try_merge(const Status& other){
    return dynamic_cast<const Overload*>(&other) != nullptr;
}