#pragma once

#include <array>
#include "Parameters.h"

namespace bassamp
{
struct FactoryPreset
{
    const char* name;
    EngineParameters parameters;
};

inline const std::array<FactoryPreset, 7> factoryPresets {{
    { "Motown / Soul",  { 0.0f, 0, 32.0f, 48.0f,  2.5f, -1.0f, -2.0f, -3.5f, 1, 90.0f, 0, -3.0f, false } },
    { "Classic Rock",   { 0.0f, 1, 56.0f, 30.0f,  1.5f,  1.0f,  1.5f,  0.5f, 3, 88.0f, 0, -4.0f, false } },
    { "Pick Punk",      { 0.0f, 2, 62.0f, 26.0f, -1.0f,  2.0f,  3.5f,  2.0f, 2, 90.0f, 0, -4.5f, false } },
    { "Funk / Slap",    { 0.0f, 3, 20.0f, 52.0f, -1.0f, -2.0f,  2.5f,  3.5f, 2, 74.0f, 0, -3.0f, false } },
    { "Reggae / Dub",   { 0.0f, 0, 28.0f, 58.0f,  5.0f,  2.0f, -4.0f, -5.0f, 1, 93.0f, 0, -5.0f, false } },
    { "Indie Clean",    { 0.0f, 3, 27.0f, 35.0f,  0.0f,  1.0f,  2.0f,  1.0f, 0, 70.0f, 0, -3.0f, false } },
    { "Modern Metal",   { 0.0f, 4, 76.0f, 42.0f, -2.0f,  1.0f,  4.5f,  2.5f, 2, 81.0f, 1, -6.0f, false } },
}};
}
