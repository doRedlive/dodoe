#include <gtest/gtest.h>

#include "runtime/core/math/math.h"
#include "runtime/function/render/texture/ibl_math.h"

namespace {

    TEST(Math, Rad2Deg) {
        EXPECT_FLOAT_EQ(dodoe::Math::Rad2Deg(dodoe::Math::PI), 180.0f);
        EXPECT_FLOAT_EQ(dodoe::Math::Rad2Deg(0.0f), 0.0f);
    }

    TEST(Math, Clamp) {
        EXPECT_EQ(dodoe::Math::Clamp(5, 0, 10), 5);
        EXPECT_EQ(dodoe::Math::Clamp(-1, 0, 10), 0);
        EXPECT_EQ(dodoe::Math::Clamp(11, 0, 10), 10);
    }

    TEST(Math, MaxMin) {
        EXPECT_EQ(dodoe::Math::Max(1, 3, 2), 3);
        EXPECT_EQ(dodoe::Math::Min(1, 3, 2), 1);
    }

    TEST(Math, RadiansDegreesRoundTrip) {
        float deg = 45.0f;
        EXPECT_NEAR(dodoe::Math::Degrees(dodoe::Math::Radians(deg)), deg, 1e-5f);
    }

    TEST(IBLMath, RadicalInverseSequences) {
        EXPECT_FLOAT_EQ(dodoe::ibl_math::RadicalInverseBase2(1u), 0.5f);
        EXPECT_FLOAT_EQ(dodoe::ibl_math::RadicalInverseBase2(2u), 0.25f);
        EXPECT_FLOAT_EQ(dodoe::ibl_math::RadicalInverseBase3(1u), 1.0f / 3.0f);
        EXPECT_FLOAT_EQ(dodoe::ibl_math::RadicalInverseBase3(3u), 1.0f / 9.0f);
    }

    TEST(IBLMath, CubemapDirectionAndSHBasis) {
        dodoe::Float direction[3]{};
        dodoe::ibl_math::TexelDirection(0u, 0u, 0u, 1u, direction);
        EXPECT_FLOAT_EQ(direction[0], 1.0f);
        EXPECT_FLOAT_EQ(direction[1], 0.0f);
        EXPECT_FLOAT_EQ(direction[2], 0.0f);

        dodoe::UInt32 face = 0;
        dodoe::Float u = 0.0f;
        dodoe::Float v = 0.0f;
        dodoe::ibl_math::DirectionToFaceUV(direction, face, u, v);
        EXPECT_EQ(face, 0u);
        EXPECT_FLOAT_EQ(u, 0.5f);
        EXPECT_FLOAT_EQ(v, 0.5f);

        const dodoe::Float normal[3] = {0.0f, 0.0f, 1.0f};
        dodoe::Float basis[9]{};
        dodoe::ibl_math::EvaluateSHBasis9(normal, basis);
        EXPECT_FLOAT_EQ(basis[0], 0.282095f);
        EXPECT_FLOAT_EQ(basis[2], 0.488603f);
        EXPECT_FLOAT_EQ(basis[6], 0.630784f);
        EXPECT_FLOAT_EQ(basis[8], 0.546274f);
    }

    TEST(IBLMath, FaceTransformAndBrdfLookup) {
        const dodoe::Float source[] = {
            1.0f, 2.0f, 3.0f, 4.0f,
            5.0f, 6.0f, 7.0f, 8.0f
        };
        dodoe::DynamicArray<dodoe::Float> transformed{};
        dodoe::ibl_math::TransformCubemapFace(source, 2u, 1u, 1u, transformed);
        ASSERT_EQ(transformed.size(), 8u);
        EXPECT_FLOAT_EQ(transformed[0], 5.0f);
        EXPECT_FLOAT_EQ(transformed[4], 1.0f);

        dodoe::DynamicArray<dodoe::Float> lut{};
        dodoe::ibl_math::GenerateBrdfLookup(1u, 1u, lut);
        ASSERT_EQ(lut.size(), 4u);
        EXPECT_GE(lut[0], 0.0f);
        EXPECT_GE(lut[1], 0.0f);
        EXPECT_FLOAT_EQ(lut[3], 1.0f);
    }

}

