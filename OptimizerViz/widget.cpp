#include "widget.h"
#include <QPainter>
#include <QPen>
#include <QBrush>
#include <QMessageBox>
#include <QImage>
#include <algorithm>
#include <cmath>
#include <random>
#include <functional>

// ================= Canvas =================
Canvas::Canvas(QWidget *parent) : QWidget(parent) {
    setMinimumSize(500, 500);
}

void Canvas::setTrajectory(const std::deque<Vec<4>>& traj) {
    trajectory_ = traj;
    update();
}

void Canvas::setFieldFunc(std::function<double(double,double)> f) {
    fieldFunc_ = std::move(f);
    update();
}

void Canvas::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), Qt::white);

    if (trajectory_.size() < 2) {
        p.drawText(rect(), Qt::AlignCenter, "Нет траектории для отображения");
        return;
    }

    // --- Границы по траектории ---
    double minX = trajectory_[0][0], maxX = trajectory_[0][0];
    double minY = trajectory_[0][1], maxY = trajectory_[0][1];
    for (const auto& pt : trajectory_) {
        minX = std::min(minX, pt[0]); maxX = std::max(maxX, pt[0]);
        minY = std::min(minY, pt[1]); maxY = std::max(maxY, pt[1]);
    }
    double mx = (maxX - minX) * 0.1 + 1e-6;
    double my = (maxY - minY) * 0.1 + 1e-6;
    minX -= mx; maxX += mx; minY -= my; maxY += my;

    auto toScreen = [&](double x, double y) -> QPointF {
        double sx = (x - minX) / (maxX - minX) * (width() - 40) + 20;
        double sy = height() - 20 - (y - minY) / (maxY - minY) * (height() - 40);
        return QPointF(sx, sy);
    };

    // --- Раскраска плота в 20 цветов по значению функции ---
    if (fieldFunc_) {
        const int NCOLORS = 20;
        const int step = 3; // шаг сетки в пикселях

        // 1. Находим min/max значения функции на области
        double fmin =  1e300, fmax = -1e300;
        for (int py = 0; py < height(); py += step) {
            for (int px = 0; px < width(); px += step) {
                double x = minX + (px - 20.0) / (width() - 40.0) * (maxX - minX);
                double y = minY + (height() - 20.0 - py) / (height() - 40.0) * (maxY - minY);
                double v = fieldFunc_(x, y);
                if (std::isfinite(v)) {
                    fmin = std::min(fmin, v);
                    fmax = std::max(fmax, v);
                }
            }
        }

        if (fmax - fmin > 1e-12) {
            // 2. Готовим 20 цветов (HSV: синий -> красный)
            QVector<QColor> palette(NCOLORS);
            for (int i = 0; i < NCOLORS; ++i) {
                double t = double(i) / (NCOLORS - 1);
                palette[i] = QColor::fromHsvF((1.0 - t) * 0.7, 0.85, 0.95);
            }

            // 3. Рисуем цветные квадратики step x step
            QImage img(width(), height(), QImage::Format_RGB32);
            img.fill(Qt::white);
            for (int py = 0; py < height(); py += step) {
                for (int px = 0; px < width(); px += step) {
                    double x = minX + (px - 20.0) / (width() - 40.0) * (maxX - minX);
                    double y = minY + (height() - 20.0 - py) / (height() - 40.0) * (maxY - minY);
                    double v = fieldFunc_(x, y);
                    int idx;
                    if (!std::isfinite(v)) {
                        idx = NCOLORS - 1;
                    } else {
                        double t = (v - fmin) / (fmax - fmin);
                        if (t < 0.0) t = 0.0;
                        if (t > 1.0) t = 1.0;
                        idx = int(t * (NCOLORS - 1) + 0.5);
                        if (idx < 0) idx = 0;
                        if (idx >= NCOLORS) idx = NCOLORS - 1;
                    }
                    QRgb rgb = palette[idx].rgb();
                    for (int dy = 0; dy < step && py + dy < height(); ++dy)
                        for (int dx = 0; dx < step && px + dx < width(); ++dx)
                            img.setPixel(px + dx, py + dy, rgb);
                }
            }
            p.drawImage(0, 0, img);
        }
    }

    // --- Рисуем траекторию поверх раскраски ---
    QPen linePen(Qt::black);
    linePen.setWidth(2);
    p.setPen(linePen);
    for (size_t i = 1; i < trajectory_.size(); ++i) {
        p.drawLine(toScreen(trajectory_[i-1][0], trajectory_[i-1][1]),
                   toScreen(trajectory_[i][0], trajectory_[i][1]));
    }

    p.setPen(Qt::NoPen);
    p.setBrush(Qt::white);
    for (const auto& pt : trajectory_) {
        p.drawEllipse(toScreen(pt[0], pt[1]), 3, 3);
    }

    QPointF s = toScreen(trajectory_.front()[0], trajectory_.front()[1]);
    QPointF e = toScreen(trajectory_.back()[0], trajectory_.back()[1]);
    p.setBrush(Qt::green);   p.drawEllipse(s, 5, 5);
    p.setBrush(Qt::darkRed); p.drawEllipse(e, 5, 5);
    p.setPen(Qt::black);
    p.drawText(s + QPointF(5,-5), "Start");
    p.drawText(e + QPointF(5,-5), "End");
}

// ================= Widget =================
Widget::Widget(QWidget *parent) : QWidget(parent) {
    setWindowTitle("Визуализация траектории оптимизации");
    resize(1100, 650);

    auto* left = new QWidget;
    auto* form = new QFormLayout;

    dimCombo_ = new QComboBox;
    dimCombo_->addItems({"2D", "3D", "4D"});
    connect(dimCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &Widget::onDimChanged);

    funcCombo_ = new QComboBox;
    connect(funcCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &Widget::onFuncChanged);

    loEdit_    = new QLineEdit("-5 -5 -5 -5");
    hiEdit_    = new QLineEdit(" 5  5  5  5");
    startEdit_ = new QLineEdit(" 3  3  0  0");

    methodCombo_ = new QComboBox;
    methodCombo_->addItems({"RandomSolver", "PolakRibiere"});

    stopCombo_ = new QComboBox;
    stopCombo_->addItems({"По числу итераций", "По точности (eps)"});
    connect(stopCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &Widget::onStopChanged);

    stopValueLabel_ = new QLabel("Макс. итераций:");
    stopValueEdit_  = new QLineEdit("10000");

    form->addRow("Размерность:", dimCombo_);
    form->addRow("Функция:", funcCombo_);
    form->addRow("lo (нижние границы):", loEdit_);
    form->addRow("hi (верхние границы):", hiEdit_);
    form->addRow("start (нач. точка):", startEdit_);
    form->addRow("Метод:", methodCombo_);
    form->addRow("Критерий остановки:", stopCombo_);
    form->addRow(stopValueLabel_, stopValueEdit_);

    runBtn_ = new QPushButton("Запустить");
    connect(runBtn_, &QPushButton::clicked, this, &Widget::onRun);

    logEdit_ = new QTextEdit;
    logEdit_->setReadOnly(true);
    logEdit_->setMaximumHeight(130);

    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->addLayout(form);
    leftLayout->addWidget(runBtn_);
    leftLayout->addWidget(logEdit_);
    leftLayout->addStretch();

    canvas_ = new Canvas;

    auto* mainLayout = new QHBoxLayout(this);
    mainLayout->addWidget(left, 0);
    mainLayout->addWidget(canvas_, 1);

    updateFuncList();
    updateStopWidget();
}

Widget::~Widget() {}

void Widget::updateFuncList() {
    funcCombo_->clear();
    int d = dimCombo_->currentIndex() + 2;
    if (d == 2) {
        funcCombo_->addItems({"exp(x)*sin(y)",
                              "|x-y|",
                              "(x-0.5)^2+(y+0.5)^2",
                              "Химмельблау"});
    } else if (d == 3) {
        funcCombo_->addItems({"сумма (x_i-c_i)^2",
                              "Розенброк 3D",
                              "exp(x)*sin(y)+cos(z)"});
    } else {
        funcCombo_->addItems({"сумма (x_i-c_i)^2",
                              "Розенброк 4D",
                              "exp(x0)*sin(x1)+cos(x2)*sin(x3)"});
    }
}

void Widget::updateStopWidget() {
    if (stopCombo_->currentIndex() == 0) {
        stopValueLabel_->setText("Макс. итераций:");
        stopValueEdit_->setText("10000");
    } else {
        stopValueLabel_->setText("Точность eps:");
        stopValueEdit_->setText("1e-3");
    }
}

void Widget::onDimChanged(int) { updateFuncList(); }
void Widget::onFuncChanged(int) {}
void Widget::onStopChanged(int) { updateStopWidget(); }

Vec<4> Widget::parseVec4(const QString& s, bool& ok) {
    Vec<4> v{0,0,0,0};
    auto parts = s.split(' ', Qt::SkipEmptyParts);
    if (parts.size() < 4) { ok = false; return v; }
    for (int i = 0; i < 4; ++i) {
        bool lok = false;
        v[i] = parts[i].toDouble(&lok);
        if (!lok) { ok = false; return v; }
    }
    ok = true;
    return v;
}

double Widget::parseDouble(const QString& s, bool& ok) {
    return s.toDouble(&ok);
}

template <std::size_t D>
void Widget::runSolver(const Vec<D>& start, const Vec<D>& lo, const Vec<D>& hi,
                       int funcIdx, int methodIdx, int stopCond, double eps,
                       std::deque<Vec<4>>& outTraj, QString& outMsg)
{
    FuncD<D> f;
    FuncDD<D> df;

    if constexpr (D == 2) {
        switch (funcIdx) {
            case 0:
                f = [](const Vec<2>& v){ return std::exp(v[0])*std::sin(v[1]); };
                df = [](const Vec<2>& v){ return Vec<2>{std::exp(v[0])*std::sin(v[1]),
                                                         std::exp(v[0])*std::cos(v[1])}; };
                break;
            case 1:
                f = [](const Vec<2>& v){ return std::abs(v[0]-v[1]); };
                df = [](const Vec<2>& v){ return v[0]>v[1]?Vec<2>{1,-1}:Vec<2>{-1,1}; };
                break;
            case 2:
                f = [](const Vec<2>& v){ return (v[0]-0.5)*(v[0]-0.5)+(v[1]+0.5)*(v[1]+0.5); };
                df = [](const Vec<2>& v){ return Vec<2>{2*(v[0]-0.5),2*(v[1]+0.5)}; };
                break;
            case 3:
                f = [](const Vec<2>& v){ double a=v[0]*v[0]+v[1]-11, b=v[0]+v[1]*v[1]-7; return a*a+b*b; };
                df = [](const Vec<2>& v){ double a=v[0]*v[0]+v[1]-11, b=v[0]+v[1]*v[1]-7;
                                           return Vec<2>{4*v[0]*a+2*b, 2*a+4*v[1]*b}; };
                break;
        }
    } else if constexpr (D == 3) {
        switch (funcIdx) {
            case 0:
                f = [](const Vec<3>& v){ return (v[0]-1)*(v[0]-1)+(v[1]+2)*(v[1]+2)+(v[2]-0.5)*(v[2]-0.5); };
                df = [](const Vec<3>& v){ return Vec<3>{2*(v[0]-1), 2*(v[1]+2), 2*(v[2]-0.5)}; };
                break;
            case 1:
                f = [](const Vec<3>& v){ double s=0; for(int i=0;i<2;i++){double a=v[i+1]-v[i]*v[i],b=1-v[i];s+=100*a*a+b*b;} return s; };
                df = [](const Vec<3>& v){ Vec<3> g{0,0,0}; for(int i=0;i<2;i++){double a=v[i+1]-v[i]*v[i],b=1-v[i]; g[i]+=-400*v[i]*a-2*b; g[i+1]+=200*a;} return g; };
                break;
            case 2:
                f = [](const Vec<3>& v){ return std::exp(v[0])*std::sin(v[1])+std::cos(v[2]); };
                df = [](const Vec<3>& v){ return Vec<3>{std::exp(v[0])*std::sin(v[1]),
                                                         std::exp(v[0])*std::cos(v[1]),
                                                         -std::sin(v[2])}; };
                break;
        }
    } else { // D == 4
        switch (funcIdx) {
            case 0:
                f = [](const Vec<4>& v){ return (v[0]-1)*(v[0]-1)+(v[1]-2)*(v[1]-2)+(v[2]+1)*(v[2]+1)+(v[3]-0.5)*(v[3]-0.5); };
                df = [](const Vec<4>& v){ return Vec<4>{2*(v[0]-1), 2*(v[1]-2), 2*(v[2]+1), 2*(v[3]-0.5)}; };
                break;
            case 1:
                f = [](const Vec<4>& v){ double s=0; for(int i=0;i<3;i++){double a=v[i+1]-v[i]*v[i],b=1-v[i];s+=100*a*a+b*b;} return s; };
                df = [](const Vec<4>& v){ Vec<4> g{0,0,0,0}; for(int i=0;i<3;i++){double a=v[i+1]-v[i]*v[i],b=1-v[i]; g[i]+=-400*v[i]*a-2*b; g[i+1]+=200*a;} return g; };
                break;
            case 2:
                f = [](const Vec<4>& v){ return std::exp(v[0])*std::sin(v[1])+std::cos(v[2])*std::sin(v[3]); };
                df = [](const Vec<4>& v){ return Vec<4>{std::exp(v[0])*std::sin(v[1]),
                                                         std::exp(v[0])*std::cos(v[1]),
                                                         -std::sin(v[2])*std::sin(v[3]),
                                                          std::cos(v[2])*std::cos(v[3])}; };
                break;
        }
    }

    std::mt19937 rng{std::random_device{}()};
    int steps = 0;
    double fmin = 0.0;

    if (methodIdx == 0) {
        RandomSolver<D> solver(start, lo, hi, stopCond, f, rng, eps);
        solver.solve();
        for (auto& pt : solver.get_trajectory()) {
            if constexpr (D == 2) outTraj.push_back({pt[0], pt[1], 0, 0});
            else if constexpr (D == 3) outTraj.push_back({pt[0], pt[1], pt[2], 0});
            else outTraj.push_back(pt);
        }
        steps = solver.get_step_cnt();
        fmin = f(solver.get_opt());
    } else {
        PolakRibiere<D> solver(start, lo, hi, stopCond, f, df, eps);
        solver.solve();
        for (auto& pt : solver.get_trajectory()) {
            if constexpr (D == 2) outTraj.push_back({pt[0], pt[1], 0, 0});
            else if constexpr (D == 3) outTraj.push_back({pt[0], pt[1], pt[2], 0});
            else outTraj.push_back(pt);
        }
        steps = solver.get_step_cnt();
        fmin = f(solver.get_opt());
    }

    outMsg = QString("Метод: %1\nИтераций: %2\nДлина траектории: %3\nf_min = %4\n")
                .arg(methodIdx == 0 ? "RandomSolver" : "PolakRibiere")
                .arg(steps)
                .arg(outTraj.size())
                .arg(fmin, 0, 'f', 6);
}

void Widget::onRun() {
    int dim = dimCombo_->currentIndex() + 2;
    int fIdx = funcCombo_->currentIndex();
    int methodIdx = methodCombo_->currentIndex();

    bool okLo, okHi, okStart;
    Vec<4> lo4 = parseVec4(loEdit_->text(), okLo);
    Vec<4> hi4 = parseVec4(hiEdit_->text(), okHi);
    Vec<4> st4 = parseVec4(startEdit_->text(), okStart);
    if (!okLo || !okHi || !okStart) {
        QMessageBox::warning(this, "Ошибка", "Введите 4 числа через пробел для lo/hi/start");
        return;
    }

    for (int i = 0; i < dim; ++i) {
        if (lo4[i] >= hi4[i]) {
            QMessageBox::warning(this, "Ошибка",
                QString("lo[%1] должен быть < hi[%1]").arg(i));
            return;
        }
    }

    int stopCond = 0;
    double eps = 1e-3;

    if (stopCombo_->currentIndex() == 0) {
        bool ok;
        stopCond = stopValueEdit_->text().toInt(&ok);
        if (!ok || stopCond <= 0) {
            QMessageBox::warning(this, "Ошибка", "Введите положительное число итераций");
            return;
        }
    } else {
        bool ok;
        eps = stopValueEdit_->text().toDouble(&ok);
        if (!ok || eps <= 0) {
            QMessageBox::warning(this, "Ошибка", "Введите положительное eps");
            return;
        }
        stopCond = 0;
    }

    std::deque<Vec<4>> traj4d;
    QString msg;

    if (dim == 2) {
        Vec<2> lo2{lo4[0], lo4[1]}, hi2{hi4[0], hi4[1]}, st2{st4[0], st4[1]};
        runSolver<2>(st2, lo2, hi2, fIdx, methodIdx, stopCond, eps, traj4d, msg);
    } else if (dim == 3) {
        Vec<3> lo3{lo4[0], lo4[1], lo4[2]},
               hi3{hi4[0], hi4[1], hi4[2]},
               st3{st4[0], st4[1], st4[2]};
        runSolver<3>(st3, lo3, hi3, fIdx, methodIdx, stopCond, eps, traj4d, msg);
    } else {
        runSolver<4>(st4, lo4, hi4, fIdx, methodIdx, stopCond, eps, traj4d, msg);
    }

    if (traj4d.empty()) {
        QMessageBox::information(this, "Информация",
            "Траектория слишком короткая (0–1 шаг). Возможно, старт на границе или eps слишком мал.");
        return;
    }

    // --- Обёртка f(x,y) для раскраски плота ---
    std::function<double(double,double)> f2d;

    if (dim == 2) {
        switch (fIdx) {
            case 0: f2d = [](double x, double y){ return std::exp(x)*std::sin(y); }; break;
            case 1: f2d = [](double x, double y){ return std::abs(x - y); }; break;
            case 2: f2d = [](double x, double y){ return (x-0.5)*(x-0.5)+(y+0.5)*(y+0.5); }; break;
            case 3: f2d = [](double x, double y){
                double a = x*x + y - 11.0, b = x + y*y - 7.0; return a*a + b*b; }; break;
        }
    } else if (dim == 3) {
        double z0 = traj4d.back()[2];
        switch (fIdx) {
            case 0: f2d = [z0](double x, double y){
                return (x-1)*(x-1)+(y+2)*(y+2)+(z0-0.5)*(z0-0.5); }; break;
            case 1: f2d = [z0](double x, double y){
                double v[3]={x,y,z0}, s=0;
                for(int i=0;i<2;i++){double a=v[i+1]-v[i]*v[i],b=1-v[i];s+=100*a*a+b*b;}
                return s; }; break;
            case 2: f2d = [z0](double x, double y){
                return std::exp(x)*std::sin(y) + std::cos(z0); }; break;
        }
    } else { // dim == 4
        double z0 = traj4d.back()[2];
        double w0 = traj4d.back()[3];
        switch (fIdx) {
            case 0: f2d = [z0,w0](double x, double y){
                return (x-1)*(x-1)+(y-2)*(y-2)+(z0+1)*(z0+1)+(w0-0.5)*(w0-0.5); }; break;
            case 1: f2d = [z0,w0](double x, double y){
                double v[4]={x,y,z0,w0}, s=0;
                for(int i=0;i<3;i++){double a=v[i+1]-v[i]*v[i],b=1-v[i];s+=100*a*a+b*b;}
                return s; }; break;
            case 2: f2d = [z0,w0](double x, double y){
                return std::exp(x)*std::sin(y) + std::cos(z0)*std::sin(w0); }; break;
        }
    }

    canvas_->setFieldFunc(f2d);
    canvas_->setTrajectory(traj4d);

    auto& last = traj4d.back();
    QString res = msg + QString("Точка минимума: (%1, %2, %3, %4)\n")
        .arg(last[0],0,'f',6).arg(last[1],0,'f',6)
        .arg(last[2],0,'f',6).arg(last[3],0,'f',6);
    logEdit_->setPlainText(res);
}
