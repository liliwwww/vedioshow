#include "mainwindow.h"

MainWindow::MainWindow(QWidget *parent)
    : QFrame(parent)
{
    QHBoxLayout *pLayout = new QHBoxLayout(this);
    pSearch = new search;
    pOpenglRgb0 = new uOpenglYuv;
    pOpenglRgb1 = new uOpenglYuv;
    pLayout->setMargin(0);
    pLayout->setSpacing(0);
    pLayout->addWidget(pSearch);
    pLayout->addWidget(pOpenglRgb0);
    pLayout->addWidget(pOpenglRgb1);
    setMinimumSize(800, 600);
    setWindowTitle(tr("芯驿电子(ALINX)"));

    // 初始隐藏通道0窗口
    pOpenglRgb0->hide();
    pOpenglRgb1->hide();


    // 创建UDP通信对象（负责收发网络数据）
    pUdpComm = new udp_comm;

    // 信号槽连接（Qt的核心通信机制，实现组件间解耦）
    QObject::connect(pUdpComm, SIGNAL(flushDev(QString,int)), this, SLOT(reciveBoard(QString,int)));

    QObject::connect(pUdpComm, SIGNAL(submitData0(const char*,int)), this, SLOT(reciveJpg0(const char*,int)));

    QObject::connect(pUdpComm, SIGNAL(submitData1(const char*,int)), this, SLOT(reciveJpg1(const char*,int)));

    //搜索设备
    //搜索面板选择设备 → 向指定设备请求视频数据
    QObject::connect(pSearch->pBoardList, SIGNAL(start_recJpg(QString,int)), this, SLOT(startBoard(QString,int)));

    QObject::connect(pOpenglRgb0, SIGNAL(mouseDoubleClickNotice(int)), this, SLOT(reciveDoubleClick(int)));
    QObject::connect(pOpenglRgb1, SIGNAL(mouseDoubleClickNotice(int)), this, SLOT(reciveDoubleClick(int)));

    pUdpComm->start();// 启动UDP通信（可能是启动线程或初始化端口）
    setStyleSheet("MainWindow{background:#000;}");
}

MainWindow::~MainWindow()
{
}

void MainWindow::reciveBoard(QString dev, int chn)
{
    QString str;

    qDebug("发现新设备了，  chn %d", chn);

    if(chn <= 0)
    {
        // 无有效通道：清空视频源列表，显示搜索面板，隐藏视频窗口
        pSearch->pBoardList->clearVideoSrc();
        pSearch->show();
        pOpenglRgb0->hide();
        pOpenglRgb1->hide();
    }
    else
    {

        // 有有效通道：为每个通道添加视频源（如"设备名 CH1"）
        for(int i=0;i<chn;i++)
        {
            str = tr("%1 CH%2").arg(dev).arg(i+1);

            //列表增加一行
            pSearch->pBoardList->addVideoSrc(str);
        }
    }
}

void MainWindow::reciveJpg0(const char *pData, int len)
{
    qDebug("-->reciveJpg0   %d", len);

    int w, h;
    if(len == 1920*1080*3)
    {
        w = 1920;
        h = 1080;
    }
    else if(len == 1280*720*3)
    {
        w = 1280;
        h = 720;
    }
    else if(len == 800*600*3)
    {
        w = 800;
        h = 600;
    }
    else
    {
        qDebug("recive frame error:%d", len);
        return;
    }


    // 若通道0窗口隐藏，则显示它，隐藏搜索面板，并调整窗口大小
    if(pOpenglRgb0->isHidden())
    {
        pOpenglRgb0->show();
        pSearch->hide();
        if(!(isFullScreen()||isMaximized()))
        {
            if(pOpenglRgb1->isHidden())
            {
                resize(w, h);
            }
            else
            {
                resize(w*2, h);
            }
        }
    }

    // 向OpenGL窗口设置帧数据（宽、高、像素数据），并触发更新显示
    pOpenglRgb0->setFrameSize(w, h, (unsigned char *)pData);
    pOpenglRgb0->update();
}


void MainWindow::reciveJpg1(const char *pData, int len)
{
    int w, h;
    if(len == 1280*720*3)
    {
        w = 1280;
        h = 720;
    }
    else if(len == 800*600*3)
    {
        w = 800;
        h = 600;
    }
    else
    {
        qDebug("recive frame error:%d", len);
        return;
    }
    if(pOpenglRgb1->isHidden())
    {
        pOpenglRgb1->show();
        pSearch->hide();
        if(!(isFullScreen()||isMaximized()))
        {
            if(pOpenglRgb0->isHidden())
            {
                resize(w, h);
            }
            else
            {
                resize(w*2, h);
            }
        }
    }
    pOpenglRgb1->setFrameSize(w, h, (unsigned char *)pData);
    pOpenglRgb1->update();
}


// 向指定设备发送请求数据
void MainWindow::startBoard(QString ip, int chMask)
{
    pUdpComm->req_board(ip, chMask);
}


// 若双击事件参数为2（预设逻辑）
void MainWindow::reciveDoubleClick(int opt)
{
    if(opt == 2)
    {
        reciveBoard("", 0);
        pUdpComm->brocast_request (0);
    }
}
