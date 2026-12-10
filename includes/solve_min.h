#pragma once

#include <deque>
#include <functional>
#include <utility>
#include <random>
#include <stdexcept>

struct Pair {
    double x;
    double y;
};

using Func1D = std::function<double(double)>;
using Func2D = std::function<double(double, double)>;
using Func2D2 = std::function<Pair(double, double)>;




class MinSolver
{
protected:
    double x1_, x2_, y1_, y2_;
    int stop_cond_;
    Func2D f_;
    std::deque<Pair> trajectory_;
    double eps_;

    int curr_step_cnt{};
public:
    MinSolver(double x_start, double y_start, double x1, double x2, double y1, double y2, int stop_cond, Func2D f, double eps = 1e-4) :
        x1_(x1), x2_(x2), y1_(y1), y2_(y2), stop_cond_(stop_cond), f_(std::move(f)), eps_(eps) {
        trajectory_.push_back(Pair{x_start, y_start});
    }
    virtual ~MinSolver() = default;

    virtual void solve() = 0;

    int finished() {
        if (stop_cond_ > 0) {
            return curr_step_cnt >= stop_cond_;
        }
        if (trajectory_.size() > 1) {
            Pair last  = trajectory_.back(); // последний
            Pair prev  = trajectory_[trajectory_.size() - 2]; // предпоследний
            if (abs(f_(last.x, last.y) - f_(prev.x, prev.y)) < eps_) {
                return 1;
            }
        }
        return 0;
    }

    Pair get_opt() {
        return trajectory_.back();
    }

    int get_step_cnt() {
        return curr_step_cnt;
    }
};


class RandomSolver : public MinSolver
{
    std::mt19937 &rng_;
    std::uniform_real_distribution<double> dist_x_;
    std::uniform_real_distribution<double> dist_y_;
public:
    RandomSolver(double x, double y, double x1, double x2, double y1, double y2, int stop_cond, Func2D f, std::mt19937 &rng, double eps = 1e-4) :
        MinSolver(x, y, x1, x2, y1, y2, stop_cond, std::move(f), eps), rng_(rng), dist_x_(x1, x2), dist_y_(y1, y2) {
    }
    ~RandomSolver() override = default;

    void solve() override {
        Pair last_point = trajectory_.back();
        double last_mean = f_(last_point.x, last_point.y);
        while (finished() == 0) {
            ++curr_step_cnt;
            Pair curr_point{dist_x_(rng_), dist_y_(rng_)};
            double curr_mean = f_(curr_point.x, curr_point.y);
            if (curr_mean < last_mean) {
                last_mean = curr_mean;
                last_point = curr_point;
                trajectory_.push_back(last_point);
            }
        }
    }
};



double min_solve_dih(double a, double b, const Func1D& f, double eps = 1e-4) {
    if (a >= b) {
        throw std::invalid_argument("a must be < b");
    }
    double l = a;
    double r = b;

    const double h = 1e-6;
    int iter = 0;
    const int max_iter = 10000; // Защита от бесконечного цикла при слишком маленьком eps

    while ((r - l) > eps && iter < max_iter) {
        double m = (l + r) / 2.0;
        double df_m = (f(m + h) - f(m - h)) / (2.0 * h); // f'(m) через центральную разность
        if (df_m < 0.0) {
            l = m; // минимум правее
        } else {
            r = m; // минимум левее
        }
        ++iter;
    }
    return (l + r) / 2.0;
}


static double dot(const Pair& a, const Pair& b) {
    return a.x * b.x + a.y * b.y;
}

static double norm_sq(const Pair& a) {
    return dot(a, a);
}

static double max_abs(const Pair& a) {
    if (abs(a.x) > abs(a.y)) {
        return abs(a.x);
    }
    return abs(a.y);
}


class PolakRibiere : public MinSolver
{
    Func2D2 df_;
public:
    PolakRibiere(double x, double y, double x1, double x2, double y1, double y2, int stop_cond, Func2D f, Func2D2 df, double eps = 1e-4) :
            MinSolver(x, y, x1, x2, y1, y2, stop_cond, std::move(f), eps), df_(std::move(df)) {
    }
    ~PolakRibiere() override = default;

    void solve() override {
        Pair x_n = trajectory_.back(); // изначально n = 0 - заданное начальное значение
        Pair grad_n = df_(x_n.x, x_n.y);
        Pair p_n{-grad_n.x, -grad_n.y};

        while (!finished()) {
            // g(alpha) = f(x_n + alpha * p_n)
            auto g = [&](double alpha) {
                return f_(x_n.x + alpha * p_n.x, x_n.y + alpha * p_n.y);
            };
            double b = 100;
            if (abs(p_n.x) > 1e-12) {
                if (p_n.x > 0) {
                    b = (x2_ - x_n.x) / p_n.x;
                } else {
                    b = (x1_ - x_n.x) / p_n.x;
                }
            }
            if (abs(p_n.y) > 1e-12) {
                if (p_n.y > 0) {
                    b = std::min( (y2_ - x_n.y) / p_n.y, b );
                } else {
                    b = std::min( (y1_ - x_n.y) / p_n.y, b );
                }
            }
            if (b <= 1e-12) {
                break;
            }
            double alpha = min_solve_dih(0.0, b, g, eps_);
            Pair x_next{x_n.x + alpha * p_n.x, x_n.y + alpha * p_n.y};
            trajectory_.push_back(x_next);
            ++curr_step_cnt;

            // 3. Вычисляем новый градиент
            Pair grad_next = df_(x_next.x, x_next.y);
            // beta = (grad_next^T * (grad_next - grad_n)) / (grad_n^T * grad_n)
            Pair diff_grad{grad_next.x - grad_n.x, grad_next.y - grad_n.y};
            double numerator = dot(grad_next, diff_grad);
            double denominator = norm_sq(grad_n);
            double beta = 0.0;
            if (denominator > 1e-12) {
                beta = numerator / denominator;
            }

            // если beta < 0, сбрасываем направление
            if (beta < 0) {
                beta = 0;
            }
            Pair p_next{
                    -grad_next.x + beta * p_n.x,
                    -grad_next.y + beta * p_n.y
            };

            x_n = x_next;
            grad_n = grad_next;
            p_n = p_next;
        }
    }
};