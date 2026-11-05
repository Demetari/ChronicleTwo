#pragma once

// Retail first-person angle state consumed by native mouse control.
extern float viewAngleH__2;
extern float viewAngleV__2;

extern int PortDungeonDebugPause asm("DngMain_DebugPause");

// PORT_PLAN sec4 step 16 / #34: 22d/22e camcol vertical probe extents.
float PortReaCamcolMargin();
float PortReaCamcolProbeHi(float max_height);
float PortReaCamcolProbeLo(float min_height);
