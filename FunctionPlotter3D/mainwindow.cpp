#include "mainwindow.h"
#include "glwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setupUI();
    setWindowTitle("3D Function Plotter - Qt + OpenGL");
    resize(1200, 800);
}

MainWindow::~MainWindow() {}

void MainWindow::setupUI()
{
    QWidget* central = new QWidget(this);
    setCentralWidget(central);
    QHBoxLayout* mainLayout = new QHBoxLayout(central);

    // Левая панель с элементами управления
    QWidget* controlPanel = new QWidget(this);
    controlPanel->setFixedWidth(300);
    QVBoxLayout* controlLayout = new QVBoxLayout(controlPanel);

    // Поле ввода функции
    QGroupBox* funcGroup = new QGroupBox("Функция f(x, y)");
    QVBoxLayout* funcLayout = new QVBoxLayout(funcGroup);
    m_functionEdit = new QLineEdit("sin(x)*cos(y)");
    connect(m_functionEdit, &QLineEdit::returnPressed, this, &MainWindow::onFunctionChanged);
    funcLayout->addWidget(m_functionEdit);
    controlLayout->addWidget(funcGroup);

    // Диапазон по X
    QGroupBox* xGroup = new QGroupBox("Диапазон X");
    QHBoxLayout* xLayout = new QHBoxLayout(xGroup);
    m_xMinSpin = new QDoubleSpinBox(); m_xMinSpin->setRange(-1000, 1000); m_xMinSpin->setValue(-5.0);
    m_xMaxSpin = new QDoubleSpinBox(); m_xMaxSpin->setRange(-1000, 1000); m_xMaxSpin->setValue(5.0);
    connect(m_xMinSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onXRangeChanged);
    connect(m_xMaxSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onXRangeChanged);
    xLayout->addWidget(new QLabel("min:"));
    xLayout->addWidget(m_xMinSpin);
    xLayout->addWidget(new QLabel("max:"));
    xLayout->addWidget(m_xMaxSpin);
    controlLayout->addWidget(xGroup);

    // Диапазон по Y
    QGroupBox* yGroup = new QGroupBox("Диапазон Y (вторая переменная)");
    QHBoxLayout* yLayout = new QHBoxLayout(yGroup);
    m_yMinSpin = new QDoubleSpinBox(); m_yMinSpin->setRange(-1000, 1000); m_yMinSpin->setValue(-5.0);
    m_yMaxSpin = new QDoubleSpinBox(); m_yMaxSpin->setRange(-1000, 1000); m_yMaxSpin->setValue(5.0);
    connect(m_yMinSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onYRangeChanged);
    connect(m_yMaxSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onYRangeChanged);
    yLayout->addWidget(new QLabel("min:"));
    yLayout->addWidget(m_yMinSpin);
    yLayout->addWidget(new QLabel("max:"));
    yLayout->addWidget(m_yMaxSpin);
    controlLayout->addWidget(yGroup);

    // Диапазон Z (отображение высоты)
    QGroupBox* zGroup = new QGroupBox("Диапазон Z (цвет)");
    QHBoxLayout* zLayout = new QHBoxLayout(zGroup);
    m_zMinSpin = new QDoubleSpinBox(); m_zMinSpin->setRange(-1000, 1000); m_zMinSpin->setValue(-10.0);
    m_zMaxSpin = new QDoubleSpinBox(); m_zMaxSpin->setRange(-1000, 1000); m_zMaxSpin->setValue(10.0);
    connect(m_zMinSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onZRangeChanged);
    connect(m_zMaxSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &MainWindow::onZRangeChanged);
    zLayout->addWidget(new QLabel("min:"));
    zLayout->addWidget(m_zMinSpin);
    zLayout->addWidget(new QLabel("max:"));
    zLayout->addWidget(m_zMaxSpin);
    controlLayout->addWidget(zGroup);

    // Частота дискретизации (ползунок)
    QGroupBox* sampGroup = new QGroupBox("Частота дискретизации (точек на ось)");
    QVBoxLayout* sampLayout = new QVBoxLayout(sampGroup);
    m_samplingSlider = new QSlider(Qt::Horizontal);
    m_samplingSlider->setRange(5, 100);
    m_samplingSlider->setValue(30);
    m_samplingSlider->setTracking(false);
    connect(m_samplingSlider, &QSlider::sliderReleased, this, [this]() {
        onSamplingChanged(m_samplingSlider->value());
    });
    QLabel* sampleLabel = new QLabel("30");
    connect(m_samplingSlider, &QSlider::valueChanged, [sampleLabel](int val){
        sampleLabel->setText(QString::number(val));
    });
    sampLayout->addWidget(m_samplingSlider);
    sampLayout->addWidget(sampleLabel);
    controlLayout->addWidget(sampGroup);

    // Статус для ошибок
    m_statusLabel = new QLabel("Готов");
    m_statusLabel->setStyleSheet("QLabel { background-color: #f0f0f0; padding: 5px; }");
    controlLayout->addWidget(m_statusLabel);

    controlLayout->addStretch();

    // Виджет графика
    m_glWidget = new GLWidget(this);
    connect(m_glWidget, &GLWidget::mousePosition, this, &MainWindow::updateStatus);

    mainLayout->addWidget(controlPanel);
    mainLayout->addWidget(m_glWidget, 1);

    // Начальная установка
    onFunctionChanged();
    onXRangeChanged();
    onYRangeChanged();
    onZRangeChanged();
    onSamplingChanged(m_samplingSlider->value());
}

void MainWindow::onFunctionChanged()
{
    m_glWidget->setFunction(m_functionEdit->text());
}

void MainWindow::onXRangeChanged()
{
    m_glWidget->setXRange(m_xMinSpin->value(), m_xMaxSpin->value());
}

void MainWindow::onYRangeChanged()
{
    m_glWidget->setYRange(m_yMinSpin->value(), m_yMaxSpin->value());
}

void MainWindow::onZRangeChanged()
{
    m_glWidget->setZRange(m_zMinSpin->value(), m_zMaxSpin->value());
}

void MainWindow::onSamplingChanged(int value)
{
    m_glWidget->setSamplingRate(value);
}

void MainWindow::onError(const QString& msg)
{
    m_statusLabel->setText("Ошибка: " + msg);
    m_statusLabel->setStyleSheet("QLabel { background-color: #ffcccc; padding: 5px; }");
}

void MainWindow::updateStatus(double x, double value, double y)
{
    if (x == 0 && value == 0 && y == 0)
        m_statusLabel->setText("Готов");
    else
        m_statusLabel->setText(QString("x = %1   y = %2   f(x,y) = %3")
                               .arg(x, 0, 'g', 4)
                               .arg(y, 0, 'g', 4)
                               .arg(value, 0, 'g', 4));
}
