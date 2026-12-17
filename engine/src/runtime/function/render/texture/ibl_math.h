// do@Redlive

#pragma once

#include "dopch.h"

#include <algorithm>
#include <cmath>

namespace dodoe::ibl_math {

    inline void TexelDirection(UInt32 face, UInt32 x, UInt32 y, UInt32 size, Float* out_dir) {
        const Float s = (static_cast<Float>(x) + 0.5f) / static_cast<Float>(size) * 2.0f - 1.0f;
        const Float t = (static_cast<Float>(y) + 0.5f) / static_cast<Float>(size) * 2.0f - 1.0f;
        switch (face) {
        case 0: out_dir[0] = 1.0f; out_dir[1] = -t; out_dir[2] = -s; break;
        case 1: out_dir[0] = -1.0f; out_dir[1] = -t; out_dir[2] = s; break;
        case 2: out_dir[0] = s; out_dir[1] = 1.0f; out_dir[2] = t; break;
        case 3: out_dir[0] = s; out_dir[1] = -1.0f; out_dir[2] = -t; break;
        case 4: out_dir[0] = s; out_dir[1] = -t; out_dir[2] = 1.0f; break;
        default: out_dir[0] = -s; out_dir[1] = -t; out_dir[2] = -1.0f; break;
        }
    }

    inline void DirectionToFaceUV(const Float* dir, UInt32& face, Float& u, Float& v) {
        const Float ax = dir[0] < 0.0f ? -dir[0] : dir[0];
        const Float ay = dir[1] < 0.0f ? -dir[1] : dir[1];
        const Float az = dir[2] < 0.0f ? -dir[2] : dir[2];
        Float sc = 0.0f;
        Float tc = 0.0f;
        Float ma = 1.0f;
        if (ax >= ay && ax >= az) {
            face = dir[0] >= 0.0f ? 0u : 1u;
            sc = face == 0u ? -dir[2] : dir[2];
            tc = -dir[1];
            ma = ax;
        } else if (ay >= az) {
            face = dir[1] >= 0.0f ? 2u : 3u;
            sc = dir[0];
            tc = face == 2u ? dir[2] : -dir[2];
            ma = ay;
        } else {
            face = dir[2] >= 0.0f ? 4u : 5u;
            sc = face == 4u ? dir[0] : -dir[0];
            tc = -dir[1];
            ma = az;
        }
        const Float inv_ma = 1.0f / ma;
        u = sc * inv_ma * 0.5f + 0.5f;
        v = tc * inv_ma * 0.5f + 0.5f;
    }

    inline void SampleFaceBilinear(const Float* face_data, UInt32 size, Float u, Float v, Float* out_rgba) {
        Float fx = u * static_cast<Float>(size) - 0.5f;
        Float fy = v * static_cast<Float>(size) - 0.5f;
        fx = fx < 0.0f ? 0.0f : fx;
        fy = fy < 0.0f ? 0.0f : fy;
        const UInt32 max_index = size - 1u;
        UInt32 x0 = static_cast<UInt32>(fx);
        UInt32 y0 = static_cast<UInt32>(fy);
        if (x0 > max_index) x0 = max_index;
        if (y0 > max_index) y0 = max_index;
        const UInt32 x1 = x0 + 1u > max_index ? max_index : x0 + 1u;
        const UInt32 y1 = y0 + 1u > max_index ? max_index : y0 + 1u;
        const Float frx = fx - static_cast<Float>(x0);
        const Float fry = fy - static_cast<Float>(y0);
        for (UInt32 c = 0; c < 4u; ++c) {
            const Float c00 = face_data[(static_cast<Size_t>(y0) * size + x0) * 4u + c];
            const Float c10 = face_data[(static_cast<Size_t>(y0) * size + x1) * 4u + c];
            const Float c01 = face_data[(static_cast<Size_t>(y1) * size + x0) * 4u + c];
            const Float c11 = face_data[(static_cast<Size_t>(y1) * size + x1) * 4u + c];
            const Float top = c00 + (c10 - c00) * frx;
            const Float bottom = c01 + (c11 - c01) * frx;
            out_rgba[c] = top + (bottom - top) * fry;
        }
    }

    inline void SampleCubemap(const DynamicArray<Float>* faces, UInt32 size, const Float* dir, Float* out_rgba) {
        UInt32 face = 0;
        Float u = 0.0f;
        Float v = 0.0f;
        DirectionToFaceUV(dir, face, u, v);
        SampleFaceBilinear(faces[face].data(), size, u, v, out_rgba);
    }

    inline void TransformCubemapFace(const Float* source_rgba, UInt32 width, UInt32 height,
                                     UInt32 transform_mode, DynamicArray<Float>& out_rgba) {
        out_rgba.resize(static_cast<Size_t>(width) * height * 4u);
        for (UInt32 y = 0; y < height; ++y) {
            for (UInt32 x = 0; x < width; ++x) {
                UInt32 source_x = x;
                UInt32 source_y = y;
                if (transform_mode == 1u) { source_x = width - 1u - x; }
                else if (transform_mode == 2u) { source_y = height - 1u - y; }
                else if (transform_mode == 3u) {
                    source_x = width - 1u - x;
                    source_y = height - 1u - y;
                }
                const Size_t source_index = (static_cast<Size_t>(source_y) * width + source_x) * 4u;
                const Size_t target_index = (static_cast<Size_t>(y) * width + x) * 4u;
                out_rgba[target_index] = source_rgba[source_index];
                out_rgba[target_index + 1] = source_rgba[source_index + 1];
                out_rgba[target_index + 2] = source_rgba[source_index + 2];
                out_rgba[target_index + 3] = source_rgba[source_index + 3];
            }
        }
    }

    inline Float RadicalInverseBase2(UInt32 index) {
        UInt32 bits = index;
        bits = (bits << 16u) | (bits >> 16u);
        bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
        bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
        bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
        bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
        return static_cast<Float>(static_cast<Double>(bits) * 2.3283064365386963e-10);
    }

    inline Float RadicalInverseBase3(UInt32 index) {
        UInt32 bits = index;
        Float result = 0.0f;
        Float scale = 1.0f / 3.0f;
        while (bits != 0u) {
            result += static_cast<Float>(bits % 3u) * scale;
            bits /= 3u;
            scale /= 3.0f;
        }
        return result;
    }

    inline void EvaluateSHBasis9(const Float* dir, Float* out_basis) {
        const Float x = dir[0];
        const Float y = dir[1];
        const Float z = dir[2];
        out_basis[0] = 0.282095f;
        out_basis[1] = 0.488603f * y;
        out_basis[2] = 0.488603f * z;
        out_basis[3] = 0.488603f * x;
        out_basis[4] = 1.092548f * x * z;
        out_basis[5] = 1.092548f * y * z;
        out_basis[6] = 0.315392f * (3.0f * z * z - 1.0f);
        out_basis[7] = 1.092548f * x * y;
        out_basis[8] = 0.546274f * (x * x - y * y);
    }

    inline void AccumulateDiffuseSH(const Float* face_rgba, UInt32 face, UInt32 size,
                                    Float texel_weight, Float sh_accum[9][3]) {
        for (UInt32 y = 0; y < size; ++y) {
            for (UInt32 x = 0; x < size; ++x) {
                Float direction[3];
                TexelDirection(face, x, y, size, direction);
                Float basis[9];
                EvaluateSHBasis9(direction, basis);
                const Size_t pixel_index = (static_cast<Size_t>(y) * size + x) * 4u;
                for (UInt32 b = 0; b < 9u; ++b) {
                    sh_accum[b][0] += face_rgba[pixel_index] * basis[b] * texel_weight;
                    sh_accum[b][1] += face_rgba[pixel_index + 1] * basis[b] * texel_weight;
                    sh_accum[b][2] += face_rgba[pixel_index + 2] * basis[b] * texel_weight;
                }
            }
        }
    }

    inline void ConvolveDiffuseSH(const Float sh_accum[9][3], Vector4f out_irradiance[9]) {
        constexpr Float kPi = 3.14159265358979f;
        const Float convolution[9] = {
            kPi, 2.0f * kPi / 3.0f, 2.0f * kPi / 3.0f, 2.0f * kPi / 3.0f,
            kPi / 4.0f, kPi / 4.0f, kPi / 4.0f, kPi / 4.0f, kPi / 4.0f
        };
        for (UInt32 b = 0; b < 9u; ++b) {
            const Float scale = convolution[b] / kPi;
            out_irradiance[b] = Vector4f(
                sh_accum[b][0] * scale,
                sh_accum[b][1] * scale,
                sh_accum[b][2] * scale,
                0.0f);
        }
    }

    inline void PrefilterFaceGGX(Float* dst, const DynamicArray<Float>* src_faces, UInt32 src_size,
                                 UInt32 face, UInt32 dst_size, Float roughness) {
        constexpr UInt32 kSampleCount = 32;
        const Float alpha = roughness * roughness;
        for (UInt32 y = 0; y < dst_size; ++y) {
            for (UInt32 x = 0; x < dst_size; ++x) {
                Float n[3];
                TexelDirection(face, x, y, dst_size, n);
                const Float up[3] = {0.0f, 0.0f, 1.0f};
                const Float fallback_up[3] = {1.0f, 0.0f, 0.0f};
                const Float* up_vec = (n[2] * n[2] < 0.999f) ? up : fallback_up;
                Float tx[3] = {
                    up_vec[1] * n[2] - up_vec[2] * n[1],
                    up_vec[2] * n[0] - up_vec[0] * n[2],
                    up_vec[0] * n[1] - up_vec[1] * n[0]
                };
                Float tx_len = std::sqrt(tx[0] * tx[0] + tx[1] * tx[1] + tx[2] * tx[2]);
                if (tx_len < 1e-6f) {
                    tx_len = 1.0f;
                }
                tx[0] /= tx_len;
                tx[1] /= tx_len;
                tx[2] /= tx_len;
                const Float ty[3] = {
                    n[1] * tx[2] - n[2] * tx[1],
                    n[2] * tx[0] - n[0] * tx[2],
                    n[0] * tx[1] - n[1] * tx[0]
                };

                Float accum[4] = {0.0f, 0.0f, 0.0f, 0.0f};
                Float total_weight = 0.0f;
                for (UInt32 sample = 0; sample < kSampleCount; ++sample) {
                    const Float u1 = RadicalInverseBase2(sample);
                    const Float u2 = RadicalInverseBase3(sample);
                    const Float phi = 6.2831853f * u1;
                    const Float cos_theta = std::sqrt(
                        (1.0f - u2) / (1.0f + (alpha * alpha - 1.0f) * u2));
                    const Float sin_theta = std::sqrt(
                        1.0f - std::max(0.0f, 1.0f - cos_theta * cos_theta));
                    const Float h[3] = {
                        tx[0] * (sin_theta * std::cos(phi)) + ty[0] * (sin_theta * std::sin(phi)) + n[0] * cos_theta,
                        tx[1] * (sin_theta * std::cos(phi)) + ty[1] * (sin_theta * std::sin(phi)) + n[1] * cos_theta,
                        tx[2] * (sin_theta * std::cos(phi)) + ty[2] * (sin_theta * std::sin(phi)) + n[2] * cos_theta
                    };
                    const Float ndot_h = n[0] * h[0] + n[1] * h[1] + n[2] * h[2];
                    const Float l[3] = {
                        2.0f * ndot_h * h[0] - n[0],
                        2.0f * ndot_h * h[1] - n[1],
                        2.0f * ndot_h * h[2] - n[2]
                    };
                    const Float ndot_l = n[0] * l[0] + n[1] * l[1] + n[2] * l[2];
                    if (ndot_l > 0.0f) {
                        Float color[4];
                        SampleCubemap(src_faces, src_size, l, color);
                        for (UInt32 c = 0; c < 3u; ++c) {
                            accum[c] += color[c] * ndot_l;
                        }
                        total_weight += ndot_l;
                    }
                }
                const Float inv_weight = 1.0f / std::max(total_weight, 1e-5f);
                const Size_t di = (static_cast<Size_t>(y) * dst_size + x) * 4u;
                dst[di] = accum[0] * inv_weight;
                dst[di + 1] = accum[1] * inv_weight;
                dst[di + 2] = accum[2] * inv_weight;
                dst[di + 3] = 1.0f;
            }
        }
    }

    inline void GenerateBrdfLookup(UInt32 lut_size, UInt32 sample_count, DynamicArray<Float>& lut) {
        constexpr Float kPi = 3.14159265358979f;
        lut.resize(static_cast<Size_t>(lut_size) * lut_size * 4u);
        for (UInt32 v = 0; v < lut_size; ++v) {
            const Float roughness = (static_cast<Float>(v) + 0.5f) / static_cast<Float>(lut_size);
            for (UInt32 u = 0; u < lut_size; ++u) {
                const Float ndot_v = std::min(
                    (static_cast<Float>(u) + 0.5f) / static_cast<Float>(lut_size), 0.99f);
                const Float view[3] = {ndot_v, std::sqrt(std::max(0.0f, 1.0f - ndot_v * ndot_v)), 0.0f};
                const Float alpha = roughness * roughness;
                Float sum_scale = 0.0f;
                Float sum_bias = 0.0f;
                for (UInt32 sample = 0; sample < sample_count; ++sample) {
                    const Float u1 = RadicalInverseBase2(sample);
                    const Float u2 = RadicalInverseBase3(sample);
                    const Float phi = 2.0f * kPi * u1;
                    const Float cos_theta = std::sqrt(
                        (1.0f - u2) / (1.0f + (alpha * alpha - 1.0f) * u2));
                    const Float sin_theta = std::sqrt(std::max(0.0f, 1.0f - cos_theta * cos_theta));
                    const Float h[3] = {sin_theta * std::cos(phi), sin_theta * std::sin(phi), cos_theta};
                    const Float ndot_h = cos_theta;
                    const Float vdot_h_raw = view[0] * h[0] + view[1] * h[1] + view[2] * h[2];
                    const Float vdot_h = std::max(vdot_h_raw, 1e-5f);
                    const Float l[3] = {
                        2.0f * ndot_h * h[0] - view[0],
                        2.0f * ndot_h * h[1] - view[1],
                        2.0f * ndot_h * h[2] - view[2]
                    };
                    const Float ndot_l = std::max(l[2], 0.0f);
                    if (ndot_l > 0.0f) {
                        const Float vis_v = ndot_l * (ndot_v * (1.0f - alpha) + alpha);
                        const Float vis_l = ndot_v * (ndot_l * (1.0f - alpha) + alpha);
                        const Float vis = 0.5f / std::max(vis_v + vis_l, 1e-5f);
                        const Float g_vis = vis * vdot_h / std::max(ndot_h * ndot_v, 1e-5f);
                        const Float fc = std::pow(1.0f - vdot_h, 5.0f);
                        sum_scale += (1.0f - fc) * g_vis;
                        sum_bias += fc * g_vis;
                    }
                }
                const Size_t di = (static_cast<Size_t>(v) * lut_size + u) * 4u;
                lut[di] = sum_scale / static_cast<Float>(sample_count);
                lut[di + 1] = sum_bias / static_cast<Float>(sample_count);
                lut[di + 2] = 0.0f;
                lut[di + 3] = 1.0f;
            }
        }
    }

} // namespace dodoe::ibl_math
