#include "common.h"

#include <cstdint>
#include <vector>

#include "gyorace_port.hpp"
#include "mg_drawprim.hpp"
#include "mg_drawprim_port.hpp"
#include "mg_math.hpp"
#include "mglib.hpp"

void PortGyoRaceRasterScreen(mgCDrawPrim &prim, float &raster_offset, signed char &initialised) {
    if (!initialised) {
        raster_offset = 0.0f;
        initialised = true;
    }

    const int screen_width = mgScreenWidth;
    const int screen_height = mgScreenHeight;
    const int strip_height = screen_height / 48;

    // Retail's loops never end on a screen shorter than 48 rows or without width.
    if (strip_height > 0 && screen_width > 0) {
        uint8_t rgba[4];
        mgPortPrimColor(prim, rgba);

        // The step turns by the offset again on every row, so each row's push differs; its x is in GS sixteenths.
        sceVu0FVECTOR step = {0.0f, static_cast<float>((strip_height / 3) << 4), 0.0f, 1.0f};
        sceVu0FMATRIX matrix;
        sceVu0UnitMatrix(matrix);

        std::vector<gfx::Vertex2D> strip;

        for (int x = 0; x < screen_width; x += screen_width) {
            for (int y = 0; y < screen_height; y += strip_height) {
                sceVu0RotMatrixZ(matrix, matrix, raster_offset);
                sceVu0ApplyMatrix(step, matrix, step);
                const int push = static_cast<int>(step[0]);
                const int right = x + screen_width;
                const int bottom = y + strip_height;
                // UV first, then XYZF2: the texel stays put while the drawn edge moves out by push / 16 pixels.
                strip.push_back(mgPortPrimVertex(prim, static_cast<float>((x << 4) - push) / 16.0f,
                                                 static_cast<float>(y), 0.0f, static_cast<float>(x),
                                                 static_cast<float>(y), rgba));
                strip.push_back(mgPortPrimVertex(prim, static_cast<float>((right << 4) + push) / 16.0f,
                                                 static_cast<float>(bottom), 0.0f, static_cast<float>(right),
                                                 static_cast<float>(bottom), rgba));
            }
        }

        std::vector<gfx::Vertex2D> triangles;
        mgPortStripTriangles(strip, triangles);
        mgPortPrimSubmit(prim, gfx::Primitive::Triangles, triangles);
    }

    raster_offset += 0.0004363323f;

    if (!(raster_offset <= TWO_PI)) {
        raster_offset = -TWO_PI;
    }
}
