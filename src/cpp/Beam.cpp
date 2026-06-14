#include "Beam.h"
#include <iostream>
#include <iomanip>
#include <cmath>

using namespace std;

// --- 1. 读取单元数据 ---
bool CBeam::Read(ifstream& Input, CMaterial* MaterialSets, CNode* NodeList)
{
    unsigned int N[2], mset;
    // 按顺序读取：单元号，节点1，节点2，材料组号
    Input >> N[0] >> N[1] >> mset;

    // 绑定节点指针
    nodes_[0] = &NodeList[N[0] - 1];
    nodes_[1] = &NodeList[N[1] - 1];
    
    // 绑定材料指针
    ElementMaterial_ = (CMaterial*)( (CBeamMaterial*)(MaterialSets) + (mset - 1) );

    return true;
}

// --- 2. 输出单元数据 ---
void CBeam::Write(COutputter& output)
{
    *output.GetOutputFile() << setw(11) << nodes_[0]->NodeNumber
                            << setw(9) << nodes_[1]->NodeNumber
                            << setw(12) << ElementMaterial_->nset << endl;
}

// --- 3. 生成位置数组 (Location Matrix) ---
void CBeam::GenerateLocationMatrix()
{
    unsigned int i = 0;
    // 遍历 2 个节点
    for (unsigned int N = 0; N < NEN_ ; N++)
    {
        // 遍历每个节点的 6 个自由度
        for (unsigned int D = 0; D < 6; D++)
        {
            LocationMatrix_[i++] = nodes_[N]->bcode[D];
        }
    }
}

// --- 4. 核心：计算并组装单元刚度矩阵 ---
void CBeam::ElementStiffness(double* Matrix)
{   
    clear(Matrix, SizeOfStiffnessMatrix());

    // [安全防线 1]：强制在此处覆写 LocationMatrix_，防止基类非虚函数导致自由度映射被截断
    unsigned int loc_idx = 0;
    for (unsigned int N = 0; N < NEN_; N++) {
        for (unsigned int D = 0; D < 6; D++) {
            LocationMatrix_[loc_idx++] = nodes_[N]->bcode[D];
        }
    }

    // 获取梁的两个节点坐标
    double x1 = nodes_[0]->XYZ[0], y1 = nodes_[0]->XYZ[1], z1 = nodes_[0]->XYZ[2];
    double x2 = nodes_[1]->XYZ[0], y2 = nodes_[1]->XYZ[1], z2 = nodes_[1]->XYZ[2];

    double dx = x2 - x1;
    double dy = y2 - y1;
    double dz = z2 - z1;
    double L = sqrt(dx*dx + dy*dy + dz*dz);
    double L2 = L * L;
    double L3 = L2 * L;

    // [安全防线 2]：使用强制静态转换，避开 dynamic_cast 的潜在寻址错误
    CBeamMaterial* mat = (CBeamMaterial*)(ElementMaterial_);
    double E = mat->E;
    double G = mat->G;
    double A = mat->Area;
    double Iy = mat->Iy;
    double Iz = mat->Iz;
    double J = mat->J;

    // 初始化矩阵
    double k_loc[12][12] = {0.0};
    double T[12][12] = {0.0};
    double k_glob[12][12] = {0.0};

    // 填充局部刚度矩阵 k_loc
    double EA_L = E * A / L;
    double GJ_L = G * J / L;
    double a_z = 12 * E * Iz / L3, b_z = 6 * E * Iz / L2, c_z = 4 * E * Iz / L, d_z = 2 * E * Iz / L;
    double a_y = 12 * E * Iy / L3, b_y = 6 * E * Iy / L2, c_y = 4 * E * Iy / L, d_y = 2 * E * Iy / L;

    k_loc[0][0] = EA_L;  k_loc[0][6] = -EA_L;
    k_loc[6][0] = -EA_L; k_loc[6][6] = EA_L;
    k_loc[3][3] = GJ_L;  k_loc[3][9] = -GJ_L;
    k_loc[9][3] = -GJ_L; k_loc[9][9] = GJ_L;
    
    k_loc[1][1] = a_z;   k_loc[1][7] = -a_z;  k_loc[7][1] = -a_z;  k_loc[7][7] = a_z;
    k_loc[5][5] = c_z;   k_loc[5][11]= d_z;   k_loc[11][5]= d_z;   k_loc[11][11]= c_z;
    k_loc[1][5] = b_z;   k_loc[5][1] = b_z;   k_loc[1][11]= b_z;   k_loc[11][1]= b_z;
    k_loc[5][7] = -b_z;  k_loc[7][5] = -b_z;  k_loc[7][11]= -b_z;  k_loc[11][7]= -b_z;

    k_loc[2][2] = a_y;   k_loc[2][8] = -a_y;  k_loc[8][2] = -a_y;  k_loc[8][8] = a_y;
    k_loc[4][4] = c_y;   k_loc[4][10]= d_y;   k_loc[10][4]= d_y;   k_loc[10][10]= c_y;
    k_loc[2][4] = -b_y;  k_loc[4][2] = -b_y;  k_loc[2][10]= -b_y;  k_loc[10][2]= -b_y;
    k_loc[4][8] = b_y;   k_loc[8][4] = b_y;   k_loc[8][10]= b_y;   k_loc[10][8]= b_y;

    // 方向余弦及变换矩阵 T
    double l1 = dx/L, m1 = dy/L, n1 = dz/L;
    double l2, m2, n2, l3, m3, n3;
    if (abs(n1) > 0.9999) {
        l2 = 0.0; m2 = 1.0; n2 = 0.0; l3 = -n1; m3 = 0.0; n3 = 0.0;
    } else {
        double inv_len = 1.0 / sqrt(l1*l1 + m1*m1);
        l2 = -m1 * inv_len; m2 = l1 * inv_len; n2 = 0.0;
        l3 = m1*n2 - n1*m2; m3 = n1*l2 - l1*n2; n3 = l1*m2 - m1*l2;
    }

    for (int i = 0; i < 4; i++) {
        T[3*i][3*i]   = l1; T[3*i][3*i+1]   = m1; T[3*i][3*i+2]   = n1;
        T[3*i+1][3*i] = l2; T[3*i+1][3*i+1] = m2; T[3*i+1][3*i+2] = n2;
        T[3*i+2][3*i] = l3; T[3*i+2][3*i+1] = m3; T[3*i+2][3*i+2] = n3;
    }

    // 矩阵乘法 K_glob = T^T * k_loc * T
    double temp[12][12] = {0.0};
    for (int i = 0; i < 12; i++)
        for (int j = 0; j < 12; j++)
            for (int k = 0; k < 12; k++)
                temp[i][j] += k_loc[i][k] * T[k][j];

    for (int i = 0; i < 12; i++)
        for (int j = 0; j < 12; j++)
            for (int k = 0; k < 12; k++)
                k_glob[i][j] += T[k][i] * temp[k][j];

    // [核心诊断]：把内部状态打印到屏幕上，真相将无所遁形
    cout << "\n--- BEAM ELEMENT DEBUG ---" << endl;
    cout << "Material: E = " << E << ", Iy = " << Iy << ", L = " << L << endl;
    cout << "Calculated k_glob[8][8] (Node 2 Z): " << k_glob[8][8] << endl;
    cout << "LocationMatrix mapping: ";
    for(int i=0; i<12; i++) cout << LocationMatrix_[i] << " ";
    cout << "\n--------------------------\n" << endl;

    // ---------------- 第 4 步：按行优先存储全矩阵 ----------------
    int count = 0;
    for (int j = 0; j < 12; j++) {
        for (int i = j; i >=0 ; i--) {    // 必须是全矩阵 j=0 开始
            Matrix[count++] = k_glob[i][j];
        }
    }
}

// --- 5. 计算单元内力/应力 ---
void CBeam::ElementStress(double* stress, double* Displacement)
{
    // 1. 从全局位移向量中提取当前单元 12 个自由度的全局位移
    double a_glob[12] = {0.0};
    for (int i = 0; i < 12; i++)
    {
        unsigned int eq = LocationMatrix_[i];
        if (eq > 0)
        {
            a_glob[i] = Displacement[eq - 1]; // STAP++ 方程编号从 1 开始
        }
    }

    // 2. 计算单元几何与材料属性
    double x1 = nodes_[0]->XYZ[0], y1 = nodes_[0]->XYZ[1], z1 = nodes_[0]->XYZ[2];
    double x2 = nodes_[1]->XYZ[0], y2 = nodes_[1]->XYZ[1], z2 = nodes_[1]->XYZ[2];

    double dx = x2 - x1;
    double dy = y2 - y1;
    double dz = z2 - z1;
    double L = sqrt(dx*dx + dy*dy + dz*dz);
    double L2 = L * L;
    double L3 = L2 * L;

    CBeamMaterial* mat = dynamic_cast<CBeamMaterial*>(ElementMaterial_);
    double E = mat->E;
    double G = mat->G;
    double A = mat->Area;
    double Iy = mat->Iy;
    double Iz = mat->Iz;
    double J = mat->J;

    // 3. 构造局部刚度矩阵 k_loc
    double k_loc[12][12] = {0.0};
    double EA_L = E * A / L;
    double GJ_L = G * J / L;
    double a_z = 12 * E * Iz / L3, b_z = 6 * E * Iz / L2, c_z = 4 * E * Iz / L, d_z = 2 * E * Iz / L;
    double a_y = 12 * E * Iy / L3, b_y = 6 * E * Iy / L2, c_y = 4 * E * Iy / L, d_y = 2 * E * Iy / L;

    k_loc[0][0] = EA_L;  k_loc[0][6] = -EA_L;
    k_loc[6][0] = -EA_L; k_loc[6][6] = EA_L;
    k_loc[3][3] = GJ_L;  k_loc[3][9] = -GJ_L;
    k_loc[9][3] = -GJ_L; k_loc[9][9] = GJ_L;
    
    k_loc[1][1] = a_z;   k_loc[1][7] = -a_z;  k_loc[7][1] = -a_z;  k_loc[7][7] = a_z;
    k_loc[5][5] = c_z;   k_loc[5][11]= d_z;   k_loc[11][5]= d_z;   k_loc[11][11]= c_z;
    k_loc[1][5] = b_z;   k_loc[5][1] = b_z;   k_loc[1][11]= b_z;   k_loc[11][1]= b_z;
    k_loc[5][7] = -b_z;  k_loc[7][5] = -b_z;  k_loc[7][11]= -b_z;  k_loc[11][7]= -b_z;

    k_loc[2][2] = a_y;   k_loc[2][8] = -a_y;  k_loc[8][2] = -a_y;  k_loc[8][8] = a_y;
    k_loc[4][4] = c_y;   k_loc[4][10]= d_y;   k_loc[10][4]= d_y;   k_loc[10][10]= c_y;
    k_loc[2][4] = -b_y;  k_loc[4][2] = -b_y;  k_loc[2][10]= -b_y;  k_loc[10][2]= -b_y;
    k_loc[4][8] = b_y;   k_loc[8][4] = b_y;   k_loc[8][10]= b_y;   k_loc[10][8]= b_y;

    // 4. 构造变换矩阵 T
    double T[12][12] = {0.0};
    double l1 = dx/L, m1 = dy/L, n1 = dz/L;
    double l2, m2, n2, l3, m3, n3;
    if (abs(n1) > 0.9999) {
        l2 = 0.0; m2 = 1.0; n2 = 0.0; l3 = -n1; m3 = 0.0; n3 = 0.0;
    } else {
        double inv_len = 1.0 / sqrt(l1*l1 + m1*m1);
        l2 = -m1 * inv_len; m2 = l1 * inv_len; n2 = 0.0;
        l3 = m1*n2 - n1*m2; m3 = n1*l2 - l1*n2; n3 = l1*m2 - m1*l2;
    }

    for (int i = 0; i < 4; i++) {
        T[3*i][3*i]   = l1; T[3*i][3*i+1]   = m1; T[3*i][3*i+2]   = n1;
        T[3*i+1][3*i] = l2; T[3*i+1][3*i+1] = m2; T[3*i+1][3*i+2] = n2;
        T[3*i+2][3*i] = l3; T[3*i+2][3*i+1] = m3; T[3*i+2][3*i+2] = n3;
    }

    // 5. 全局位移转局部位移: a_loc = T * a_glob
    double a_loc[12] = {0.0};
    for (int i = 0; i < 12; i++)
    {
        for (int j = 0; j < 12; j++)
        {
            a_loc[i] += T[i][j] * a_glob[j];
        }
    }

    // 6. 计算局部坐标系下的单元节点内力: q_loc = k_loc * a_loc
    double q_loc[12] = {0.0};
    for (int i = 0; i < 12; i++)
    {
        for (int j = 0; j < 12; j++)
        {
            q_loc[i] += k_loc[i][j] * a_loc[j];
        }
    }

    // 7. 将 12 个局部内力分量存入 stress 数组传出
    for (int i = 0; i < 12; i++)
    {
        stress[i] = q_loc[i];
    }
}