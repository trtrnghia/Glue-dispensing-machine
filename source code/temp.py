import matplotlib.pyplot as plt
import numpy as np

# 1. Định nghĩa 3 giá trị mẫu tại x - 1, x, x + 1 (giả sử x = 0)
# Giả sử tại đỉnh S(0) = 5, hai bên là S(-1) = 2, S(1) = 4
S_prev = 2.0  # S(x - 1)
S_curr = 5.0  # S(x)
S_next = 4.0  # S(x + 1)

# 2. Tính độ lệch delta_x theo công thức
denominator = 2.0 * (S_prev - 2.0 * S_curr + S_next)
delta_x = (S_prev - S_next) / denominator

# 3. Tìm phương trình parabol y = a*t^2 + b*t + c với t quanh x=0
a = (S_prev - 2 * S_curr + S_next) / 2.0
b = (S_next - S_prev) / 2.0
c = S_curr

t = np.linspace(-1.5, 1.5, 200)
y = a * t**2 + b * t + c

# 4. Vẽ đồ thị
plt.figure(figsize=(8, 5))
plt.plot(t, y, label="Parabol nội suy", color="royalblue", lw=2)
plt.scatter(
    [-1, 0, 1],
    [S_prev, S_curr, S_next],
    color="red",
    s=70,
    zorder=5,
    label="Các điểm mẫu S",
)
plt.axvline(
    delta_x,
    color="green",
    linestyle="--",
    label=f"Đỉnh ước lượng: Δx = {delta_x:.3f}",
)
plt.scatter(
    [delta_x], [a * delta_x**2 + b * delta_x + c], color="green", s=90, zorder=6
)

plt.title("Nội suy đỉnh Parabol (Sub-pixel Peak Interpolation)")
plt.xlabel("Vị trí tương đối (t)")
plt.ylabel("Biên độ tín hiệu S")
plt.grid(True, linestyle=":", alpha=0.6)
plt.legend()
plt.show()