#pragma once

class mgCDrawPrim;

/**
 * Draws the fish race's underwater raster: retail's gyorace.cpp DivSpriteScreen, which sends the frame back to
 * itself as a triangle strip of mgScreenHeight / 48 pixel rows, each row's left and right edges pushed apart by a
 * slowly turning offset. Retail feeds the strip to the GS as PACKED UV/XYZF2 data, which the native builder does
 * not decode; this builds the same vertices in logical units. `raster_offset` and `initialised` are the unit's
 * statics (ras_off_1762 and init_1763), which this advances as retail does.
 */
void PortGyoRaceRasterScreen(mgCDrawPrim &prim, float &raster_offset, signed char &initialised);
