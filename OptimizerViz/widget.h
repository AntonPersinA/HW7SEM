#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QComboBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <functional>
#include "solve_min.h"

class Canvas : public QWidget
{
    Q_OBJECT
public:
    explicit Canvas(QWidget *parent = nullptr);
    void setTrajectory(const std::deque<Vec<4>>& traj);
    void setFieldFunc(std::function<double(double,double)> f);
protected:
    void paintEvent(QPaintEvent *event) override;
private:
    std::deque<Vec<4>> trajectory_;
    std::function<double(double,double)> fieldFunc_;
};

class Widget : public QWidget
{
    Q_OBJECT
public:
    explicit Widget(QWidget *parent = nullptr);
    ~Widget();

private slots:
    void onDimChanged(int idx);
    void onFuncChanged(int idx);
    void onStopChanged(int idx);
    void onRun();

private:
    QComboBox* dimCombo_;
    QComboBox* funcCombo_;
    QLineEdit* loEdit_;
    QLineEdit* hiEdit_;
    QLineEdit* startEdit_;
    QComboBox* methodCombo_;
    QComboBox* stopCombo_;
    QLineEdit* stopValueEdit_;
    QLabel*    stopValueLabel_;
    QPushButton* runBtn_;
    QTextEdit* logEdit_;
    Canvas* canvas_;

    void updateFuncList();
    void updateStopWidget();
    Vec<4> parseVec4(const QString& s, bool& ok);
    double parseDouble(const QString& s, bool& ok);

    template <std::size_t D>
    void runSolver(const Vec<D>& start, const Vec<D>& lo, const Vec<D>& hi,
                   int funcIdx, int methodIdx, int stopCond, double eps,
                   std::deque<Vec<4>>& outTraj, QString& outMsg);
};

#endif // WIDGET_H
