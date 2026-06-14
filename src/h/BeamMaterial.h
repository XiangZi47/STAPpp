#pragma once
#include "Material.h"

// 梁单元材料类，继承自基类 CMaterial
class CBeamMaterial : public CMaterial
{
public:
    double Area; // 截面积 A
    double G;    // 剪切模量 G
    double Iy;   // 绕 y 轴惯性矩
    double Iz;   // 绕 z 轴惯性矩
    double J;    // 扭转常数 J

    // 重写虚函数
    virtual bool Read(ifstream& Input);
    virtual void Write(COutputter& output);
};