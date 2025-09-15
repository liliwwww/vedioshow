#include "search.h"

search::search(QWidget *parent) :
    QFrame(parent)
{
    QHBoxLayout *pLayout = new QHBoxLayout(this);
    QLabel *pSearchLabel = new QLabel;
    QMovie *movie = new QMovie(":/pic/timg.gif");
    pBoardList = new boardlist;

    pLayout->setMargin(0);
    pLayout->setSpacing(0);

    QHBoxLayout *pSubLayout = new QHBoxLayout(pSearchLabel);

    pSearchLabel->setAlignment(Qt::AlignRight|Qt::AlignTop);
    pSearchLabel->setMovie(movie);
    movie->start();
    pLayout->addWidget(pSearchLabel);
    pSubLayout->addWidget(pBoardList);
    setStyleSheet("background:#000;color:#fff;");
}

boardlist::boardlist(QWidget *parent) :
    QFrame(parent)
{
    QVBoxLayout *pLayout = new QVBoxLayout(this);
    pLayout->setSpacing(4);
    QFrame *pFrame = new QFrame;
    pLayout->addWidget(pFrame, 0, 0);
    pSubLayout = new QGridLayout(pFrame);
    pSubLayout->setHorizontalSpacing(0);
    pSubLayout->setVerticalSpacing(6);
    pSubLayout->setColumnStretch(1, 1);
    stylebutton *pVideoPlay = new stylebutton;
    pVideoPlay->setText("播放");
    pLayout->addWidget(pVideoPlay, 0, Qt::AlignRight);
    setMinimumSize(200, 300);
    setMaximumSize(200, 300);
    pFrame->setStyleSheet("QFrame{background:#222;border:1px solid #333;}");
    setStyleSheet("QWidget{background:#444;border:1px solid #222;}");
    QObject::connect(pVideoPlay, SIGNAL(clicked()), this, SLOT(playbut_click()));
}

int boardlist::addVideoSrc(QString name)
{
    int index;

    index = pSubLayout->rowCount()-1;
    pSubLayout->setRowStretch(index, 0);
    pSubLayout->setRowStretch(index+1, 1);

    checkboxbut *pCheckBoxBut = new checkboxbut;
    pSubLayout->addWidget(pCheckBoxBut, index, 0, 1, 1, Qt::AlignRight);

    QLabel *pLabel = new QLabel;
    pLabel->setText(name);
    pLabel->setStyleSheet("color:white;border:none;");
    pSubLayout->addWidget(pLabel, index, 1, 1, 1, Qt::AlignLeft);

    QObject::connect(pCheckBoxBut, SIGNAL(clicked()), this, SLOT(checkbox_click()));
    return 0;
}

int boardlist::clearVideoSrc()
{
    QLayoutItem *pItem;
    QLabel *pLabel;
    QPushButton *pBut;

    for(int i=0;i<pSubLayout->rowCount()-1;i++)
    {
        pItem = pSubLayout->itemAtPosition(i, 0);
        if((!pItem) || pItem->isEmpty())
        {
            continue;
        }
        pBut = qobject_cast<QPushButton *>(pItem->widget());
        pItem = pSubLayout->itemAtPosition(i, 1);
        if((!pItem) || pItem->isEmpty())
        {
            continue;
        }
        pLabel = qobject_cast<QLabel *>(pItem->widget());
        pBut->deleteLater();
        pLabel->deleteLater();
    }
    return 0;
}

void boardlist::checkbox_click()
{
    checkboxbut *pBut = qobject_cast<checkboxbut *>(sender());
    if(pBut->isFlat() == true)
    {
        pBut->setFlat(false);
    }
    else
    {
        pBut->setFlat(true);
    }
    pBut->setStyleSheet(pBut->styleSheet());
}

void boardlist::playbut_click()
{
    QLayoutItem *pItem;
    QLabel *pLabel;
    QPushButton *pBut;
    QString dst;
    int chMask = 0;

    for(int i=0;i<pSubLayout->rowCount()-1;i++)
    {
        pItem = pSubLayout->itemAtPosition(i, 0);
        if((!pItem) || pItem->isEmpty())
        {
            continue;
        }
        pBut = qobject_cast<QPushButton *>(pItem->widget());
        pItem = pSubLayout->itemAtPosition(i, 1);
        if((!pItem) || pItem->isEmpty())
        {
            continue;
        }
        pLabel = qobject_cast<QLabel *>(pItem->widget());
        if(!pBut->isFlat())
        {
            int index = pLabel->text().indexOf("CH");
            if(dst.length() <= 0)
            {
                dst = pLabel->text().left(index-1);
                chMask  = 1<<(pLabel->text().right(1).toInt()-1);
            }
            else if(dst == pLabel->text().left(index-1))
            {
                chMask |= 1<<(pLabel->text().right(1).toInt()-1);
            }
        }
    }
    if(dst.length()>0)
    {
        emit start_recJpg(dst, chMask);
    }
}

checkboxbut::checkboxbut(QWidget *parent) :
    QPushButton(parent)
{
    setStyleSheet("QPushButton{"
                  "background-position:left center;"
                  "background-repeat:no-repeat;"
                  "background-color:rgba(0, 0, 0, 0);"
                  "text-align:right; color:#aaa;"
                  "outline:0px;"
                  "border:none;"
                  "min-width:16px;}"
                  "checkboxbut[flat=false]{background-image: url("
                  ":/pic/check_box_21.png);}"
                  "checkboxbut[flat=true]{background-image: url("
                  ":/pic/check_box_11.png);}"
                  "checkboxbut:hover[flat=false]{background-image: url("
                  ":/pic/check_box_22.png);}"
                  "checkboxbut:hover[flat=true]{background-image: url("
                  ":/pic/check_box_12.png);}"
                  "checkboxbut:focus[flat=false]{background-image: url("
                  ":/pic/check_box_23.png);}"
                  "checkboxbut:focus[flat=true]{background-image: url("
                  ":/pic/check_box_13.png);}");
    setFocusPolicy(Qt::NoFocus);
}

stylebutton::stylebutton(QWidget *parent)
    :QPushButton(parent)
{
    setStyleSheet("stylebutton{"
                  "max-width:60px;"
                  "border:1px solid black;"
                  "border-right:1px solid #6a6a6a;"
                  "border-bottom:1px solid #6a6a6a;"
                  "outline:none;"
                  "color:#aaa;"
                  "padding:5px;"
                  "padding-left:15px;"
                  "padding-right:15px;"
                  "background-color:qlineargradient(spread:reflect,"
                  "x1:0.5, y1:0, x2:0.5, y2:1,"
                  "stop:0.0 rgba(50,50,50,255),"
                  "stop:0.5 rgba(56,56,56,255),"
                  "stop:1 rgba(60,60,60,255));}"
                  "stylebutton:hover{"
                  "color:#fff;"
                  "background-color:qlineargradient(spread:reflect,"
                  "x1:0.5, y1:0, x2:0.5, y2:1,"
                  "stop:0.0 rgba(80,80,80,255),"
                  "stop:0.5 rgba(64,64,64,255),"
                  "stop:1 rgba(80,80,80,255));}"
                  "stylebutton:pressed{"
                  "color:#fff;"
                  "background-color:qlineargradient(spread:reflect,"
                  "x1:0.5, y1:0, x2:0.5, y2:1,"
                  "stop:0.0 rgba(90,90,90,255),"
                  "stop:0.5 rgba(74,74,74,255),"
                  "stop:1 rgba(90,90,90,255));}"
                  );
    QHBoxLayout *pLayout = new QHBoxLayout(this);
    QWidget *pWidget = new QWidget;
    pWidget->setStyleSheet("border:1px solid #6a6a6a;"
                           "border-right:1px solid black;"
                           "border-bottom:1px solid black;"
                           "background-color:rgba(0,0,0,0);");
    pLayout->setMargin(1);
    pLayout->setSpacing(0);
    pLayout->addWidget(pWidget);
}
