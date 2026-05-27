#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Построение графиков по результатам Poisson_solver (файл convergence.csv):

  1) Ошибки в C- и L2-нормах в зависимости от шага сетки h
     (оба на одном графике, обе оси логарифмические) -> convergence.png
  2) Время сборки решения и время итераций в зависимости от размера системы n
     -> timings.png
"""

import csv
import sys
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt


def read_csv(path):
    N, n, h, errC, errL2, t_asm, t_sol, iters = ([] for _ in range(8))
    with open(path, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            N.append(int(row["N"]))
            n.append(int(row["n"]))
            h.append(float(row["h"]))
            errC.append(float(row["errC"]))
            errL2.append(float(row["errL2"]))
            t_asm.append(float(row["t_assemble"]))
            t_sol.append(float(row["t_solve"]))
            iters.append(int(row["iters"]))
    return (np.array(N), np.array(n), np.array(h), np.array(errC),
            np.array(errL2), np.array(t_asm), np.array(t_sol), np.array(iters))


def plot_convergence(h, errC, errL2, fname="convergence.png"):
    plt.figure(figsize=(7, 5))
    plt.loglog(h, errC, "o-", label=r"$\|e\|_C$ (C-норма)")
    plt.loglog(h, errL2, "s-", label=r"$\|e\|_{L_2,h}$ (дискретная $L_2$-норма)")

    # Опорная прямая второго порядка O(h^2) для сравнения наклона
    ref = errC[0] * (h / h[0]) ** 2
    plt.loglog(h, ref, "k--", alpha=0.6, label=r"$O(h^2)$")

    plt.xlabel(r"шаг сетки $h$")
    plt.ylabel(r"ошибка")
    plt.title("Сходимость метода конечных разностей")
    plt.grid(True, which="both", ls=":", alpha=0.6)
    plt.legend()
    plt.gca().invert_xaxis()  # h убывает слева направо
    plt.tight_layout()
    plt.savefig(fname, dpi=150)
    print("saved", fname)


def plot_timings(n, t_asm, t_sol, fname="timings.png"):
    plt.figure(figsize=(7, 5))
    plt.loglog(n, t_asm, "o-", label="время сборки матрицы")
    plt.loglog(n, t_sol, "s-", label="время итераций решателя")
    plt.xlabel(r"размер системы $n = (N-1)^2$")
    plt.ylabel(r"время, с")
    plt.title("Время построения решения и итераций")
    plt.grid(True, which="both", ls=":", alpha=0.6)
    plt.legend()
    plt.tight_layout()
    plt.savefig(fname, dpi=150)
    print("saved", fname)


def main():
    path = sys.argv[1] if len(sys.argv) > 1 else "convergence.csv"
    N, n, h, errC, errL2, t_asm, t_sol, iters = read_csv(path)
    plot_convergence(h, errC, errL2)
    plot_timings(n, t_asm, t_sol)


if __name__ == "__main__":
    main()
