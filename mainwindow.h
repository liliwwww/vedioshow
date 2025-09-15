#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QtWidgets>
#include "udp_comm.h"
#include "search.h"
#include "opengl_yuv.h"

class MainWindow : public QFrame
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = 0);
    ~MainWindow();

private:
    search *pSearch;
    udp_comm *pUdpComm;
    uOpenglYuv *pOpenglRgb0;
    uOpenglYuv *pOpenglRgb1;


signals:

public slots:
    void reciveBoard(QString dev, int chn);
    void reciveJpg0(const char *pData, int len);
    void reciveJpg1(const char *pData, int len);
    void startBoard(QString ip, int chMask);
    void reciveDoubleClick(int);
};

#endif // MAINWINDOW_H
