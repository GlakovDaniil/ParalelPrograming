import subprocess
import random

sizes = [200, 400, 800, 1200, 1600, 2000]
cores_list = [1, 2, 4, 8]

with open("summary_mpi.txt", "w", encoding="utf-8") as summary:
    summary.write("N\tCores\tTime_ms\tStatus\n")

    for N in sizes:
        subprocess.run(["./gen", str(N)], check=True)

        with open("input.txt", "r") as f:
            data = f.read().split()

        A = [float(x) for x in data[1 : 1 + N * N]]
        B = [float(x) for x in data[1 + N * N : 1 + 2 * N * N]]

        # Проверяем 25 случайных ячеек матрицы (работает мгновенно без numpy)
        checks = []
        for _ in range(25):
            r = random.randint(0, N - 1)
            c = random.randint(0, N - 1)
            val = sum(A[r * N + k] * B[k * N + c] for k in range(N))
            checks.append((r, c, round(val, 2)))

        for P in cores_list:
            subprocess.run(["mpirun", "-r", "ssh", "-np", str(P), "./mul_mpi"], check=True)

            with open("matrix_results.txt", "r", encoding="utf-8") as res_f:
                lines = res_f.readlines()
                time_ms = lines[1].split(":")[1].replace("мс", "").strip()
                mat_lines = [line.split() for line in lines[3:3 + N]]

            ok = all(abs(float(mat_lines[r][c]) - val) <= 0.05 for r, c, val in checks)
            status_text = "УСПЕХ" if ok else "НЕУДАЧА"

            with open("matrix_results.txt", "a", encoding="utf-8") as out:
                out.write("\n" + status_text + "\n")

            line = f"{N}\t{P}\t{time_ms}\t{status_text}"
            print(line, flush=True)
            summary.write(line + "\n")
            summary.flush()

print("отработалоаооаоа")
