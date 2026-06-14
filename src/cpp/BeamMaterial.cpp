#include "BeamMaterial.h"
#include <iostream>
#include <iomanip>

using namespace std;

// 从文件中读取材料和几何属性
bool CBeamMaterial::Read(ifstream& Input)
{
    // 按顺序读取：材料组号, 弹性模量E, 截面积A, 剪切模量G, Iy, Iz, J
    Input >> nset >> E >> Area >> G >> Iy >> Iz >> J;
    return true;
}

// 将材料属性输出到结果文件中
void CBeamMaterial::Write(COutputter& output)
{
    *output.GetOutputFile() << setw(5) << nset 
                            << setw(16) << E 
                            << setw(16) << Area 
                            << setw(16) << G 
                            << setw(16) << Iy 
                            << setw(16) << Iz 
                            << setw(16) << J << endl;
}