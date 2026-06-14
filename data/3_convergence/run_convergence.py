import os
import subprocess

try:
    import numpy as np
    import matplotlib.pyplot as plt
except ImportError:
    print("正在安装必要的绘图库...")
    subprocess.run(["pip", "install", "numpy", "matplotlib"])
    import numpy as np
    import matplotlib.pyplot as plt

# 悬臂梁均布载荷测试参数
L = 2.0
E = 2.0e11
Iz = 2.0e-5
A = 0.01; G = 7.9e10; Iy = 1.0e-5; J = 3.0e-5
q = 10000.0 # N/m, 均布载荷

# 理论最大挠度 (均布载荷悬臂梁)
exact_disp = (q * L**4) / (8 * E * Iz) 

elements_list = [1, 2, 4, 8, 16]
errors = []
displacements = []

data_dir = "../data"

for N_ele in elements_list:
    N_nodes = N_ele + 1
    le = L / N_ele
    dat_file = f"{data_dir}/conv_{N_ele}.dat"
    out_file = f"{data_dir}/conv_{N_ele}.out"
    
    # 1. 自动生成 dat 文件
    with open(dat_file, "w") as f:
        f.write(f"Convergence Test - Uniform Load - {N_ele} Elements\n")
        f.write(f"{N_nodes}    1    1    1\n")
        for i in range(1, N_nodes + 1):
            x = (i - 1) * le
            bc = "1    1    1    1    1    1" if i == 1 else "0    0    0    0    0    0"
            f.write(f"{i}    {bc}       {x:.5f}       0.0       0.0\n")
            
        f.write("1\n") # 1 load case
        f.write(f"{N_nodes - 1}\n") # concentrated loads count
        for i in range(2, N_nodes + 1):
            fy = q * le / 2.0 if i == N_nodes else q * le
            f.write(f"{i}    2    {fy:.1f}\n")
            
        f.write(f"2    {N_ele}    1\n")
        f.write(f"1   {E}   {A}   {G}   {Iy}   {Iz}   {J}\n")
        for i in range(1, N_ele + 1):
            f.write(f"{i}    {i}    {i+1}    1\n")
            
    # 2. 自动运行 STAPpp
    print(f"正在计算 {N_ele} 个单元的网格...")
    with open(out_file, "w") as fout:
        subprocess.run(["./STAPpp.exe", dat_file], stdout=fout, stderr=subprocess.STDOUT)
        
    # 3. 自动解析位移结果
    disp_y = 0.0
    with open(out_file, "r") as f:
        for line in f.readlines():
            parts = line.split()
            if len(parts) == 7 and parts[0] == str(N_nodes):
                try: disp_y = float(parts[2])
                except: pass
                
    displacements.append(disp_y)
    error = abs((disp_y - exact_disp) / exact_disp)
    errors.append(error)
    print(f"-> 节点位移: {disp_y:.6e} m | 理论值: {exact_disp:.6e} m | 误差: {error*100:.2f}%\n")

# 4. 自动画收敛曲线图
plt.figure(figsize=(8, 6))
plt.loglog(elements_list, errors, 'o-', linewidth=2, markersize=8, label='STAPpp 3D Beam Error')

h = np.array(elements_list)
plt.loglog(h, errors[0] * (h[0]/h)**2, 'r--', label='Theoretical O(h^2) Convergence')

plt.xlabel('Number of Elements (Log Scale)')
plt.ylabel('Relative Error (Log Scale)')
plt.title('Convergence Rate Analysis of 3D Beam Element under Uniform Load')
plt.grid(True, which="both", ls="--")
plt.legend()
plt.savefig("convergence_plot.png", dpi=300)
print("\n>>> 大功告成！收敛曲线图已保存为 current_folder/convergence_plot.png <<<")