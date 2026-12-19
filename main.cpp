#include <iostream>
#include <cmath>
#include <random>
#include <functional>
#include <iomanip>
#include <array>
#include <string>

#include "includes/solve_min.h"

// ---------- Тестовые функции для размерности 2 ----------
double f2d_1(const Vec<2>& v) { return std::exp(v[0]) * std::sin(v[1]); }
Vec<2> df2d_1(const Vec<2>& v) {
    return { std::exp(v[0]) * std::sin(v[1]), std::exp(v[0]) * std::cos(v[1]) };
}

double f2d_2(const Vec<2>& v) { return std::abs(v[0] - v[1]); }
Vec<2> df2d_2(const Vec<2>& v) {
    if (v[0] > v[1]) return { 1.0, -1.0 };
    return { -1.0, 1.0 };
}

double f2d_3(const Vec<2>& v) {
    return (v[0]-0.5)*(v[0]-0.5) + (v[1]+0.5)*(v[1]+0.5);
}
Vec<2> df2d_3(const Vec<2>& v) {
    return { 2.0*(v[0]-0.5), 2.0*(v[1]+0.5) };
}

double f2d_4(const Vec<2>& v) { // Химмельблау
    double a = v[0]*v[0] + v[1] - 11.0;
    double b = v[0] + v[1]*v[1] - 7.0;
    return a*a + b*b;
}
Vec<2> df2d_4(const Vec<2>& v) {
    double a = v[0]*v[0] + v[1] - 11.0;
    double b = v[0] + v[1]*v[1] - 7.0;
    return { 4.0*v[0]*a + 2.0*b, 2.0*a + 4.0*v[1]*b };
}

// ---------- Тестовые функции для размерности 3 ----------
double f3d_1(const Vec<3>& v) { // сумма квадратов со сдвигом
    return (v[0]-1.0)*(v[0]-1.0)
           + (v[1]+2.0)*(v[1]+2.0)
           + (v[2]-0.5)*(v[2]-0.5);
}
Vec<3> df3d_1(const Vec<3>& v) {
    return { 2.0*(v[0]-1.0), 2.0*(v[1]+2.0), 2.0*(v[2]-0.5) };
}

double f3d_2(const Vec<3>& v) { // Розенброк в 3D (цепочка)
    double s = 0.0;
    for (std::size_t i = 0; i + 1 < 3; ++i) {
        double a = v[i+1] - v[i]*v[i];
        double b = 1.0 - v[i];
        s += 100.0*a*a + b*b;
    }
    return s;
}
Vec<3> df3d_2(const Vec<3>& v) {
    Vec<3> g{0.0, 0.0, 0.0};
    for (std::size_t i = 0; i + 1 < 3; ++i) {
        double a = v[i+1] - v[i]*v[i];
        double b = 1.0 - v[i];
        // d/d v[i]
        g[i]   += -400.0*v[i]*a - 2.0*b;
        // d/d v[i+1]
        g[i+1] +=  200.0*a;
    }
    return g;
}

double f3d_3(const Vec<3>& v) { // exp-тригонометрическая
    return std::exp(v[0]) * std::sin(v[1]) + std::cos(v[2]);
}
Vec<3> df3d_3(const Vec<3>& v) {
    return { std::exp(v[0])*std::sin(v[1]),
             std::exp(v[0])*std::cos(v[1]),
             -std::sin(v[2]) };
}

// ---------- Тестовые функции для размерности 4 ----------
double f4d_1(const Vec<4>& v) { // сумма квадратов со сдвигом
    return (v[0]-1.0)*(v[0]-1.0)
           + (v[1]-2.0)*(v[1]-2.0)
           + (v[2]+1.0)*(v[2]+1.0)
           + (v[3]-0.5)*(v[3]-0.5);
}
Vec<4> df4d_1(const Vec<4>& v) {
    return { 2.0*(v[0]-1.0), 2.0*(v[1]-2.0),
             2.0*(v[2]+1.0), 2.0*(v[3]-0.5) };
}

double f4d_2(const Vec<4>& v) { // Розенброк 4D
    double s = 0.0;
    for (std::size_t i = 0; i + 1 < 4; ++i) {
        double a = v[i+1] - v[i]*v[i];
        double b = 1.0 - v[i];
        s += 100.0*a*a + b*b;
    }
    return s;
}
Vec<4> df4d_2(const Vec<4>& v) {
    Vec<4> g{0.0, 0.0, 0.0, 0.0};
    for (std::size_t i = 0; i + 1 < 4; ++i) {
        double a = v[i+1] - v[i]*v[i];
        double b = 1.0 - v[i];
        g[i]   += -400.0*v[i]*a - 2.0*b;
        g[i+1] +=  200.0*a;
    }
    return g;
}

double f4d_3(const Vec<4>& v) { // exp-тригонометрическая
    return std::exp(v[0]) * std::sin(v[1])
           + std::cos(v[2]) * std::sin(v[3]);
}
Vec<4> df4d_3(const Vec<4>& v) {
    return { std::exp(v[0])*std::sin(v[1]),
             std::exp(v[0])*std::cos(v[1]),
             -std::sin(v[2])*std::sin(v[3]),
             std::cos(v[2])*std::cos(v[3]) };
}

// ---------- Вспомогательные функции ввода ----------
template <std::size_t D>
Vec<D> input_vector(const std::string& name) {
    Vec<D> v;
    std::cout << "Введите " << name << " (" << D << " чисел): ";
    for (std::size_t i = 0; i < D; ++i) std::cin >> v[i];
    return v;
}

template <std::size_t D>
void print_vec(const Vec<D>& v) {
    std::cout << "(";
    for (std::size_t i = 0; i < D; ++i) {
        if (i) std::cout << ", ";
        std::cout << v[i];
    }
    std::cout << ")";
}

// ---------- Обобщённая печать меню функций ----------
template <std::size_t D>
void print_functions() {
    std::cout << "Выберите функцию (размерность " << D << "):\n";
    if constexpr (D == 2) {
        std::cout << "1. f(x,y) = exp(x) * sin(y)          (минимум на границе)\n";
        std::cout << "2. f(x,y) = |x - y|                  (минимум на границе)\n";
        std::cout << "3. f(x,y) = (x-0.5)^2 + (y+0.5)^2    (минимум в 1 точке)\n";
        std::cout << "4. f(x,y) = Химмельблау              (4 минимума)\n";
    } else if constexpr (D == 3) {
        std::cout << "1. сумма (x_i - c_i)^2               (минимум в 1 точке)\n";
        std::cout << "2. Розенброк 3D                      (минимум в (1,1,1))\n";
        std::cout << "3. exp(x)*sin(y) + cos(z)            (на границе)\n";
    } else if constexpr (D == 4) {
        std::cout << "1. сумма (x_i - c_i)^2               (минимум в 1 точке)\n";
        std::cout << "2. Розенброк 4D                      (минимум в (1,1,1,1))\n";
        std::cout << "3. exp(x0)*sin(x1) + cos(x2)*sin(x3) (на границе)\n";
    }
}

// ---------- Основная логика для заданной размерности ----------
template <std::size_t D>
int run_for_dimension() {
    std::mt19937 rng{std::random_device{}()};

    print_functions<D>();
    int f_choice;
    std::cout << "Ваш выбор: ";
    std::cin >> f_choice;

    FuncD<D>  f;
    FuncDD<D> df;
    std::string f_name;

    if constexpr (D == 2) {
        switch (f_choice) {
            case 1: f = f2d_1; df = df2d_1; f_name = "exp(x)*sin(y)"; break;
            case 2: f = f2d_2; df = df2d_2; f_name = "|x-y|"; break;
            case 3: f = f2d_3; df = df2d_3; f_name = "(x-0.5)^2+(y+0.5)^2"; break;
            case 4: f = f2d_4; df = df2d_4; f_name = "Himmelblau"; break;
            default: std::cout << "Неверный выбор.\n"; return 1;
        }
    } else if constexpr (D == 3) {
        switch (f_choice) {
            case 1: f = f3d_1; df = df3d_1; f_name = "sum (x_i - c_i)^2"; break;
            case 2: f = f3d_2; df = df3d_2; f_name = "Rosenbrock 3D"; break;
            case 3: f = f3d_3; df = df3d_3; f_name = "exp(x)*sin(y)+cos(z)"; break;
            default: std::cout << "Неверный выбор.\n"; return 1;
        }
    } else if constexpr (D == 4) {
        switch (f_choice) {
            case 1: f = f4d_1; df = df4d_1; f_name = "sum (x_i - c_i)^2"; break;
            case 2: f = f4d_2; df = df4d_2; f_name = "Rosenbrock 4D"; break;
            case 3: f = f4d_3; df = df4d_3; f_name = "exp(x0)*sin(x1)+cos(x2)*sin(x3)"; break;
            default: std::cout << "Неверный выбор.\n"; return 1;
        }
    }

    // Границы
    std::cout << "Введите нижние границы lo:\n";
    Vec<D> lo = input_vector<D>("lo");
    std::cout << "Введите верхние границы hi:\n";
    Vec<D> hi = input_vector<D>("hi");
    for (std::size_t i = 0; i < D; ++i) {
        if (lo[i] >= hi[i]) {
            std::cout << "Ошибка: lo[" << i << "] < hi[" << i << "] обязательно.\n";
            return 1;
        }
    }

    // Критерий остановки
    std::cout << "\nВыберите критерий остановки:\n";
    std::cout << "1. По количеству итераций (stop_cond)\n";
    std::cout << "2. По точности (eps) [stop_cond = 0]\n";
    int stop_choice;
    std::cin >> stop_choice;

    int stop_cond = 0;
    double eps = 1e-4;
    if (stop_choice == 1) {
        std::cout << "Введите максимальное число итераций: ";
        std::cin >> stop_cond;
    } else {
        std::cout << "Введите точность eps: ";
        std::cin >> eps;
    }

    // Метод
    std::cout << "\nВыберите метод оптимизации:\n";
    std::cout << "1. Случайный поиск (RandomSolver)\n";
    std::cout << "2. Метод Полака-Рибьера (PolakRibiere)\n";
    int method_choice;
    std::cin >> method_choice;

    // Начальная точка
    std::cout << "\nВведите начальную точку start (" << D << " чисел): ";
    Vec<D> start = input_vector<D>("start");

    // Запуск
    std::cout << "\n--- Результаты ---\n";
    std::cout << std::fixed << std::setprecision(6);

    if (method_choice == 1) {
        RandomSolver<D> solver(start, lo, hi, stop_cond, f, rng, eps);
        solver.solve();
        Vec<D> opt = solver.get_opt();
        std::cout << "Метод: RandomSolver\n";
        std::cout << "Точка минимума: "; print_vec<D>(opt); std::cout << "\n";
        std::cout << "Значение функции: " << f(opt) << "\n";
        std::cout << "Итераций: " << solver.get_step_cnt() << "\n";
    } else if (method_choice == 2) {
        PolakRibiere<D> solver(start, lo, hi, stop_cond, f, df, eps);
        solver.solve();
        Vec<D> opt = solver.get_opt();
        std::cout << "Метод: PolakRibiere (PR+)\n";
        std::cout << "Точка минимума: "; print_vec<D>(opt); std::cout << "\n";
        std::cout << "Значение функции: " << f(opt) << "\n";
        std::cout << "Итераций: " << solver.get_step_cnt() << "\n";
    } else {
        std::cout << "Неверный выбор метода.\n";
        return 1;
    }

    return 0;
}

int main() {
    std::cout << "Выберите размерность задачи:\n";
    std::cout << "2 - двумерная\n";
    std::cout << "3 - трёхмерная\n";
    std::cout << "4 - четырёхмерная\n";
    int dim;
    std::cout << "Размерность: ";
    std::cin >> dim;

    switch (dim) {
        case 2: return run_for_dimension<2>();
        case 3: return run_for_dimension<3>();
        case 4: return run_for_dimension<4>();
        default:
            std::cout << "Поддерживаются только размерности 2, 3, 4.\n";
            return 1;
    }
}