/**
 * utils.c - 工具函数模块实现
 *
 * 实现随机数生成、向量运算、数值处理等底层工具函数。
 * 体现 C 语言知识点：rand() 使用、基本数学运算、浮点处理
 *
 * 注意：Clamp、Lerp、Vector2Distance、Vector2DistanceSqr 等函数
 *       raylib 6.0 已内置提供，此处不再重复实现。
 */

#include "utils.h"

/* ========== 随机数函数 ========== */

float RandomFloat(float min, float max) {
    /* 使用 rand() 生成 [0, RAND_MAX] 的整数，转换为 [0,1] 再缩放到 [min, max] */
    float normalized = (float)rand() / (float)RAND_MAX;
    return min + normalized * (max - min);
}

int RandomInt(int min, int max) {
    /* rand() % (max - min + 1) 生成 [0, max-min] 区间的数，加 min 得 [min, max] */
    return min + rand() % (max - min + 1);
}

/* ========== 数值限制函数 ========== */

int ClampInt(int value, int min, int max) {
    if (value < min) return min;
    if (value > max) return max;
    return value;
}

/* ========== 向量运算函数 ========== */

Vector2 Vector2NormalizeSafe(Vector2 v) {
    float len = sqrtf(v.x * v.x + v.y * v.y);
    if (len < 0.0001f) {
        /* 零向量，返回零向量避免除零错误 */
        return (Vector2){0.0f, 0.0f};
    }
    return (Vector2){v.x / len, v.y / len};
}

Vector2 Vector2FromAngle(float angle) {
    return (Vector2){cosf(angle), sinf(angle)};
}
