#-------------------------------------------------
#
# Project created by QtCreator 2018-05-21T17:43:24
#
#-------------------------------------------------

QT       += core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = videoshow
TEMPLATE = app


SOURCES += main.cpp\
        mainwindow.cpp \
    opengl_yuv.cpp \
    udp_comm.cpp \
    search.cpp

HEADERS  += mainwindow.h \
    opengl_yuv.h \
    udp_comm.h \
    search.h

DEFINES += WIN32_LEAN_AND_MEAN
LIBS += -lws2_32 -liphlpapi

RESOURCES += pic.qrc

RC_FILE = myapp.rc

CONFIG += console  // 强制启用控制台输出
