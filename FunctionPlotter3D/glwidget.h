#ifndef GLWIDGET_H
#define GLWIDGET_H

#include <QOpenGLWidget>
#include <QOpenGLFunctions>
#include <QOpenGLShaderProgram>
#include <QOpenGLBuffer>
#include <QOpenGLVertexArrayObject>
#include <QMatrix4x4>
#include <QPoint>
#include <QVector>

class Parser;

class GLWidget : public QOpenGLWidget, protected QOpenGLFunctions
{
    Q_OBJECT

public:
    explicit GLWidget(QWidget *parent = nullptr);
    ~GLWidget();

    void setFunction(const QString& formula);
    void setXRange(double min, double max);
    void setYRange(double min, double max);
    void setZRange(double min, double max);
    void setSamplingRate(int points);
    void updateGraph();

signals:
    void errorOccurred(const QString& msg);
    void mousePosition(double x, double value, double y);

protected:
    void initializeGL() override;
    void resizeGL(int w, int h) override;
    void paintGL() override;

    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void leaveEvent(QEvent *event) override;

private:
    void computeVertices();
    void cleanup();

    Parser* m_parser;
    QString m_formula;
    double m_xMin, m_xMax;
    double m_yMin, m_yMax;
    double m_zMin, m_zMax;
    int m_samplingRate;

    QVector<float> m_vertices;
    QVector<float> m_colors;
    QVector<float> m_pointVertices;
    QVector<float> m_pointColors;
    QOpenGLBuffer m_vertexBuffer;
    QOpenGLBuffer m_colorBuffer;
    QOpenGLVertexArrayObject m_vao;
    QOpenGLShaderProgram* m_program;

    QMatrix4x4 m_projection;

    QPoint m_lastMousePos;
    float m_rotationX;
    float m_rotationY;
    float m_zoom;

    bool m_initialized;
    bool m_mouseTrackingEnabled;
};

#endif // GLWIDGET_H
