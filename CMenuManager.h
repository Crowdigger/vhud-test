#pragma once
// Avoid global type-name collisions between V-HUD's replacement menu classes
// and the current plugin-sdk CMenuManager header.
#define eMenuSprites PluginSdk_eMenuSprites
#define CMenuScreen  PluginSdk_CMenuScreen
#include <game_sa/CMenuManager.h>
#undef CMenuScreen
#undef eMenuSprites
