// BulkLight.cpp
#if !defined(AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)
#define AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_

#define STB_IMAGE_IMPLEMENTATION // 让库生效，必须加这行

// 1. 先定义关键宏
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

// 2. 先包含标准库 (关键!)
#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <assert.h>
#include <algorithm>
#include"stb_image.h"

// 3. 显式处理 exit 声明冲突
#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable: 4005) // 禁用宏重定义警告
#define _CRT_DECLARE_NONSTDC_NAMES 1 // 允许标准名称
#include <corecrt.h> // 显式包含 CRT 声明
#pragma warning(pop)
#endif

// 4. 包含 Windows 头文件
#include <windows.h>
#include <mmsystem.h>

// 5. OpenGL 头文件
#include <GL/gl.h>
#include <GL/glu.h>
#include <GL/glaux.h>

// 6. 库链接
#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "glu32.lib")
#pragma comment(lib, "glaux.lib")

#include "BulkLight.h"
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

// 7. 宏定义
#define RAND_COORD(x) ((float)rand()/RAND_MAX * (x))
#define FRAND (((float)rand()-(float)rand())/RAND_MAX)

// 8. 使用标准 min/max
using std::min;
using std::max;

#endif // !defined(AFX_STDAFX_H__A9DB83DB_A9FD_11D0_BFD1_444553540000__INCLUDED_)
#pragma once

static float lightPosition[] = { 0.0f, 5.0f, 0.0f, 1.0f }; // y=5.0
static float diffuseLight[] = { 1.0f, 1.0f, 0.8f, 1.0f };  // 暖白色
static float specularLight[] = { 1.0f, 1.0f, 0.8f, 1.0f };
BulkLight::BulkLight() {
    m_Angle = 0.0f;

    // 初始化GLU二次曲面对象
    m_quadric = gluNewQuadric();
    if (m_quadric) {
        gluQuadricNormals(m_quadric, GLU_SMOOTH);
        gluQuadricTexture(m_quadric, GL_TRUE); // <<< 修改：开启纹理坐标生成
    }

    // 初始化体积光参数
    m_lightHeight = 5.0f;
    m_lightSamples = 64;
    m_lightDecay = 0.95f;
    m_lightExposure = 0.3f;

    // 保留原变量初始化
    m_bRedX = m_bGreenX = m_bBlueX = 0.0f;
    m_bRedY = m_bGreenY = m_bBlueY = 0.0f;
    m_bYellowX = m_bYellowY = 0.0f;
    m_bCyanX = m_bCyanY = 0.0f;
    m_bMagentaX = m_bMagentaY = 0.0f;
    m_bWhiteX = m_bWhiteY = 0.0f;

    // 初始化尘埃粒子系统
    m_dustParticles = nullptr;
    m_numDustParticles = 0;
    m_particleTime = 0.0f;
    // 体积光参数调整为尘埃参数
    m_lightHeight = 5.0f;
    m_lightSamples = 500;   // 粒子数量
    m_lightDecay = 0.95f;   // 透明度衰减
    m_lightExposure = 0.3f; // 亮度强度

    // 初始化光源位置 (现在这只是一个初始值，会被动画覆盖)
    m_lightPosition[0] = 4.0f;
    m_lightPosition[1] = 4.0f;
    m_lightPosition[2] = 0.0f;

    // 初始化新的轨道参数
    m_orbitalTime = 0.0f;
    m_orbitRadius = 5.0f; // 让光源在半径为5的圆上运动
    m_orbitHeight = 4.0f; // 轨道的高度固定在 y=4
    m_orbitSpeed = 0.3f;  // 动画速度，可以调整


}
BulkLight::~BulkLight() {
	CleanUp();

    // 清理粒子系统
    if (m_dustParticles) {
        delete[] m_dustParticles;
        m_dustParticles = nullptr;
    }
}

void BulkLight::CleanUp() {
    if (m_quadric) {
        gluDeleteQuadric(m_quadric);
        m_quadric = nullptr;
    }
}

// 初始化尘埃粒子
void BulkLight::InitDustParticles(int numParticles) {
    if (m_dustParticles) {
        delete[] m_dustParticles;
        m_dustParticles = nullptr;
    }

    m_numDustParticles = numParticles;
    m_dustParticles = new DustParticle[m_numDustParticles];

    // 初始化所有粒子
    for (int i = 0; i < m_numDustParticles; ++i) {
        ResetDustParticle(i);
    }
}

 //重置单个粒子
void BulkLight::ResetDustParticle(int index) {
    DustParticle& p = m_dustParticles[index];

    // --- 在光源的局部坐标系中定义光锥 ---
    float coneApexY = 0.0f;           // 局部顶点永远是 (0,0,0)
    float coneLength = 7.0f;          // 定义光锥的长度，可以调整
    float coneBaseRadius = 2.0f;      // 光锥末端的半径

    // 1. 在光锥长度范围内随机生成一个距离
    float lengthRatio = (rand() % 100) / 100.0f; // 0.0 (顶点) 到 1.0 (末端)
    p.y = coneApexY - lengthRatio * coneLength;  // 粒子在局部的-Y轴上

    // 2. 根据距离计算该位置的光锥半径
    float radius = coneBaseRadius * lengthRatio;

    // 3. 随机一个平面角度
    float angle = (rand() % 1000) / 1000.0f * 3.14159265f * 2.0f;

    // 4. 计算局部的 X 和 Z 位置
    p.x = cos(angle) * radius;
    p.z = sin(angle) * radius;

    // 5. 设置局部速度 - 模拟沿光锥向下扩散
    float speed = 0.03f + 0.02f * lengthRatio;
    float radialSpeed = 0.015f * lengthRatio;
    float dirX = 0.0f, dirZ = 0.0f;
    if (radius > 0.01f) {
        dirX = p.x / radius;
        dirZ = p.z / radius;
    }
    p.vx = dirX * radialSpeed;
    p.vy = -speed; // 速度永远是沿着局部的 -Y 方向
    p.vz = dirZ * radialSpeed;

    // --- 其他属性设置 (这部分逻辑可以保持) ---
    p.ax = (rand() % 100 - 50) / 10000.0f;
    p.ay = -0.001f;
    p.az = (rand() % 100 - 50) / 10000.0f;

    p.r = 1.0f;
    p.g = 1.0f;
    p.b = 0.85f + (rand() % 30) / 100.0f;

    p.a = 0.3f + 0.3f * lengthRatio;
    p.size = 0.5f + 1.5f * lengthRatio;

    p.maxLife = 1.5f + 2.0f * lengthRatio;
    p.lifetime = p.maxLife;
    p.active = true;
}

//void BulkLight::ResetDustParticle(int index) {
//    DustParticle& p = m_dustParticles[index];
//
//    // 生成位置在球体上方 (球体半径1.0，所以y=1.2到2.0之间)
//    float baseHeight = 1.1f; // 球体顶部上方0.1单位
//    float heightRange = 1.5f; // 向上延伸1.5单位
//
//    // 从光源到球体上方的锥形区域内生成粒子
//    float coneHeight = m_lightHeight - baseHeight;
//    float coneRadius = 1.2f; // 光束底部半径
//
//    // 随机高度 (从球体上方到光源之间)
//    float heightRatio = (rand() % 100) / 100.0f;
//    p.y = baseHeight + heightRatio * (m_lightHeight - baseHeight - 0.3f); // 留点空间给光源
//
//    // 随机角度
//    float angle = (rand() % 1000) / 1000.0f * 3.14159265f * 2.0f;
//
//    // 随机半径 (锥形分布，越靠近光源半径越大)
//    float radiusRatio = (p.y - baseHeight) / (m_lightHeight - baseHeight);
//    float maxRadius = coneRadius * radiusRatio;
//    float radius = maxRadius * (rand() % 100) / 100.0f;
//
//    p.x = cos(angle) * radius;
//    p.z = sin(angle) * radius;
//
//    // 随机初始速度 (从光源方向发散)
//    float directionX = p.x / max(0.1f, radius); // 归一化方向
//    float directionZ = p.z / max(0.1f, radius);
//
//    // 速度向量指向远离光源中心的方向
//    p.vx = directionX * 0.01f * (rand() % 50 + 50) / 100.0f; // 0.005 to 0.01
//    p.vy = -0.04f - (rand() % 100) / 2500.0f; // 向下速度 (比之前更快)
//    p.vz = directionZ * 0.01f * (rand() % 50 + 50) / 100.0f; // 0.005 to 0.01
//
//    // 加速度 (微弱重力)
//    p.ax = 0.0f;
//    p.ay = -0.003f;
//    p.az = 0.0f;
//
//    // 颜色 (暖白色)
//    p.r = 1.0f;
//    p.g = 1.0f;
//    p.b = 0.85f + (rand() % 30) / 100.0f; // 带点黄色 
//    // 透明度和大小
//    p.a = 0.4f + (rand() % 60) / 100.0f; // 0.4 to 1.0
//    p.size = 1.2f + (rand() % 50) / 10.0f; // 1.5 to 6.5
//
//    // 生命周期 (5-15秒)
//    p.maxLife = 2.0f + (rand() % 1000) / 100.0f;
//    p.lifetime = p.maxLife;
//    p.active = true;
//}


void BulkLight::UpdateDustParticles(float deltaTime) {
    float timeVal = m_orbitalTime;
    float distToSphereCenter = sqrt(m_lightPosition[0] * m_lightPosition[0] +
        m_lightPosition[1] * m_lightPosition[1] +
        m_lightPosition[2] * m_lightPosition[2]);

    for (int i = 0; i < m_numDustParticles; ++i) {
        DustParticle& p = m_dustParticles[i];

        // 如果粒子死了，我们让它重生在光源附近
        if (!p.active || p.lifetime <= 0.0f) {
            ResetDustParticle(i);
            continue;
        }

        // --- 丁达尔效应的物理 ---
        // 粒子不需要大幅度移动，它们应该像空气中悬浮的灰尘一样
        // 只有轻微的扰动，保持光锥的形状是第一位的

        // 1. 极其缓慢的向下漂浮 (沉降)
        p.y -= 0.1f * deltaTime;

        // 2. 微小的布朗运动 (随机抖动)
        // 使用简单的随机数代替复杂的噪声，效率更高且对于光束足够了
        p.x += (FRAND * 0.2f) * deltaTime;
        p.z += (FRAND * 0.2f) * deltaTime;

        // 3. 【关键】限制在圆锥体内
        // 我们假设光是从 (0,0,0) (局部坐标) 向下发射的
        // 简单的圆锥体检查：x^2 + z^2 < (radius_at_y)^2
        // 随着 y 越向下 (负数)，半径越大
        float depth = -p.y; // 距离光源的距离
        if (depth < 0) depth = 0;

        float maxRadius = 0.5f + depth * 0.4f; // 锥体张角控制
        float distSq = p.x * p.x + p.z * p.z;

        float sphereLocalY = -distToSphereCenter;

        // 计算粒子到球心的距离
        float dx = p.x - 0.0f;
        float dy = p.y - sphereLocalY;
        float dz = p.z - 0.0f;
        float distSquare = dx * dx + dy * dy + dz * dz;

        // 1. 如果粒子进入了球体内部，杀死它
        if (distSquare < 1.0f * 1.0f) { // 1.0f 是球体半径
            p.lifetime = -1.0f; // 立即死亡
            continue;
        }

        // 2.如果粒子在球体后面 (Shadow Volume)，杀死它
        // 简单判断：如果在球体下方且X/Z范围在阴影内
        if (p.y < sphereLocalY && (p.x * p.x + p.z * p.z) < 0.8f) {
            p.lifetime -= deltaTime * 10.0f; // 快速消散
        }


        // 如果飘出了光锥，通过减少寿命让它快速消失，而不是生硬地重置
        if (distSquare > maxRadius * maxRadius) {
            p.lifetime -= deltaTime * 5.0f; // 快速死亡
        }
        else {
            p.lifetime -= deltaTime; // 正常衰减
        }

        // 真正的死亡重置
        if (p.y < -8.0f) {
            p.lifetime = -1.0f;
        }
    }
}

void BulkLight::DrawDustParticles() {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT | GL_TRANSFORM_BIT);

    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, m_particleTex);

    // 使用加性混合：颜色会越叠越亮，形成光束核心
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDepthMask(GL_FALSE); // 必须关闭深度写入

    // 获取摄像机向量用于广告牌计算
    float modelview[16];
    glGetFloatv(GL_MODELVIEW_MATRIX, modelview);
    // 提取摄像机的 Right 向量 (矩阵的第一列)
    float rightX = modelview[0];
    float rightY = modelview[4];
    float rightZ = modelview[8];

    // 定义光的方向向量 (在局部空间中，光是沿着 -Y 轴发射的)
    // 我们希望粒子沿 Y 轴拉长
    float beamAxisX = 0.0f;
    float beamAxisY = 1.0f;
    float beamAxisZ = 0.0f;

    glBegin(GL_QUADS);
    for (int i = 0; i < m_numDustParticles; ++i) {
        DustParticle& p = m_dustParticles[i];
        if (!p.active) continue;

        // --- 视觉改进 1: 距离衰减 ---
       // 离光源越远(y越小)，透明度越低
        float distFactor = 1.0f - (abs(p.y) / 8.0f);
        if (distFactor < 0) distFactor = 0;

        float alpha = p.a * (p.lifetime / p.maxLife) * m_lightExposure * distFactor * 0.015f; // 降低整体Alpha
        glColor4f(1.0f, 0.98f, 0.9f, alpha);

        // --- 视觉改进 2: 拉伸粒子 ---
        // 宽度 (W) 保持原来的 size，受 right 向量控制，保证总是面朝相机左右
        // 高度 (H) 不受相机影响，固定沿着光束方向 (Y轴)

        float W = p.size * 2.5f;   // 宽度变大 8-10 倍！让它们横向重叠
        float H = p.size * 4.0f;   // 高度也适当拉长，保持光束感

        // 计算四个顶点
        // 这里的逻辑是：左右偏移使用摄像机的Right向量，上下偏移直接使用局部Y轴

        // 左上
        glTexCoord2f(0.0f, 0.0f);
        glVertex3f(p.x - rightX * W, p.y + H, p.z - rightZ * W);

        // 左下
        glTexCoord2f(0.0f, 1.0f);
        glVertex3f(p.x - rightX * W, p.y - H, p.z - rightZ * W);

        // 右下
        glTexCoord2f(1.0f, 1.0f);
        glVertex3f(p.x + rightX * W, p.y - H, p.z + rightZ * W);

        // 右上
        glTexCoord2f(1.0f, 0.0f);
        glVertex3f(p.x + rightX * W, p.y + H, p.z + rightZ * W);
    }
    glEnd();

    glDepthMask(GL_TRUE);
    glDisable(GL_TEXTURE_2D);
    glPopAttrib();
}

void BulkLight::InitParticleTexture() {
    const int size = 128; // 加大分辨率让渐变更细腻
    GLubyte image[size][size][4];

    for (int i = 0; i < size; i++) {
        for (int j = 0; j < size; j++) {
            float x = (float)i - (size / 2.0f);
            float y = (float)j - (size / 2.0f);
            // 归一化距离 0.0 ~ 1.0
            float dist = sqrt(x * x + y * y) / (size / 2.0f);

            GLubyte color = 255;
            float alpha = 0.0f;

            if (dist < 1.0f) {
                alpha = 1.0f - dist; // 简单的线性衰减，有时候融合效果更好
                if (alpha < 0) alpha = 0;
                alpha = pow(alpha, 2.0f); 

                // 强制边缘归零，防止出现方形边缘
                if (alpha < 0.01f) alpha = 0.0f;
            }

            image[i][j][0] = color;
            image[i][j][1] = color;
            image[i][j][2] = color;
            image[i][j][3] = (GLubyte)(alpha * 255);
        }
    }

    glGenTextures(1, &m_particleTex);
    glBindTexture(GL_TEXTURE_2D, m_particleTex);
    // 关键：使用 GL_CLAMP_TO_EDGE 防止边缘出现一条线
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size, size, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
}

void BulkLight::InitTexture() {
    const int texWidth = 256; // 纹理的宽度，256个像素点足以形成平滑渐变
    GLubyte texture[texWidth][3];

    // 定义起始颜色: 绛蓝色 (一个深的、略带紫的蓝色)
    float startColor[3] = { 0.1f, 0.05f, 0.3f };

    // 定义结束颜色: 淡黄色
    float endColor[3] = { 1.0f, 1.0f, 0.8f };

    for (int i = 0; i < texWidth; ++i) {
        // 将纹理内的位置归一化到 [0, 1] 区间
        float t = i / (float)(texWidth - 1);

        float r, g, b;

        // 我们将纹理一分为二：
        // 前半部分 (t <= 0.5) 将用于球体的背光面。
        // 后半部分 (t > 0.5) 将用于球体的受光面。
        if (t <= 0.5f) {
            // 在背光区域，始终使用纯粹的“绛蓝色”。
            r = startColor[0];
            g = startColor[1];
            b = startColor[2];
        }
        else {
            // 在受光区域，创建一个从绛蓝到淡黄的渐变。
            // 首先，将 t 的范围从 [0.5, 1.0] 重新映射到 [0, 1] 以便插值。
            float local_t = (t - 0.5f) * 2.0f;

            // 在起始色和结束色之间进行线性插值。
            r = (1.0f - local_t) * startColor[0] + local_t * endColor[0];
            g = (1.0f - local_t) * startColor[1] + local_t * endColor[1];
            b = (1.0f - local_t) * startColor[2] + local_t * endColor[2];
        }

        // 将浮点颜色值转换为GLubyte
        texture[i][0] = (GLubyte)(r * 255.0f);
        texture[i][1] = (GLubyte)(g * 255.0f);
        texture[i][2] = (GLubyte)(b * 255.0f);
    }

    // --- 下面的OpenGL纹理设置代码保持不变 ---
    glGenTextures(1, &m_colorRampTex);
    glBindTexture(GL_TEXTURE_1D, m_colorRampTex);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage1D(GL_TEXTURE_1D, 0, GL_RGB, texWidth, 0, GL_RGB, GL_UNSIGNED_BYTE, texture);
}





void BulkLight::init(int Width, int Height)  {
    glViewport(0, 0, Width, Height);

    // 投影矩阵
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (GLfloat)Width / (GLfloat)Height, 0.1f, 100.0f);

    // 模型视图矩阵
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // OpenGL状态设置
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE); // 禁用背面剔除，确保所有墙面可见
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);

    // 光源属性
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuseLight);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specularLight);

    // 混合设置 (用于体积光)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    InitTexture();

    InitSkyboxTexture();

    // 初始化尘埃粒子系统
    InitDustParticles(m_lightSamples);
    InitParticleTexture();//初始化粒子纹理
}

void BulkLight::drawQuads() {
    // 关闭混合，准备渲染不透明墙壁
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);

    // 底面 (y = -1.5) - 米白
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glColor3f(0.412f,0.412f,0.412f); // 米白
    glVertex3f(-2.5f, -1.5f, 2.5f);
    glVertex3f(2.5f, -1.5f, 2.5f);
    glVertex3f(2.5f, -1.5f, -2.5f);
    glVertex3f(-2.5f, -1.5f, -2.5f);
    glEnd();

    // 左侧面 (x = -2.5) - 深紫色
    glBegin(GL_QUADS);
    glNormal3f(1.0f, 0.0f, 0.0f);
    glColor3f(0.08f, 0.05f, 0.12f); // 深紫色
    glVertex3f(-2.5f, -1.5f, -2.5f);
    glVertex3f(-2.5f, -1.5f, 2.5f);
    glVertex3f(-2.5f, 1.5f, 2.5f);
    glVertex3f(-2.5f, 1.5f, -2.5f);
    glEnd();
    // 右侧面 (x = 2.5) - 深紫色
    glBegin(GL_QUADS);
    glNormal3f(-1.0f, 0.0f, 0.0f);
    glColor3f(0.08f, 0.05f, 0.12f); // 深紫色
    glVertex3f(2.5f, -1.5f, 2.5f);
    glVertex3f(2.5f, -1.5f, -2.5f);
    glVertex3f(2.5f, 1.5f, -2.5f);
    glVertex3f(2.5f, 1.5f, 2.5f);
    glEnd();

    // 背景面 (z = -2.5) - 最深的蓝色 (增强对比度)
    glBegin(GL_QUADS);
    glNormal3f(0.0f, 0.0f, 1.0f);
    glColor3f(0.02f, 0.02f, 0.08f); // 几乎黑色，带蓝色色调
    glVertex3f(-2.5f, -1.5f, -2.5f);
    glVertex3f(2.5f, -1.5f, -2.5f);
    glVertex3f(2.5f, 1.5f, -2.5f);
    glVertex3f(-2.5f, 1.5f, -2.5f);
    glEnd();
}

void BulkLight::drawSphere() {
    //glColor3f(0.8f, 0.8f, 1.0f); 
    //glPushMatrix();
    //glTranslatef(0.0f, 0.0f, 0.0f); // 球体在原点
    //gluSphere(m_quadric, 1.0f, 32, 32); // 半径1.0
    //glPopMatrix();

     // 1. 获取从球体中心(0,0,0)指向光源的单位向量
    float lightDir[3];
    lightDir[0] = m_lightPosition[0];
    lightDir[1] = m_lightPosition[1];
    lightDir[2] = m_lightPosition[2];

    float len = sqrt(lightDir[0] * lightDir[0] + lightDir[1] * lightDir[1] + lightDir[2] * lightDir[2]);
    if (len > 0.001f) {
        lightDir[0] /= len;
        lightDir[1] /= len;
        lightDir[2] /= len;
    }

    // 2. 动态定义纹理坐标生成的平面方程
    // 目标：纹理坐标 s = 0.5 * (顶点法线 • 光源方向) + 0.5
    // 这会将点积结果从[-1, 1]范围映射到纹理坐标的[0, 1]范围。
    // 明暗交界线处(点积=0)的s坐标正好是0.5，完美对应我们纹理的分割点。
    GLfloat plane[] = {
        0.5f * lightDir[0],  // x系数
        0.5f * lightDir[1],  // y系数
        0.5f * lightDir[2],  // z系数
        0.5f                 // 常量偏移
    };

    // 3. 设置OpenGL状态
    glEnable(GL_TEXTURE_1D);
    glBindTexture(GL_TEXTURE_1D, m_colorRampTex);
    glEnable(GL_TEXTURE_GEN_S);

    // 使用OBJECT_LINEAR，因为我们的平面方程是基于物体自身坐标系的
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGenfv(GL_S, GL_OBJECT_PLANE, plane);

    // MODULATE模式会把我们的彩色渐变和OpenGL计算出的光影（明暗）叠乘
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);

    // 设置基础颜色为白色，以确保光影的纯粹性
    glColor3f(1.0f, 1.0f, 1.0f);

    // 4. 绘制球体
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    gluSphere(m_quadric, 1.0f, 32, 32);
    glPopMatrix();

    // 5. 清理状态，避免影响其他物体渲染
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_1D);
}

void BulkLight::Keyboardcontrol() {
    // 旋转控制
    if (GetAsyncKeyState(VK_LEFT) & 0x8000) m_Angle -= 1.0f;
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000) m_Angle += 1.0f;

    // 光源高度控制 
    if (GetAsyncKeyState('W') & 0x8000) m_lightHeight = min(10.0f, m_lightHeight + 0.1f);
    if (GetAsyncKeyState('S') & 0x8000) m_lightHeight = max(2.0f, m_lightHeight - 0.1f);

    //// 体积光参数调整
    //if (GetAsyncKeyState('Q') & 0x8000) m_lightSamples = max(16, m_lightSamples - 4);
    //if (GetAsyncKeyState('E') & 0x8000) m_lightSamples = min(128, m_lightSamples + 4);
    //if (GetAsyncKeyState('A') & 0x8000) m_lightDecay = max(0.8f, m_lightDecay - 0.01f);
    //if (GetAsyncKeyState('D') & 0x8000) m_lightDecay = min(0.99f, m_lightDecay + 0.01f);
    //if (GetAsyncKeyState('Z') & 0x8000) m_lightExposure = max(0.1f, m_lightExposure - 0.01f);
    //if (GetAsyncKeyState('C') & 0x8000) m_lightExposure = min(1.0f, m_lightExposure + 0.01f);

    // 尘埃参数调整
    if (GetAsyncKeyState('Q') & 0x8000) m_lightSamples = max(100, m_lightSamples - 50);
    if (GetAsyncKeyState('E') & 0x8000) m_lightSamples = min(120000, m_lightSamples + 50);
    /*if (GetAsyncKeyState('A') & 0x8000) m_lightDecay = max(0.7f, m_lightDecay - 0.01f);
    if (GetAsyncKeyState('D') & 0x8000) m_lightDecay = min(0.99f, m_lightDecay + 0.01f);*/
    if (GetAsyncKeyState('Z') & 0x8000) m_lightExposure = max(0.1f, m_lightExposure - 0.01f);
    if (GetAsyncKeyState('C') & 0x8000) m_lightExposure = min(20.0f, m_lightExposure + 0.01f);

    // 重新初始化粒子系统
    if (GetAsyncKeyState('Q') & 0x8000 || GetAsyncKeyState('E') & 0x8000) {
        InitDustParticles(m_lightSamples);
    }

}



void BulkLight::MakeShadowMap(float points[16], float lightPos[4], float plane[4]) {
    float dot;
    dot = plane[0] * lightPos[0] +
        plane[1] * lightPos[1] +
        plane[2] * lightPos[2] +
        plane[3] * lightPos[3];
    points[0] = dot - lightPos[0] * plane[0];
    points[4] = 0.0f - lightPos[0] * plane[1];
    points[8] = 0.0f - lightPos[0] * plane[2];
    points[12] = 0.0f - lightPos[0] * plane[3];

    points[1] = 0.0f - lightPos[1] * plane[0];
    points[5] = dot - lightPos[1] * plane[1];
    points[9] = 0.0f - lightPos[1] * plane[2];
    points[13] = 0.0f - lightPos[1] * plane[3];

    points[2] = 0.0f - lightPos[2] * plane[0];
    points[6] = 0.0f - lightPos[2] * plane[1];
    points[10] = dot - lightPos[2] * plane[2];
    points[14] = 0.0f - lightPos[2] * plane[3];

    points[3] = 0.0f - lightPos[3] * plane[0];
    points[7] = 0.0f - lightPos[3] * plane[1];
    points[11] = 0.0f - lightPos[3] * plane[2];
    points[15] = dot - lightPos[3] * plane[3];
}

void BulkLight::Render() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity();

    // 相机位置 (从斜上方观察)
    gluLookAt(0.0f, 3.0f, 8.0f,   // 眼睛位置 (提高Y，后移Z)
        0.0f, 0.0f, 0.0f,   // 注视球体中心
        0.0f, 1.0f, 0.0f);  // 上方向

    // 全局旋转
    glRotatef(m_Angle, 0.0f, 1.0f, 0.0f);

    DrawSkybox(80.0f);

    //// 设置光源位置 (在旋转后设置，保持在球体上方)
    //glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
    m_orbitalTime += m_orbitSpeed * 0.016f;
    static float lightPos[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    lightPos[1] = m_lightHeight;
    m_lightPosition[0] = m_orbitRadius * cos(m_orbitalTime);
    m_lightPosition[1] = m_orbitHeight;
    m_lightPosition[2] = m_orbitRadius * sin(m_orbitalTime);

    // 设置OpenGL光源
    float finalLightPos[] = { m_lightPosition[0], m_lightPosition[1], m_lightPosition[2], 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, lightPos);

    // 1. 首先渲染不透明物体 (墙壁、球体)
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE); // 允许写入深度缓冲

    //DrawGround(50.0f);
    //drawQuads();           // 四个面片 (不透明)
   

    glPushMatrix();
    float floorPlane[] = { 0.0f, 1.0f, 0.0f, 1.5f };
    float shadowMatrix[16];
    MakeShadowMap(shadowMatrix, finalLightPos, floorPlane);
    glDisable(GL_LIGHTING);       // 阴影不需要光照
    glDisable(GL_TEXTURE_2D);     // 阴影没有纹理
    glDisable(GL_TEXTURE_1D);     // 禁用刚才的球体纹理
    glDisable(GL_TEXTURE_GEN_S);  // 禁用纹理生成
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); //以此实现半透明
    glColor4f(0.0f, 0.0f, 0.0f, 1.0f); // 50%透明度的黑色
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(-1.0f, -1.0f); // 把阴影往镜头前拉一点

    // E. 应用投影矩阵并绘制物体
    glMultMatrixf(shadowMatrix);
    glPushMatrix();
    gluSphere(m_quadric, 1.0f, 32, 16);
    glPopMatrix();
    glDisable(GL_POLYGON_OFFSET_FILL);
    glEnable(GL_LIGHTING);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(0.0f, -0.3f, 0.0f);
    drawSphere();          // 球体 (不透明)
    glPopMatrix();

    // ------------------- 自动化光源动画块 -------------------

    // b. 使用三角函数计算光源在圆形轨道上的当前位置
    m_lightPosition[0] = m_orbitRadius * cos(m_orbitalTime);
    m_lightPosition[1] = m_orbitHeight; // 高度保持不变
    m_lightPosition[2] = m_orbitRadius * sin(m_orbitalTime);


    glPushMatrix(); // 保存当前矩阵

    // c. 将坐标系移动到光源的新位置
    glTranslatef(m_lightPosition[0], m_lightPosition[1], m_lightPosition[2]);

    // d. 自动计算旋转，使光锥 (-Y轴) 指向原点 (0,0,0)
    {
        // 我们光锥的初始方向是沿着局部坐标系的 -Y 轴
        float initialDir[] = { 0.0f, -1.0f, 0.0f };

        // 我们想要光锥指向的目标方向 (从光源位置指向世界原点)
        float targetDir[] = { -m_lightPosition[0], -m_lightPosition[1], -m_lightPosition[2] };

        // 归一化目标方向向量
        float len = sqrt(targetDir[0] * targetDir[0] + targetDir[1] * targetDir[1] + targetDir[2] * targetDir[2]);
        if (len > 0.001f) {
            targetDir[0] /= len;
            targetDir[1] /= len;
            targetDir[2] /= len;
        }

        // 使用向量叉乘计算旋转轴
        float rotAxis[] = {
            initialDir[1] * targetDir[2] - initialDir[2] * targetDir[1],
            initialDir[2] * targetDir[0] - initialDir[0] * targetDir[2],
            initialDir[0] * targetDir[1] - initialDir[1] * targetDir[0]
        };

        // 使用向量点乘计算旋转角度
        float dotProduct = initialDir[0] * targetDir[0] + initialDir[1] * targetDir[1] + initialDir[2] * targetDir[2];
        float rotAngleRad = acos(dotProduct);
        float rotAngleDeg = rotAngleRad * 180.0f / 3.14159265f;

        // 应用计算出的轴-角旋转
        if (fabs(rotAxis[0]) > 0.001 || fabs(rotAxis[1]) > 0.001 || fabs(rotAxis[2]) > 0.001) {
            glRotatef(rotAngleDeg, rotAxis[0], rotAxis[1], rotAxis[2]);
        }
    }

    // e. 之后的所有渲染都会在这个自动定位和定向的坐标系中进行
    float localLightPos[] = { 0.0f, 0.0f, 0.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, localLightPos);

    // 绘制光源指示球
    glDisable(GL_LIGHTING);
    glColor3f(1.0f, 1.0f, 0.0f);
    gluSphere(m_quadric, 0.2f, 16, 16);
    glEnable(GL_LIGHTING);

    // 绘制跟随光源的粒子系统
    UpdateDustParticles(0.016f);
    DrawDustParticles();

    glPopMatrix(); // 恢复矩阵
    // --------------------------- 动画块结束 ---------------------------

    glDepthMask(GL_TRUE);
}

GLuint BulkLight::LoadTexture(const char* filename, GLint wrapMode) {
    GLuint textureID = 0;
    int width, height, nrChannels;

    // 翻转Y轴，因为OpenGL纹理坐标原点在左下角，而图片通常在左上角
    stbi_set_flip_vertically_on_load(true);

    // 加载图片
    unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);

    if (data) {
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);

        // 判断图片格式 (jpg通常是RGB，png通常是RGBA)
        GLenum format = GL_RGB;
        if (nrChannels == 4) format = GL_RGBA;
        else if (nrChannels == 3) format = GL_RGB;

        // 上传纹理数据
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

        // 设置纹理参数
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);
        // 使用双线性过滤，防止马赛克
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // 释放内存
        stbi_image_free(data);
        printf("Texture loaded: %s\n", filename);
    }
    else {
        printf("Failed to load texture: %s\n", filename);
    }

    return textureID;
}
void BulkLight::InitSkyboxTexture() {
  
    m_skyboxTex = LoadTexture("QD.png", GL_CLAMP_TO_EDGE);

    if (m_skyboxTex == 0) {
        // 如果加载失败（比如没找到文件），这里可以加一个备用的纯色生成逻辑，或者直接崩溃
        printf("Error: skybox.jpg not found!\n");
    }
}

//void BulkLight::InitGroundTexture() {
//    m_groundTex = LoadTexture("DD.jpg", GL_REPEAT);
//}
void BulkLight::DrawSkybox(float size) {
    if (m_skyboxTex == 0) return; // 如果纹理没加载成功就不画

    glPushMatrix();
    // 确保天空盒以摄像机位置（或者世界原点）为中心
    // 这里我们简单地以原点为中心画一个大盒子

    glDisable(GL_LIGHTING);   // 天空不发光也不受光
    glDepthMask(GL_FALSE);    // 关闭深度写入，确保天空永远在最后面
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, m_skyboxTex);
    glColor3f(1.0f, 1.0f, 1.0f); // 纯白，保证显示图片原色

    float r = size / 2.0f;

    // 为了简单，我们只画一个巨大的立方体，也可以使用球面
    // 注意：纹理坐标要映射好，或者你找一张 360度全景图用 gluSphere 画

    glBegin(GL_QUADS);
    // 后墙
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-r, -r, -r);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(r, -r, -r);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(r, r, -r);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-r, r, -r);

    // 左墙
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-r, -r, r);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-r, -r, -r);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-r, r, -r);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-r, r, r);

    // 右墙
    glTexCoord2f(0.0f, 0.0f); glVertex3f(r, -r, -r);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(r, -r, r);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(r, r, r);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(r, r, -r);

    // 前墙（如果有必要，或者背面剔除）
    // 顶面...
    // 这里根据你的图片类型决定怎么贴，如果是全景图通常用球体画
    glEnd();

    glDepthMask(GL_TRUE);
    glEnable(GL_LIGHTING);
    glPopMatrix();
}

//void BulkLight::DrawGround(float size) {
//    if (m_groundTex == 0) return;
//
//    glEnable(GL_TEXTURE_2D);
//    glBindTexture(GL_TEXTURE_2D, m_groundTex);
//
//    // 设置材质反光，避免地面死白
//    float matDif[] = { 0.9f, 0.9f, 0.9f, 1.0f };
//    glMaterialfv(GL_FRONT, GL_DIFFUSE, matDif);
//
//    float y = -1.5f;
//    float r = size;
//    float tile = 10.0f; // 纹理重复次数：10次
//
//    glBegin(GL_QUADS);
//    glNormal3f(0.0f, 1.0f, 0.0f);
//    glTexCoord2f(0.0f, 0.0f);   glVertex3f(-r, y, -r);
//    glTexCoord2f(0.0f, tile);   glVertex3f(-r, y, r);
//    glTexCoord2f(tile, tile);   glVertex3f(r, y, r);
//    glTexCoord2f(tile, 0.0f);   glVertex3f(r, y, -r);
//    glEnd();
//
//    glDisable(GL_TEXTURE_2D);
//}