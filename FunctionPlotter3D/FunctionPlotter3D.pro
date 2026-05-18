QT       += core gui opengl widgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = FunctionPlotter3D
TEMPLATE = app

SOURCES += main.cpp \
           mainwindow.cpp \
           glwidget.cpp \
           parser.cpp \
           mathfunctions.cpp

HEADERS  += mainwindow.h \
            glwidget.h \
            parser.h \
            mathfunctions.h

# Для Windows может потребоваться
win32: LIBS += -lopengl32
unix:  LIBS += -lGL
