/**
 * utils.h - 工具函数模块
 *
 * 提供数学工具函数、随机数生成、向量运算等辅助功能。
 * 体现 C 语言知识点：函数封装、数学运算、指针传参
 */

#ifndef UTILS_H
#define UTILS_H

#include "raylib.h"
#include "raymath.h"
#include <stdlib.h>
#include <math.h>

/* ========== 数学常量 ========== */
/* 注意：raylib.h 已定义 PI，此处不再重复定义 */
#ifndef PI
#define PI 3.14159265358979323846f
#endif

/* ========== 随机数函数 ========== */

/* 生成 [min, max] 范围内的随机浮点数 */
float RandomFloat(float min, float max);

/* 生成 [min, max] 范围内的随机整数 */
int RandomInt(int min, int max);

/* ========== 数值限制函数 ========== */

/* 将 value 限制在 [min, max] 范围内的整数版本
 * 注：float 版本直接使用 raylib 内置的 Clamp() */
int ClampInt(int value, int min, int max);

/* ========== 向量运算函数 ========== */

/* 将向量归一化，返回单位向量。零向量返回 (0,0) */
Vector2 Vector2NormalizeSafe(Vector2 v);

/* 从角度（弧度）创建单位向量 */
Vector2 Vector2FromAngle(float angle);

#endif /* UTILS_H */
