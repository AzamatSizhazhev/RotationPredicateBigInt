#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QMessageBox>
#include <cmath>

struct ScaledNumber {
    BigInteger num;
    int scale = 0;
};

static bool parseScaled(const QString &text, ScaledNumber &out)
{
    return BigInteger::parseScaled(text.toStdString(), out.num, out.scale);
}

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
    editAx = new QLineEdit("0", this);
    editAy = new QLineEdit("0", this);
    grid->addWidget(editAx, 1, 1);
    grid->addWidget(editAy, 1, 2);

    grid->addWidget(new QLabel("B", this), 2, 0);
    editBx = new QLineEdit("10", this);
    editBy = new QLineEdit("0", this);
    grid->addWidget(editBx, 2, 1);
    grid->addWidget(editBy, 2, 2);

    grid->addWidget(new QLabel("P", this), 3, 0);
    editPx = new QLineEdit("5", this);
    editPy = new QLineEdit("5", this);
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

    setFixedSize(1000, 420);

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
    ScaledNumber ax, ay, bx, by, px, py;
    QString err;
    auto readPoint = [&](QLineEdit *ex, QLineEdit *ey, ScaledNumber &x, ScaledNumber &y) -> bool {
        if (!parseScaled(ex->text(), x)) { err = "Некорректная координата X"; return false; }
        if (!parseScaled(ey->text(), y)) { err = "Некорректная координата Y"; return false; }
        return true;
    };

    if (!readPoint(editAx, editAy, ax, ay) ||
        !readPoint(editBx, editBy, bx, by) ||
        !readPoint(editPx, editPy, px, py)) {
        labelResult->setText("Ошибка ввода: " + err);
        return;
    }

    int maxScale = std::max({ax.scale, ay.scale, bx.scale, by.scale, px.scale, py.scale});

    auto scaleUp = [&](const ScaledNumber &n) -> BigInteger {
        return n.num * BigInteger().pow10(maxScale - n.scale);
    };

    BigInteger A_x = scaleUp(ax);
    BigInteger A_y = scaleUp(ay);
    BigInteger B_x = scaleUp(bx);
    BigInteger B_y = scaleUp(by);
    BigInteger P_x = scaleUp(px);
    BigInteger P_y = scaleUp(py);

    BigInteger bax = B_x - A_x;
    BigInteger bay = B_y - A_y;
    BigInteger pax = P_x - A_x;
    BigInteger pay = P_y - A_y;

    BigInteger cross = bax * pay - bay * pax;

    QString exactAns;
    if (cross.isZero()) exactAns = "0 (на прямой)";
    else if (cross.isNegative()) exactAns = "-1 (справа)";
    else exactAns = "1 (слева)";

    auto toDouble = [](std::string s) {
        for (char &c : s) if (c == ',') c = '.';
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
    editAx->setText("0");
    editAy->setText("0");
    editBx->setText("1");
    editBy->setText("1");
    editPx->setText("0");
    editPy->setText("0.00000000000000000001");
    calculate();
}

void MainWindow::loadHugeNumbers()
{
    QString big1 = "1" + QString(350, '0');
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