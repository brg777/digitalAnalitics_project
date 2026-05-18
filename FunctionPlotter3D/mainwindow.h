#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class GLWidget;
class QLineEdit;
class QDoubleSpinBox;
class QSlider;
class QLabel;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onFunctionChanged();
    void onXRangeChanged();
    void onYRangeChanged();
    void onZRangeChanged();
    void onSamplingChanged(int value);
    void onError(const QString& msg);
    void updateStatus(double x, double value, double y);

private:
    void setupUI();

    GLWidget* m_glWidget;
    QLineEdit* m_functionEdit;
    QDoubleSpinBox* m_xMinSpin, *m_xMaxSpin;
    QDoubleSpinBox* m_yMinSpin, *m_yMaxSpin;
    QDoubleSpinBox* m_zMinSpin, *m_zMaxSpin;
    QSlider* m_samplingSlider;
    QLabel* m_statusLabel;
};

#endif // MAINWINDOW_H
