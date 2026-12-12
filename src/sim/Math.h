#pragma once

// Runtime-independent binary64 functions for the simulation only.
// A one-bit trajectory difference at a ricochet can change later hit rolls.
namespace wild::math {
double sin(double x);
double cos(double x);
double atan2(double y,double x);
double exp(double x);
}
