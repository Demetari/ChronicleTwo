#include <gtest/gtest.h>

#include <cmath>
#include <span>
#include <vector>

#include "gfx/gfx.hpp"
#include "gyorace_port.hpp"
#include "mg_drawprim.hpp"
#include "mg_drawprim_port.hpp"
#include "mglib.hpp"

namespace {

class RasterHarness {
public:
    RasterHarness()
        : saved_width_(mgScreenWidth), saved_height_(mgScreenHeight), saved_offx_(mgScreenOffx),
          saved_offy_(mgScreenOffy) {
        prim.draw_manager = &manager;
        manager.render_info = &render_info;
        prim.Initialize(&memory, &vif_packet);
        prim.write = nullptr;
        mgPortSetPrimSink([this](gfx::Primitive primitive, std::span<const gfx::Vertex2D> vertices,
                                 const gfx::TextureBinding &, const gfx::DrawState &) {
            primitives.push_back(primitive);
            batches.emplace_back(vertices.begin(), vertices.end());
        });
        mgScreenWidth = 512;
        mgScreenHeight = 480;
        mgScreenOffx = 77;
        mgScreenOffy = 13;
    }

    ~RasterHarness() {
        mgPortSetPrimSink({});
        mgScreenWidth = saved_width_;
        mgScreenHeight = saved_height_;
        mgScreenOffx = saved_offx_;
        mgScreenOffy = saved_offy_;
    }

    RasterHarness(const RasterHarness &) = delete;
    RasterHarness &operator=(const RasterHarness &) = delete;

    mgCMemory                                memory;
    sceVif1Packet                            vif_packet{};
    mgRENDER_INFO                            render_info{};
    mgCDrawManager                           manager;
    mgCDrawPrim                              prim;
    std::vector<gfx::Primitive>              primitives;
    std::vector<std::vector<gfx::Vertex2D> > batches;

private:
    int saved_width_;
    int saved_height_;
    int saved_offx_;
    int saved_offy_;
};

} // namespace

TEST(GyoRaceRaster, FirstFrameIsAStillStripOfFortyEightRows) {
    RasterHarness h;
    float         offset = 5.0f;
    signed char   initialised = 0;
    h.prim.Begin2();
    h.prim.Color(128, 128, 128, 128);
    PortGyoRaceRasterScreen(h.prim, offset, initialised);
    h.prim.End2();

    ASSERT_EQ(h.batches.size(), 1u);
    EXPECT_EQ(h.primitives[0], gfx::Primitive::Triangles);
    const std::vector<gfx::Vertex2D> &v = h.batches[0];
    // 480 / 48 = 10-pixel rows, two strip vertices a row, a triangle for every vertex after the second.
    ASSERT_EQ(v.size(), static_cast<std::size_t>((96 - 2) * 3));

    // The first call starts the offset at zero, so nothing is pushed: the frame maps onto itself.
    EXPECT_FLOAT_EQ(v[0].x, 0.0f);
    EXPECT_FLOAT_EQ(v[0].y, 0.0f);
    EXPECT_FLOAT_EQ(v[0].u, 0.0f);
    EXPECT_FLOAT_EQ(v[0].v, 0.0f);
    EXPECT_FLOAT_EQ(v[1].x, 512.0f);
    EXPECT_FLOAT_EQ(v[1].y, 10.0f);
    EXPECT_FLOAT_EQ(v[1].u, 512.0f);
    EXPECT_FLOAT_EQ(v[1].v, 10.0f);
    EXPECT_FLOAT_EQ(v[2].x, 0.0f);
    EXPECT_FLOAT_EQ(v[2].y, 10.0f);
    EXPECT_EQ(v[0].color[0], 128);

    EXPECT_EQ(initialised, 1);
    EXPECT_FLOAT_EQ(offset, 0.0004363323f);
}

TEST(GyoRaceRaster, TurnedOffsetPushesEachRowsEdgesApartEvenly) {
    RasterHarness h;
    float         offset = 0.5f;
    signed char   initialised = 1;
    h.prim.Begin2();
    PortGyoRaceRasterScreen(h.prim, offset, initialised);
    h.prim.End2();

    ASSERT_EQ(h.batches.size(), 1u);
    const std::vector<gfx::Vertex2D> &v = h.batches[0];
    ASSERT_EQ(v.size(), static_cast<std::size_t>((96 - 2) * 3));

    // Triangle i starts at strip vertex i, so the strip is v[3 * i] with the last two from the final triangle.
    std::vector<gfx::Vertex2D> strip;
    for (std::size_t i = 0; i + 2 < 96; ++i) {
        strip.push_back(v[3 * i]);
    }
    strip.push_back(v[v.size() - 2]);
    strip.push_back(v[v.size() - 1]);

    bool pushed = false;
    for (std::size_t row = 0; row < 48; ++row) {
        const gfx::Vertex2D &left = strip[2 * row];
        const gfx::Vertex2D &right = strip[2 * row + 1];
        // Each row's left and right edge move out by the same push, at most (10 / 3) << 4 sixteenths = 3 pixels.
        EXPECT_FLOAT_EQ(-left.x, right.x - 512.0f) << row;
        EXPECT_LE(std::fabs(left.x), 3.0f) << row;
        EXPECT_FLOAT_EQ(left.u, 0.0f);
        EXPECT_FLOAT_EQ(right.u, 512.0f);
        EXPECT_FLOAT_EQ(left.y, static_cast<float>(row * 10));
        EXPECT_FLOAT_EQ(right.y, static_cast<float>(row * 10 + 10));
        pushed = pushed || left.x != 0.0f;
    }
    EXPECT_TRUE(pushed);
    EXPECT_FLOAT_EQ(offset, 0.5f + 0.0004363323f);
}

TEST(GyoRaceRaster, OffsetWrapsPastAFullTurnToMinusTwoPi) {
    RasterHarness h;
    float         offset = 6.2831855f;
    signed char   initialised = 1;
    h.prim.Begin2();
    PortGyoRaceRasterScreen(h.prim, offset, initialised);
    h.prim.End2();

    EXPECT_FLOAT_EQ(offset, -6.2831855f);
}

TEST(GyoRaceRaster, ShortScreenDrawsNothingButStillAdvances) {
    RasterHarness h;
    mgScreenHeight = 40;
    float       offset = 1.0f;
    signed char initialised = 1;
    h.prim.Begin2();
    PortGyoRaceRasterScreen(h.prim, offset, initialised);
    h.prim.End2();

    EXPECT_TRUE(h.batches.empty());
    EXPECT_FLOAT_EQ(offset, 1.0f + 0.0004363323f);
}
