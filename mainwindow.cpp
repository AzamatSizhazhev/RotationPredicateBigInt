#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <cmath>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    auto *central = new QWidget(this);
    auto *mainLayout = new QVBoxLayout(central);

    auto *grid = new QGridLayout();
    grid->addWidget(new QLabel("x", this), 0, 1);
    grid->addWidget(new QLabel("y", this), 0, 2);

    grid->addWidget(new QLabel("A", this), 1, 0);
    editAx = new QLineEdit("1", this);
    editAy = new QLineEdit("1", this);
    grid->addWidget(editAx, 1, 1);
    grid->addWidget(editAy, 1, 2);

    grid->addWidget(new QLabel("B", this), 2, 0);
    editBx = new QLineEdit("2", this);
    editBy = new QLineEdit("2", this);
    grid->addWidget(editBx, 2, 1);
    grid->addWidget(editBy, 2, 2);

    grid->addWidget(new QLabel("P", this), 3, 0);
    editPx = new QLineEdit("1", this);
    editPy = new QLineEdit("1000000000000000000000000000000000000000000000000000000000000000000001", this);
    grid->addWidget(editPx, 3, 1);
    grid->addWidget(editPy, 3, 2);

    mainLayout->addLayout(grid);

    auto *btnLayout = new QHBoxLayout();
    auto *btnCalc = new QPushButton("Рассчитать точно", this);
    auto *btnAlmost = new QPushButton("Пример: почти на прямой", this);
    auto *btnHuge = new QPushButton("Пример: огромные числа", this);
    auto *btnBad = new QPushButton("Пример: ошибка ввода", this);
    checkAuto = new QCheckBox("Пересчитывать при вводе", this);
    checkAuto->setChecked(true);

    btnLayout->addWidget(btnCalc);
    btnLayout->addWidget(btnAlmost);
    btnLayout->addWidget(btnHuge);
    btnLayout->addWidget(btnBad);
    btnLayout->addStretch();
    btnLayout->addWidget(checkAuto);
    mainLayout->addLayout(btnLayout);

    labelResult = new QLabel("Результат", this);
    labelResult->setWordWrap(true);
    mainLayout->addWidget(labelResult);

    setCentralWidget(central);

    connect(btnCalc, &QPushButton::clicked, this, &MainWindow::calculate);
    connect(btnAlmost, &QPushButton::clicked, this, &MainWindow::loadAlmostOnLine);
    connect(btnHuge, &QPushButton::clicked, this, &MainWindow::loadHugeNumbers);
    connect(btnBad, &QPushButton::clicked, this, &MainWindow::loadBadInput);
    connect(checkAuto, &QCheckBox::toggled, this, [this](bool){ if (checkAuto->isChecked()) calculate(); });

    for (QLineEdit *e : {editAx, editAy, editBx, editBy, editPx, editPy}) {
        connect(e, &QLineEdit::textChanged, this, &MainWindow::onInputChanged);
    }

    calculate();
}

MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::parsePoint(QLineEdit *ex, QLineEdit *ey, BigInteger &x, BigInteger &y, QString &err)
{
    if (!BigInteger::parseDecimal(ex->text().toStdString(), x)) {
        err = "Некорректная координата X";
        return false;
    }
    if (!BigInteger::parseDecimal(ey->text().toStdString(), y)) {
        err = "Некорректная координата Y";
        return false;
    }
    return true;
}

void MainWindow::calculate()
{
    BigInteger ax, ay, bx, by, px, py;
    QString err;
    if (!parsePoint(editAx, editAy, ax, ay, err) ||
        !parsePoint(editBx, editBy, bx, by, err) ||
        !parsePoint(editPx, editPy, px, py, err)) {
        labelResult->setText("Ошибка ввода: " + err);
        return;
    }

    BigInteger bax = bx - ax;
    BigInteger bay = by - ay;
    BigInteger pax = px - ax;
    BigInteger pay = py - ay;

    BigInteger cross = bax * pay - bay * pax;

    QString exactAns;
    if (cross.isZero()) exactAns = "0 (на прямой)";
    else if (cross.isNegative()) exactAns = "-1 (справа)";
    else exactAns = "1 (слева)";

    auto toDouble = [](const std::string &s) {
        try { return std::stod(s); } catch (...) { return std::nan(""); }
    };

    double dax = toDouble(editAx->text().toStdString());
    double day = toDouble(editAy->text().toStdString());
    double dbx = toDouble(editBx->text().toStdString());
    double dby = toDouble(editBy->text().toStdString());
    double dpx = toDouble(editPx->text().toStdString());
    double dpy = toDouble(editPy->text().toStdString());

    double dcross = (dbx - dax) * (dpy - day) - (dby - day) * (dpx - dax);
    QString doubleAns;
    if (!std::isfinite(dcross) || std::fabs(dcross) < 1e-12) doubleAns = "0 (или погрешность double)";
    else if (dcross < 0) doubleAns = "-1 (справа)";
    else doubleAns = "1 (слева)";

    labelResult->setText(
        QString("Точный ответ (BigInteger): %1\n"
                "Ответ через double: %2\n"
                "Знак векторного произведения (BigInteger): %3")
            .arg(exactAns)
            .arg(doubleAns)
            .arg(cross.toString().c_str())
        );
}

void MainWindow::loadAlmostOnLine()
{
    editAx->setText("1");
    editAy->setText("1");
    editBx->setText("2");
    editBy->setText("2");
    editPx->setText("1");
    editPy->setText("1000000000000000000000000000000000000000000000000000000000000000000001");
    calculate();
}

void MainWindow::loadHugeNumbers()
{
    QString big1 = "10000000000000000000000000000000000000000000000000000000000000000000000000001";
    editAx->setText("0");
    editAy->setText("0");
    editBx->setText(big1);
    editBy->setText(big1);
    editPx->setText("0");
    editPy->setText("1");
    calculate();
}

void MainWindow::loadBadInput()
{
    editAx->setText("abc");
    editAy->setText("1");
    editBx->setText("2");
    editBy->setText("2");
    editPx->setText("1e-30");
    editPy->setText("1");
    calculate();
}

void MainWindow::onInputChanged()
{
    if (checkAuto && checkAuto->isChecked()) {
        calculate();
    }
}