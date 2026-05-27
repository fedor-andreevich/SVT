// =============================================================================
//  Решение двумерной краевой задачи Дирихле для уравнения Пуассона
//
//      -Δu = f,   x ∈ Ω = (0,1)^2
//       u  = g,   x ∈ ∂Ω
//
//  методом конечных разностей на пятиточечном шаблоне.
//
//  Линейная система Au = b собирается вручную (разреженная матрица INMOST)
//  и решается линейным решателем INMOST (BiCGStab(L) + ILU2 — inner_ilu2),
//  что соответствует схеме "BiCGStab + ILU" из презентации.
//
//  Программа тестируется на точном решении
//      u(x,y) = sin(pi x) sin(pi y),   f = 2 pi^2 sin(pi x) sin(pi y),  g = 0,
//  и для каждого N печатает ошибки в C-норме и дискретной L2-норме,
//  а также время сборки матрицы и время итераций решателя.
// =============================================================================

#include "inmost.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <vector>
#include <string>
#include <fstream>

using namespace INMOST;

static const double PI = 3.14159265358979323846;

// ----- Тестовая задача (manufactured solution) -------------------------------
// Точное решение
static inline double u_exact(double x, double y)
{
    return std::sin(PI * x) * std::sin(PI * y);
}

// Правая часть f = -Δu
static inline double rhs_f(double x, double y)
{
    return 2.0 * PI * PI * std::sin(PI * x) * std::sin(PI * y);
}

// Граничное условие g = u|∂Ω
static inline double bc_g(double x, double y)
{
    return u_exact(x, y);
}

// -----------------------------------------------------------------------------
//  Решение задачи на сетке N x N (шаг h = 1/N).
//  Возвращает через ссылки ошибки и времена.
// -----------------------------------------------------------------------------
struct Result
{
    int    N;
    int    n_unknowns;
    double h;
    double errC;        // ошибка в C-норме (максимум модуля)
    double errL2;       // ошибка в дискретной L2-норме
    double t_assemble;  // время сборки матрицы и правой части
    double t_solve;     // время работы решателя (итерации)
    int    iters;       // число итераций
    bool   ok;          // решатель сошёлся
};

Result solve_on_grid(int N, const std::string &solverName, bool verbose)
{
    Result res;
    res.N = N;
    res.h = 1.0 / static_cast<double>(N);
    const double h  = res.h;
    const double h2 = h * h;

    // Неизвестные вводятся только во внутренних узлах i,j = 1..N-1.
    const int m = N - 1;            // число внутренних узлов вдоль оси
    const int n = m * m;            // общее число неизвестных
    res.n_unknowns = n;

    // Сквозная нумерация внутреннего узла (i,j): i,j = 1..N-1
    auto idx = [m](int i, int j) -> int { return (j - 1) * m + (i - 1); };

    // --- Сборка матрицы и правой части --------------------------------------
    Sparse::Matrix A("A");
    Sparse::Vector b("b");
    Sparse::Vector x("x");

    A.SetInterval(0, n);
    b.SetInterval(0, n);
    x.SetInterval(0, n);

    double t0 = Timer();

    for (int j = 1; j <= N - 1; ++j)
    {
        for (int i = 1; i <= N - 1; ++i)
        {
            const int    k  = idx(i, j);
            const double xi = i * h;
            const double yj = j * h;

            // Диагональ пятиточечного шаблона: 4/h^2
            A[k][k] = 4.0 / h2;

            // Правая часть: f(x_i, y_j)
            double rhs = rhs_f(xi, yj);

            // Сосед слева (i-1, j)
            if (i - 1 >= 1) A[k][idx(i - 1, j)] = -1.0 / h2;
            else            rhs += bc_g(0.0, yj) / h2;      // граничный узел

            // Сосед справа (i+1, j)
            if (i + 1 <= N - 1) A[k][idx(i + 1, j)] = -1.0 / h2;
            else                rhs += bc_g(1.0, yj) / h2;

            // Сосед снизу (i, j-1)
            if (j - 1 >= 1) A[k][idx(i, j - 1)] = -1.0 / h2;
            else            rhs += bc_g(xi, 0.0) / h2;

            // Сосед сверху (i, j+1)
            if (j + 1 <= N - 1) A[k][idx(i, j + 1)] = -1.0 / h2;
            else                rhs += bc_g(xi, 1.0) / h2;

            b[k] = rhs;
        }
    }

    res.t_assemble = Timer() - t0;

    // --- Решение линейной системы решателем INMOST --------------------------
    Solver solver(solverName, "poisson");
    // Запас по точности — относительный порог по невязке
    solver.SetParameterReal("relative_tolerance", 1.0e-12);
    solver.SetParameterReal("absolute_tolerance", 1.0e-14);
    solver.SetParameterEnum("maximum_iterations", 100000);

    solver.SetMatrix(A);

    double t1 = Timer();
    bool ok = solver.Solve(b, x);
    res.t_solve = Timer() - t1;
    res.ok      = ok;
    res.iters   = solver.Iterations();

    if (!ok)
    {
        std::cout << "  [N=" << N << "] solver FAILED: "
                  << solver.ReturnReason() << std::endl;
    }

    // --- Подсчёт ошибок относительно точного решения ------------------------
    double errC  = 0.0;
    double errL2 = 0.0;
    for (int j = 1; j <= N - 1; ++j)
    {
        for (int i = 1; i <= N - 1; ++i)
        {
            const int    k  = idx(i, j);
            const double xi = i * h;
            const double yj = j * h;
            const double e  = std::fabs(x[k] - u_exact(xi, yj));
            if (e > errC) errC = e;
            errL2 += e * e;
        }
    }
    // Дискретный аналог L2-нормы: ||e||_{L2,h} = sqrt( h^2 * sum e_ij^2 )
    errL2 = std::sqrt(h2 * errL2);

    res.errC  = errC;
    res.errL2 = errL2;

    if (verbose)
    {
        std::cout << std::scientific << std::setprecision(4);
        std::cout << "  N = "      << std::setw(5) << N
                  << "  n = "      << std::setw(8) << n
                  << "  errC = "   << errC
                  << "  errL2 = "  << errL2
                  << "  iters = "  << std::setw(4) << res.iters
                  << "  t_asm = "  << res.t_assemble << "s"
                  << "  t_sol = "  << res.t_solve   << "s"
                  << std::endl;
    }

    return res;
}

int main(int argc, char **argv)
{
    Solver::Initialize(&argc, &argv, NULL);

    // inner_ilu2 = BiCGStab(L) + ILU2 — то, что в презентации (BiCGStab + ILU)
    std::string solverName = "inner_ilu2";
    if (!Solver::isSolverAvailable(solverName))
    {
        std::cout << "Solver " << solverName << " is not available!" << std::endl;
        Solver::Finalize();
        return 1;
    }

    // Набор сеток для исследования сходимости.
    std::vector<int> Ns = {8, 16, 32, 64, 128, 256};
    // Возможность задать сетки из командной строки: ./Poisson_solver 8 16 32 ...
    if (argc > 1)
    {
        Ns.clear();
        for (int a = 1; a < argc; ++a) Ns.push_back(std::atoi(argv[a]));
    }

    std::cout << "================================================================\n";
    std::cout << " 2D Poisson, finite differences, INMOST solver = " << solverName << "\n";
    std::cout << " exact: u = sin(pi x) sin(pi y),  f = 2 pi^2 u\n";
    std::cout << "================================================================\n";

    std::vector<Result> results;
    for (int N : Ns)
        results.push_back(solve_on_grid(N, solverName, true));

    // --- Запись результатов в файл для последующего построения графиков ------
    std::ofstream out("convergence.csv");
    out << "N,n,h,errC,errL2,t_assemble,t_solve,iters\n";
    out << std::scientific << std::setprecision(10);
    for (const Result &r : results)
    {
        out << r.N << "," << r.n_unknowns << "," << r.h << ","
            << r.errC << "," << r.errL2 << ","
            << r.t_assemble << "," << r.t_solve << "," << r.iters << "\n";
    }
    out.close();

    // --- Оценка порядка сходимости ------------------------------------------
    std::cout << "\nObserved convergence orders (errC, errL2):\n";
    std::cout << std::fixed << std::setprecision(3);
    for (size_t i = 1; i < results.size(); ++i)
    {
        double rh   = std::log(results[i - 1].h / results[i].h);
        double pC   = std::log(results[i - 1].errC  / results[i].errC)  / rh;
        double pL2  = std::log(results[i - 1].errL2 / results[i].errL2) / rh;
        std::cout << "  N " << std::setw(5) << results[i - 1].N
                  << " -> " << std::setw(5) << results[i].N
                  << " :  p_C = "  << pC
                  << "   p_L2 = " << pL2 << "\n";
    }

    std::cout << "\nResults written to convergence.csv\n";

    Solver::Finalize();
    return 0;
}
