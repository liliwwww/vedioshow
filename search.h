#ifndef SEARCH_H
#define SEARCH_H

#include <QtWidgets>

class checkboxbut : public QPushButton
{
    Q_OBJECT
public:
    explicit checkboxbut(QWidget *parent = 0);
};

class stylebutton : public QPushButton
{
    Q_OBJECT

public:
    stylebutton(QWidget *parent = 0);
};

class boardlist : public QFrame
{
    Q_OBJECT
public:
    explicit boardlist(QWidget *parent = 0);
    int addVideoSrc(QString name);
    int clearVideoSrc();

private:
    QGridLayout *pSubLayout;

signals:
    void start_recJpg(QString ip, int chMask);

public slots:
    void checkbox_click();
    void playbut_click();
};

class search : public QFrame
{
    Q_OBJECT
public:
    explicit search(QWidget *parent = 0);
    boardlist *pBoardList;

signals:

public slots:
};

#endif // SEARCH_H
