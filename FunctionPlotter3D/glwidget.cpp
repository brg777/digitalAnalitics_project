#include "glwidget.h"
#include "parser.h"
#include "mathfunctions.h"
#include <QMouseEvent>
#include <QWheelEvent>
#include <QDebug>
#include <cmath>
#include <algorithm>

static const char* vertexShaderSource =
    "attribute vec3 position;\n"
    "attribute vec3 color;\n"
    "varying vec3 vColor;\n"
    "uniform mat4 mvpMatrix;\n"
    "void main() {\n"
    "   vColor = color;\n"
    "   gl_PointSize = 3.0;\n"
    "   gl_Position = mvpMatrix * vec4(position, 1.0);\n"
    "}\n";

static const char* fragmentShaderSource =
    "varying vec3 vColor;\n"
    "void main() {\n"
    "   gl_FragColor = vec4(vColor, 1.0);\n"
    "}\n";

GLWidget::GLWidget(QWidget *parent)
    : QOpenGLWidget(parent)
    , m_parser(nullptr)
    , m_xMin(-5.0), m_xMax(5.0)
    , m_yMin(-5.0), m_yMax(5.0)
    , m_zMin(-10.0), m_zMax(10.0)
    , m_samplingRate(30)
    , m_program(nullptr)
    , m_rotationX(30.0f)
    , m_rotationY(45.0f)
    , m_zoom(1.0f)
    , m_initialized(false)
{
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(400, 400);
    setMouseTracking(true);
    m_parser = new Parser("sin(x)*cos(y)");
}

GLWidget::~GLWidget()
{
    cleanup();
    delete m_parser;
}

void GLWidget::setFunction(const QString& formula)
{
    qDebug() << "setFunction";
    m_formula = formula;
    if (m_parser) delete m_parser;
    m_parser = new Parser(formula.toStdString());
    std::string err;
    if (!m_parser->parse(err)) {
        qDebug() << "Parse error:" << QString::fromStdString(err);
    } else {
        qDebug() << "Parse success for formula:" << formula;
    }
    updateGraph();
}

void GLWidget::setXRange(double min, double max)
{
    qDebug() << "setXRange" << min << max;
    if (min > max) std::swap(min, max);
    m_xMin = min; m_xMax = max;
    updateGraph();
}

void GLWidget::setYRange(double min, double max)
{
    qDebug() << "setYRange" << min << max;
    m_yMin = min; m_yMax = max;
    updateGraph();
}

void GLWidget::setZRange(double min, double max)
{
    qDebug() << "setZRange" << min << max;
    m_zMin = min; m_zMax = max;
    updateGraph();
}

void GLWidget::setSamplingRate(int points)
{
    qDebug() << "setSamplingRate" << points;
    if (points == m_samplingRate) return;
    m_samplingRate = points;
    updateGraph();
}

void GLWidget::updateGraph()
{
    computeVertices();
    update();
}

void GLWidget::initializeGL()
{
    initializeOpenGLFunctions();
    glClearColor(0.2f, 0.2f, 0.3f, 1.0f);
    glEnable(GL_DEPTH_TEST);
    glLineWidth(2.0f);

    m_program = new QOpenGLShaderProgram(this);
    m_program->addShaderFromSourceCode(QOpenGLShader::Vertex, vertexShaderSource);
    m_program->addShaderFromSourceCode(QOpenGLShader::Fragment, fragmentShaderSource);
    m_program->link();
    m_program->bind();

    m_vao.create();
    m_vao.bind();

    m_vertexBuffer.create();
    m_vertexBuffer.bind();
    m_program->enableAttributeArray("position");
    m_program->setAttributeBuffer("position", GL_FLOAT, 0, 3);

    m_colorBuffer.create();
    m_colorBuffer.bind();
    m_program->enableAttributeArray("color");
    m_program->setAttributeBuffer("color", GL_FLOAT, 0, 3);

    // Индексный буфер больше не нужен, удалён

    m_vao.release();
    m_program->release();

    m_initialized = true;
    computeVertices();
}

void GLWidget::resizeGL(int w, int h)
{
    if (h == 0) h = 1;
    m_projection.setToIdentity();
    m_projection.perspective(45.0f, (float)w / h, 0.1f, 100.0f);
}

void GLWidget::paintGL()
{
    if (!m_initialized) return;
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_program->bind();

    // Матрица (общая)
    QMatrix4x4 view;
    view.setToIdentity();
    view.translate(0.0f, 0.0f, -25.0f * m_zoom);
    view.rotate(m_rotationX, 1.0f, 0.0f, 0.0f);
    view.rotate(m_rotationY, 0.0f, 1.0f, 0.0f);
    QMatrix4x4 mvp = m_projection * view;
    m_program->setUniformValue("mvpMatrix", mvp);

    // ===== 1. РИСУЕМ ОСИ (без VAO, напрямую) =====
    glDisable(GL_DEPTH_TEST);  // чтобы оси были всегда сверху
    glLineWidth(3.0f);

    float axisVerts[] = {
        -7.0f, 0.0f, 0.0f,   7.0f, 0.0f, 0.0f,
        0.0f, -7.0f, 0.0f,   0.0f, 7.0f, 0.0f,
        0.0f, 0.0f, -7.0f,   0.0f, 0.0f, 7.0f
    };
    float axisColors[] = {
        1,0,0, 1,0,0,
        0,1,0, 0,1,0,
        0,0,1, 0,0,1
    };

    QOpenGLBuffer axisVbo, axisCbo;
    axisVbo.create(); axisVbo.bind(); axisVbo.allocate(axisVerts, sizeof(axisVerts));
    axisCbo.create(); axisCbo.bind(); axisCbo.allocate(axisColors, sizeof(axisColors));

    m_program->enableAttributeArray("position");
    m_program->setAttributeBuffer("position", GL_FLOAT, 0, 3);
    m_program->enableAttributeArray("color");
    m_program->setAttributeBuffer("color", GL_FLOAT, 0, 3);

    glDrawArrays(GL_LINES, 0, 6);

    axisVbo.destroy();
    axisCbo.destroy();

    glEnable(GL_DEPTH_TEST);
    glLineWidth(1.5f);

    // ===== 2. РИСУЕМ СЕТКУ (через VAO) =====
    if (m_vertices.size() > 0) {
        m_vao.bind();
        glDrawArrays(GL_LINES, 0, m_vertices.size() / 3);
        m_vao.release();
    }

    m_program->release();

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) qDebug() << "OpenGL error:" << err;
}

void GLWidget::mousePressEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) m_lastMousePos = event->pos();
}

void GLWidget::mouseMoveEvent(QMouseEvent *event)
{
    if (!m_initialized || m_vertices.isEmpty()) {
        QOpenGLWidget::mouseMoveEvent(event);
        return;
    }

    // 1. Если зажата левая кнопка – вращаем сцену
    if (event->buttons() & Qt::LeftButton) {
        QPoint delta = event->pos() - m_lastMousePos;
        m_rotationY += delta.x() * 0.5f;
        m_rotationX += delta.y() * 0.5f;
        m_lastMousePos = event->pos();
        update();
    }

    // 2. Всегда вычисляем координаты точки под курсором (даже при вращении)
    QPoint cursor = event->pos();

    // Строим матрицу MVP так же, как в paintGL
    QMatrix4x4 view;
    view.setToIdentity();
    view.translate(0.0f, 0.0f, -25.0f * m_zoom);
    view.rotate(m_rotationX, 1.0f, 0.0f, 0.0f);
    view.rotate(m_rotationY, 0.0f, 1.0f, 0.0f);
    QMatrix4x4 mvp = m_projection * view;

    int closestIdx = -1;
    float minPixelDist = 1e6;

    // Перебираем все вершины (каждая вершина – три числа)
    for (int i = 0; i < m_vertices.size(); i += 3) {
        QVector4D v(m_vertices[i], m_vertices[i+1], m_vertices[i+2], 1.0);
        QVector4D projected = mvp * v;
        if (projected.w() <= 0) continue; // точка позади камеры

        projected /= projected.w();
        float x = (projected.x() + 1.0f) * 0.5f * width();
        float y = (1.0f - projected.y()) * 0.5f * height();

        float dx = x - cursor.x();
        float dy = y - cursor.y();
        float dist = dx*dx + dy*dy;   // квадрат расстояния, не нужен sqrt для сравнения
        if (dist < minPixelDist) {
            minPixelDist = dist;
            closestIdx = i;
        }
    }

    // Если нашли точку в радиусе 100 пикселей (10000 квадратных пикселей)
    if (closestIdx >= 0 && minPixelDist < 10000.0f) {
        double x = m_vertices[closestIdx];
        double value = m_vertices[closestIdx+1];   // значение функции (высота)
        double y = m_vertices[closestIdx+2];       // вторая переменная (глубина)
        emit mousePosition(x, value, y);
    } else {
        // Если мышь далеко от всех вершин – очищаем отображение
        emit mousePosition(0, 0, 0);
    }

    QOpenGLWidget::mouseMoveEvent(event);
}
void GLWidget::wheelEvent(QWheelEvent *event)
{
    m_zoom *= (1.0f + event->angleDelta().y() / 1200.0f);
    if (m_zoom < 0.2f) m_zoom = 0.2f;
    if (m_zoom > 5.0f) m_zoom = 5.0f;
    update();
}

void GLWidget::computeVertices()
{
    qDebug() << "computeVertices START";
    if (!m_parser) return;

    makeCurrent();

    m_vertices.clear();
    m_colors.clear();

    int N = m_samplingRate;
    double stepX = (m_xMax - m_xMin) / (N - 1);
    double stepY = (m_yMax - m_yMin) / (N - 1);

    QVector< QVector<double> > zValues(N, QVector<double>(N));
    double globalMin = 0.0, globalMax = 0.0;
    bool first = true;

    for (int i = 0; i < N; ++i) {
        double x = m_xMin + i * stepX;
        for (int j = 0; j < N; ++j) {
            double y = m_yMin + j * stepY;
            std::string err;
            double z = m_parser->evaluate(x, y, err);
            if (!err.empty()) z = 0.0;
            if (z > 1000.0) z = 1000.0;
            if (z < -1000.0) z = -1000.0;
            zValues[i][j] = z;
            if (first) { globalMin = globalMax = z; first = false; }
            else { globalMin = std::min(globalMin, z); globalMax = std::max(globalMax, z); }
        }
    }
    m_zMin = globalMin; m_zMax = globalMax;
    if (fabs(m_zMax - m_zMin) < 1e-9) m_zMax = m_zMin + 1.0;

    // Генерируем вершины для линий (каждое ребро – два конца)
    for (int i = 0; i < N; ++i) {
        double x = m_xMin + i * stepX;
        for (int j = 0; j < N; ++j) {
            double y = m_yMin + j * stepY;
            double z = zValues[i][j];
            float t = (z - m_zMin) / (m_zMax - m_zMin);
            float r = t;
            float g = 0.0f;
            float b = 1.0f - t;

            // Горизонтальное ребро (i,j) -> (i+1,j)
            if (i + 1 < N) {
                double x2 = m_xMin + (i+1) * stepX;
                double z2 = zValues[i+1][j];
                float t2 = (z2 - m_zMin) / (m_zMax - m_zMin);
                m_vertices.push_back(x); m_vertices.push_back(z); m_vertices.push_back(y);
                m_colors.push_back(r); m_colors.push_back(g); m_colors.push_back(b);
                m_vertices.push_back(x2); m_vertices.push_back(z2); m_vertices.push_back(y);
                m_colors.push_back(t2); m_colors.push_back(0.0f); m_colors.push_back(1.0f - t2);
            }
            // Вертикальное ребро (i,j) -> (i,j+1)
            if (j + 1 < N) {
                double y2 = m_yMin + (j+1) * stepY;
                double z2 = zValues[i][j+1];
                float t2 = (z2 - m_zMin) / (m_zMax - m_zMin);
                m_vertices.push_back(x); m_vertices.push_back(z); m_vertices.push_back(y);
                m_colors.push_back(r); m_colors.push_back(g); m_colors.push_back(b);
                m_vertices.push_back(x); m_vertices.push_back(z2); m_vertices.push_back(y2);
                m_colors.push_back(t2); m_colors.push_back(0.0f); m_colors.push_back(1.0f - t2);
            }
        }
    }

    qDebug() << "Line vertices count:" << m_vertices.size() / 3;

    if (m_initialized) {
        m_vao.bind();
        m_vertexBuffer.bind();
        m_vertexBuffer.allocate(m_vertices.constData(), m_vertices.size() * sizeof(float));
        m_colorBuffer.bind();
        m_colorBuffer.allocate(m_colors.constData(), m_colors.size() * sizeof(float));
        m_vao.release();
        qDebug() << "Buffers reloaded in computeVertices";
    }

    doneCurrent();
    qDebug() << "computeVertices FINISH";
}

void GLWidget::cleanup()
{
    if (!m_initialized) return;
    m_vao.destroy();
    m_vertexBuffer.destroy();
    m_colorBuffer.destroy();
    delete m_program;
    m_program = nullptr;
}

void GLWidget::leaveEvent(QEvent *event)
{
    emit mousePosition(0, 0, 0);   // отправляем нули, чтобы очистить статус
    QOpenGLWidget::leaveEvent(event);
}
