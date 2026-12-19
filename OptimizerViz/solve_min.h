#pragma once

#include <array>
#include <deque>
#include <functional>
#include <utility>
#include <random>
#include <stdexcept>
#include <algorithm>
#include <cmath>

template <std::size_t D>
using Vec = std::array<double, D>;

template <std::size_t D>
using FuncD = std::function<double(const Vec<D>&)>;

template <std::size_t D>
using FuncDD = std::function<Vec<D>(const Vec<D>&)>;

// Вспомогательные операции для векторов произвольной размерности
template <std::size_t D>
double dot(const Vec<D>& a, const Vec<D>& b) {
    double s = 0.0;
    for (std::size_t i = 0; i < D; ++i) s += a[i] * b[i];
    return s;
}

template <std::size_t D>
double norm_sq(const Vec<D>& a) {
    return dot<D>(a, a);
}

template <std::size_t D>
double max_abs(const Vec<D>& a) {
    double m = 0.0;
    for (std::size_t i = 0; i < D; ++i) m = std::max(m, std::abs(a[i]));
    return m;
}


template <std::size_t D>
class MinSolver
{
protected:
    // Границы по каждой координате: lo_[i] <= x[i] <= hi_[i]
    Vec<D> lo_;
    Vec<D> hi_;
    int stop_cond_;
    FuncD<D> f_;
    std::deque<Vec<D>> trajectory_;
    double eps_;

    int curr_step_cnt{};
public:
    MinSolver(const Vec<D>& start,
              const Vec<D>& lo, const Vec<D>& hi,
              int stop_cond, FuncD<D> f, double eps = 1e-4)
            : lo_(lo), hi_(hi), stop_cond_(stop_cond), f_(std::move(f)), eps_(eps) {
        trajectory_.push_back(start);
    }
    virtual ~MinSolver() = default;

    virtual void solve() = 0;

    int finished() {
        if (stop_cond_ > 0) {
            return curr_step_cnt >= stop_cond_;
        }
        if (trajectory_.size() > 1) {
            const Vec<D>& last = trajectory_.back();
            const Vec<D>& prev = trajectory_[trajectory_.size() - 2];
            if (std::abs(f_(last) - f_(prev)) < eps_) {
                return 1;
            }
        }
        return 0;
    }

    Vec<D> get_opt() { return trajectory_.back(); }
    int get_step_cnt() { return curr_step_cnt; }
    const std::deque<Vec<D>>& get_trajectory() const { return trajectory_; }
};


template <std::size_t D>
class RandomSolver : public MinSolver<D>
{
    std::mt19937& rng_;
    std::array<std::uniform_real_distribution<double>, D> dist_;
public:
    RandomSolver(const Vec<D>& start,
                 const Vec<D>& lo, const Vec<D>& hi,
                 int stop_cond, FuncD<D> f,
                 std::mt19937& rng, double eps = 1e-4)
            : MinSolver<D>(start, lo, hi, stop_cond, std::move(f), eps), rng_(rng) {
        for (std::size_t i = 0; i < D; ++i)
            dist_[i] = std::uniform_real_distribution<double>(lo[i], hi[i]);
    }
    ~RandomSolver() override = default;

    void solve() override {
        Vec<D> last_point = this->trajectory_.back();
        double last_mean = this->f_(last_point);
        while (this->finished() == 0) {
            ++this->curr_step_cnt;
            Vec<D> curr_point;
            for (std::size_t i = 0; i < D; ++i) curr_point[i] = dist_[i](rng_);
            double curr_mean = this->f_(curr_point);
            if (curr_mean < last_mean) {
                last_mean = curr_mean;
                last_point = curr_point;
                this->trajectory_.push_back(last_point);
            }
        }
    }
};


// Одномерная минимизация методом дихотомии
inline double min_solve_dih(double a, double b, const std::function<double(double)>& f, double eps = 1e-4) {
    if (a >= b) throw std::invalid_argument("a must be < b");
    double l = a, r = b;
    const double h = 1e-6;
    int iter = 0;
    const int max_iter = 10000;
    while ((r - l) > eps && iter < max_iter) {
        double m = (l + r) / 2.0;
        double df_m = (f(m + h) - f(m - h)) / (2.0 * h);
        if (df_m < 0.0) l = m;
        else r = m;
        ++iter;
    }
    return (l + r) / 2.0;
}


template <std::size_t D>
class PolakRibiere : public MinSolver<D>
{
    FuncDD<D> df_;
public:
    PolakRibiere(const Vec<D>& start,
                 const Vec<D>& lo, const Vec<D>& hi,
                 int stop_cond, FuncD<D> f, FuncDD<D> df, double eps = 1e-4)
            : MinSolver<D>(start, lo, hi, stop_cond, std::move(f), eps),
              df_(std::move(df)) {}
    ~PolakRibiere() override = default;

    void solve() override {
        Vec<D> x_n = this->trajectory_.back();
        Vec<D> grad_n = df_(x_n);
        Vec<D> p_n;
        for (std::size_t i = 0; i < D; ++i) p_n[i] = -grad_n[i];

        while (!this->finished()) {
            for (std::size_t i = 0; i < D; ++i) {
                if (x_n[i] <= this->lo_[i] + this->eps_ && p_n[i] < 0) p_n[i] = 0;
                if (x_n[i] >= this->hi_[i] - this->eps_ && p_n[i] > 0) p_n[i] = 0;
            }
            double p_norm2 = 0;
            for (std::size_t i = 0; i < D; ++i) p_norm2 += p_n[i] * p_n[i];
            if (p_norm2 < this->eps_*this->eps_) break; // направление нулевое — выходим

            // g(alpha) = f(x_n + alpha * p_n)
            auto g = [&](double alpha) {
                Vec<D> x;
                for (std::size_t i = 0; i < D; ++i) x[i] = x_n[i] + alpha * p_n[i];
                return this->f_(x);
            };

            // Максимальный шаг до границы
            double b = 100.0;
            for (std::size_t i = 0; i < D; ++i) {
                if (std::abs(p_n[i]) > this->eps_*this->eps_) {
                    double bound;
                    if (p_n[i] > 0) bound = (this->hi_[i] - x_n[i]) / p_n[i];
                    else            bound = (this->lo_[i] - x_n[i]) / p_n[i];
                    b = std::min(b, bound);
                }
            }
            if (b <= this->eps_*this->eps_) break;

            double alpha = min_solve_dih(0.0, b, g, this->eps_);

            Vec<D> x_next;
            for (std::size_t i = 0; i < D; ++i) x_next[i] = x_n[i] + alpha * p_n[i];
            this->trajectory_.push_back(x_next);
            ++this->curr_step_cnt;

            Vec<D> grad_next = df_(x_next);

            // beta по Polak–Ribière
            Vec<D> diff_grad;
            for (std::size_t i = 0; i < D; ++i) diff_grad[i] = grad_next[i] - grad_n[i];
            double numerator = dot<D>(grad_next, diff_grad);
            double denominator = norm_sq<D>(grad_n);
            double beta = 0.0;
            if (denominator > this->eps_*this->eps_) beta = numerator / denominator;
            if (beta < 0) beta = 0;

            // Новое направление
            Vec<D> p_next;
            for (std::size_t i = 0; i < D; ++i) p_next[i] = -grad_next[i] + beta * p_n[i];

            x_n = x_next;
            grad_n = grad_next;
            p_n = p_next;
        }
    }
};
