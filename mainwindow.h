#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include "biginteger.h"

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void calculate();
    void loadAlmostOnLine();
    void loadHugeNumbers();
    void loadBadInput();
    void onInputChanged();

private:
    Ui::MainWindow *ui;

    QLineEdit *editAx = nullptr;
    QLineEdit *editAy = nullptr;
    QLineEdit *editBx = nullptr;
    QLineEdit *editBy = nullptr;
    QLineEdit *editPx = nullptr;
    QLineEdit *editPy = nullptr;
    QLabel *labelResult = nullptr;
    QCheckBox *checkAuto = nullptr;

    bool parsePoint(QLineEdit *ex, QLineEdit *ey, BigInteger &x, BigInteger &y, QString &err);
};

#endif