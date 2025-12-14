#pragma once

#if !defined(AFX_OPENGL_H__17B7289C_7956_41C5_89B9_621E3C435389__INCLUDED_)
#define AFX_OPENGL_H__17B7289C_7956_41C5_89B9_621E3C435389__INCLUDED_

#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

class BulkLight
{
public:
    BulkLight();
    virtual ~BulkLight();

    struct DustParticle {
        float x, y, z;      // 位置
        float vx, vy, vz;   // 速度
        float ax, ay, az;   // 加速度
        float r, g, b, a;   // 颜色和透明度
        float size;         // 粒子大小
        float lifetime;     // 当前生命时间
        float maxLife;      // 最大生命时间
        bool active;        // 是否激活
    };

public:
    void Keyboardcontrol();
    void init(int Width, int Height);
    void Render();
    void CleanUp();
    void drawQuads();
    void drawSphere();
    void drawVolumetricLight();

    // 旋转角度
    float m_Angle;
    float m_bRedX, m_bRedY;
    float m_bGreenX, m_bGreenY;
    float m_bBlueX, m_bBlueY;
    float m_bYellowX, m_bYellowY;
    float m_bCyanX, m_bCyanY;
    float m_bMagentaX, m_bMagentaY;
    float m_bWhiteX, m_bWhiteY;

    void InitDustParticles(int numParticles);
    void ResetDustParticle(int index);
    void UpdateDustParticles(float deltaTime);
    void DrawDustParticles();
    void DrawLightCone();
    void InitTexture();
    void InitParticleTexture();//程序化纹理生成
    void MakeShadowMap(float points[16], float lightPos[4], float plane[4]);

    // 体积光参数
    float m_lightHeight;
    int m_lightSamples;
    float m_lightDecay;
    float m_lightExposure;

    // GLU二次曲面对象 (关键修复!)
    GLUquadricObj* m_quadric;


protected:
    GLuint m_skyboxTex;
    GLuint m_groundTex;

    // 通用加载函数：filename是文件名，wrapMode决定是平铺(GL_REPEAT)还是拉伸(GL_CLAMP)
    GLuint LoadTexture(const char* filename, GLint wrapMode);

    void InitSkyboxTexture();
    void InitGroundTexture();
    void DrawSkybox(float size);
    void DrawGround(float size);




private:
    DustParticle* m_dustParticles;
    GLuint m_colorRampTex; // <<< 新增：为颜色渐变纹理添加ID
    int m_numDustParticles;
    float m_particleTime;

    // 新增：光源的3D位置
    float m_lightPosition[3];
    // 新增：轨道动画参数
    float m_orbitalTime;    // 轨道动画的计时器
    float m_orbitRadius;    // 轨道的半径
    float m_orbitHeight;    // 轨道的高度
    float m_orbitSpeed;     // 轨道运行的速度

    GLuint m_particleTex;//存储烟雾粒子ID
};

#endif // !defined(AFX_OPENGL_H__17B7289C_7956_41C5_89B9_621E3C435389__INCLUDED_)