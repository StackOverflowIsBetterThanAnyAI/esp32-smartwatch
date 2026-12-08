#pragma once
#include "phone.h"

void notifyInit();

void notifyAdd(const PhoneNotification& n);

int notifyCount();

bool notifyPopupOpen();

void notifyOpenList();
