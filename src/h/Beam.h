#pragma once
#include "Element.h"
#include "BeamMaterial.h"

// 三维梁单元类，继承自单元抽象基类 CElement
class CBeam : public CElement
{
public:
    // 构造函数：声明节点数、自由度数，并【分配内存】
    CBeam() { 
        NEN_ = 2; 
        ND_ = 12; 
        nodes_ = new CNode*[NEN_];
        LocationMatrix_ = new unsigned int[ND_];
    }
    
    // 析构函数：释放内存，防止内存泄漏
    ~CBeam() {
        delete [] nodes_;
        delete [] LocationMatrix_;
    }

    // 核心虚函数重写 (继承自 CElement)
    virtual bool Read(ifstream& Input, CMaterial* MaterialSets, CNode* NodeList);
    virtual void Write(COutputter& output);
    virtual void GenerateLocationMatrix();
    virtual void ElementStiffness(double* Matrix);
    virtual void ElementStress(double* stress, double* Displacement);
};