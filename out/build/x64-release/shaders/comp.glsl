#version 430 core

layout(local_size_x = 16, local_size_y = 16, local_size_z = 1) in;

layout(rgba8, binding = 0) uniform image2D imgOutput;
layout(r32f,  binding = 1) uniform image2D imgDepth;

layout(binding = 0) uniform usampler3D uModelTex;

struct MaterialPalette {
    uint colors[256];
};

struct GpuEntityMeta {
    mat4 invModelMatrix;
    ivec4 sizeAndPalette; // xyz Ч размер в воксел€х, w Ч индекс палитры
    ivec4 extra;
};

layout(std430, binding = 2) readonly buffer MaterialBuffer {
    MaterialPalette materials[];
};

layout(std430, binding = 3) readonly buffer EntityBuffer {
    GpuEntityMeta entities[];
};

uniform vec3 cameraPos;
uniform mat4 viewMatrix;
uniform float fovFactor = 1.25;
uniform vec2 uResolution;

uniform int uBatchStart;
uniform int uBatchCount;
uniform int uClearScreen;

// ===== ѕараметры отрисовки AABB =====
#ifndef ENABLE_AABB
#define ENABLE_AABB 1
#endif
const vec3  AABB_FRONT_COLOR = vec3(0.2, 1.0, 0.4);
const vec3  AABB_BACK_COLOR  = vec3(0.1, 0.5, 0.2);
const float AABB_PIXEL_WIDTH = 2.0;

const int MAX_STEPS = 512;
const float MAX_DIST = 1e20;

vec3 safeDir(vec3 d) {
    return vec3(
        abs(d.x) < 1e-6 ? (d.x >= 0.0 ? 1e-6 : -1e-6) : d.x,
        abs(d.y) < 1e-6 ? (d.y >= 0.0 ? 1e-6 : -1e-6) : d.y,
        abs(d.z) < 1e-6 ? (d.z >= 0.0 ? 1e-6 : -1e-6) : d.z
    );
}

bool intersectAABB(vec3 ro, vec3 rdNorm, vec3 boxMin, vec3 boxMax, out float tMin, out float tMax) {
    vec3 invRd = 1.0 / safeDir(rdNorm);
    vec3 t0 = (boxMin - ro) * invRd;
    vec3 t1 = (boxMax - ro) * invRd;
    vec3 tMinVal = min(t0, t1);
    vec3 tMaxVal = max(t0, t1);
    tMin = max(max(tMinVal.x, tMinVal.y), tMinVal.z);
    tMax = min(min(tMaxVal.x, tMaxVal.y), tMaxVal.z);
    return tMin <= tMax && tMax > 0.0;
}

vec3 getColor(uint paletteIndex, uint materialID) {
    if (materialID == 0u || materialID >= 256u) return vec3(0.0);
    uint rgba = materials[paletteIndex].colors[materialID];
    float r = float((rgba >> 0)  & 0xFFu) / 255.0;
    float g = float((rgba >> 8)  & 0xFFu) / 255.0;
    float b = float((rgba >> 16) & 0xFFu) / 255.0;
    return vec3(r, g, b);
}

bool traceVoxelTexture(
    GpuEntityMeta meta, vec3 ro, vec3 rdNorm, float rayScale,
    float tMin, float tMax, ivec3 dims,
    inout float closestT, out uint hitVoxelID, out vec3 normal
) {
    normal = vec3(0.0);
    hitVoxelID = 0u;

    float maxLocalDist = closestT * rayScale;
    float tStart = max(tMin, 0.0);
    if (tStart >= maxLocalDist || tStart >= tMax) return false;

    ivec3 stepDir = ivec3(
        rdNorm.x >= 0.0 ? 1 : -1,
        rdNorm.y >= 0.0 ? 1 : -1,
        rdNorm.z >= 0.0 ? 1 : -1
    );

    vec3 sRd = safeDir(rdNorm);
    vec3 boxMax = vec3(dims);

    ivec3 mask = ivec3(0);
    if (tMin > 0.0) {
        vec3 t0 = (vec3(0.0) - ro) / sRd;
        vec3 t1 = (boxMax - ro) / sRd;
        vec3 tEnterAxis = min(t0, t1);
        if (tEnterAxis.x >= tEnterAxis.y && tEnterAxis.x >= tEnterAxis.z)
            mask = ivec3(1, 0, 0);
        else if (tEnterAxis.y >= tEnterAxis.x && tEnterAxis.y >= tEnterAxis.z)
            mask = ivec3(0, 1, 0);
        else
            mask = ivec3(0, 0, 1);
    }

    vec3 entryPos = ro + rdNorm * (tStart + 1e-4);
    ivec3 voxelPos = clamp(ivec3(floor(entryPos)), ivec3(0), dims - ivec3(1));

    vec3 deltaDist = abs(1.0 / sRd);

    vec3 nextBoundary = vec3(
        float(voxelPos.x + (stepDir.x > 0 ? 1 : 0)),
        float(voxelPos.y + (stepDir.y > 0 ? 1 : 0)),
        float(voxelPos.z + (stepDir.z > 0 ? 1 : 0))
    );
    vec3 sideDist = (nextBoundary - ro) / sRd;

    float currentT = tStart;

    for (int i = 0; i < MAX_STEPS; i++) {
        if (currentT >= maxLocalDist || currentT >= tMax) break;
        if (voxelPos.x < 0 || voxelPos.x >= dims.x ||
            voxelPos.y < 0 || voxelPos.y >= dims.y ||
            voxelPos.z < 0 || voxelPos.z >= dims.z) break;

        uint voxelID = texelFetch(uModelTex, voxelPos, 0).r;
        if (voxelID != 0u) {
            closestT = currentT / rayScale;
            hitVoxelID = voxelID;
            vec3 localNormal = -vec3(stepDir) * vec3(mask);
            mat3 normalMatrix = transpose(mat3(meta.invModelMatrix));
            normal = normalize(normalMatrix * localNormal);
            return true;
        }

        if (sideDist.x < sideDist.y) {
            if (sideDist.x < sideDist.z) {
                currentT = sideDist.x; sideDist.x += deltaDist.x;
                voxelPos.x += stepDir.x; mask = ivec3(1, 0, 0);
            } else {
                currentT = sideDist.z; sideDist.z += deltaDist.z;
                voxelPos.z += stepDir.z; mask = ivec3(0, 0, 1);
            }
        } else {
            if (sideDist.y < sideDist.z) {
                currentT = sideDist.y; sideDist.y += deltaDist.y;
                voxelPos.y += stepDir.y; mask = ivec3(0, 1, 0);
            } else {
                currentT = sideDist.z; sideDist.z += deltaDist.z;
                voxelPos.z += stepDir.z; mask = ivec3(0, 0, 1);
            }
        }
    }

    return false;
}

// “очка близка к ребру AABB, если она находитс€ в пределах thickness
// сразу от двух (или трЄх) граней одновременно.
bool isNearAABBEdge(vec3 p, vec3 dims, float thickness) {
    vec3 d = min(p, dims - p);
    int nearCount = 0;
    if (d.x < thickness) nearCount++;
    if (d.y < thickness) nearCount++;
    if (d.z < thickness) nearCount++;
    return nearCount >= 2;
}

void main() {
    ivec2 pixelCoords = ivec2(gl_GlobalInvocationID.xy);
    ivec2 texSize = ivec2(uResolution);

    if (pixelCoords.x >= texSize.x || pixelCoords.y >= texSize.y) return;

    vec3 finalColor = vec3(0.05, 0.07, 0.1);
    float closestT = MAX_DIST;

    if (uClearScreen == 0) {
        finalColor = imageLoad(imgOutput, pixelCoords).rgb;
        float prevDepth = imageLoad(imgDepth, pixelCoords).r;
        if (prevDepth > 0.0) {
            closestT = prevDepth;
        }
    }

    uint hitVoxelID = 0u;
    uint hitPaletteIndex = 0u;
    vec3 hitNormal = vec3(0.0);
    bool hitAny = false;

    bool hitBox      = false;
    vec3 hitBoxColor = vec3(0.0);

    if (uBatchCount > 0) {
        vec2 uv = (vec2(pixelCoords) + 0.5 - 0.5 * vec2(texSize)) / float(texSize.y);
        vec3 rd = normalize(vec3(uv * fovFactor, 1.0));
        rd = normalize((inverse(viewMatrix) * vec4(rd, 0.0)).xyz);
        vec3 ro = cameraPos;

        int endIdx = min(uBatchStart + uBatchCount, entities.length());
        for (int i = uBatchStart; i < endIdx; i++) {
            GpuEntityMeta meta = entities[i];
            ivec3 dims = meta.sizeAndPalette.xyz;
            if (dims.x <= 0 || dims.y <= 0 || dims.z <= 0) continue;

            vec3 localRo = (meta.invModelMatrix * vec4(ro, 1.0)).xyz;
            vec3 localRd = (meta.invModelMatrix * vec4(rd, 0.0)).xyz;
            float rayScale = length(localRd);
            if (rayScale < 1e-6) continue;
            vec3 rdNorm = localRd / rayScale;

            float tMin, tMax;
            if (!intersectAABB(localRo, rdNorm, vec3(0.0), vec3(dims), tMin, tMax)) {
                continue;
            }

            float tStart = max(tMin, 0.0);
            if (tStart / rayScale >= closestT) continue;

#if ENABLE_AABB
            // --- ѕередние рЄбра AABB (точка входа луча) ---
            if (tStart > 1e-4 && tStart < tMax) {
                float tWorld = tStart / rayScale;
                if (tWorld < closestT) {
                    vec3 entryP = localRo + rdNorm * tStart;
                    // толщина в пиксел€х -> мировые единицы -> локальные
                    float worldWidth = max(tWorld, 1.0) * fovFactor / uResolution.y * AABB_PIXEL_WIDTH;
                    float localWidth = worldWidth * rayScale;
                    if (isNearAABBEdge(entryP, vec3(dims), localWidth)) {
                        closestT    = tWorld;
                        hitAny      = true;
                        hitBox      = true;
                        hitBoxColor = AABB_FRONT_COLOR;
                    }
                }
            }
#endif

            // --- “рассировка вокселей ---
            {
                float candT = closestT;
                uint candVoxelID = 0u;
                vec3 candNormal = vec3(0.0);
                if (traceVoxelTexture(meta, localRo, rdNorm, rayScale, tMin, tMax, dims,
                                      candT, candVoxelID, candNormal)) {
                    if (candT < closestT) {
                        closestT         = candT;
                        hitVoxelID       = candVoxelID;
                        hitPaletteIndex  = uint(meta.sizeAndPalette.w);
                        hitNormal        = candNormal;
                        hitAny           = true;
                        hitBox           = false;
                    }
                }
            }

#if ENABLE_AABB
            // --- «адние рЄбра AABB (точка выхода луча) ---
            if (tMax > 1e-4) {
                float tWorld = tMax / rayScale;
                if (tWorld < closestT) {
                    vec3 exitP = localRo + rdNorm * tMax;
                    float worldWidth = max(tWorld, 1.0) * fovFactor / uResolution.y * AABB_PIXEL_WIDTH;
                    float localWidth = worldWidth * rayScale;
                    if (isNearAABBEdge(exitP, vec3(dims), localWidth)) {
                        closestT    = tWorld;
                        hitAny      = true;
                        hitBox      = true;
                        hitBoxColor = AABB_BACK_COLOR;
                    }
                }
            }
#endif
        }
    }

    if (hitBox) {
        // „истый цвет без освещени€ Ч удобнее дл€ отладки
        finalColor = hitBoxColor;
    } else if (hitAny && hitVoxelID != 0u) {
        vec3 matColor = getColor(hitPaletteIndex, hitVoxelID);
        vec3 lightDir = normalize(vec3(0.5, 1.0, -0.3));
        float diff = max(dot(hitNormal, lightDir), 0.25);
        finalColor = matColor * diff;
    }

    float outDepth = (closestT < MAX_DIST * 0.5) ? closestT : -1.0;
    imageStore(imgOutput, pixelCoords, vec4(finalColor, 1.0));
    imageStore(imgDepth,  pixelCoords, vec4(outDepth, 0.0, 0.0, 0.0));
}