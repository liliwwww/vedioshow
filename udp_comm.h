#ifndef UDP_COMM_H
#define UDP_COMM_H

#include <QThread>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <qthread.h>
#include <qdebug.h>

#define POS_NETXY_HEADER    0
#define POS_NETXY_COMM      1
#define CACHE_MAX_FRAME     4
class udp_comm : public QThread
{
    Q_OBJECT

public:
    udp_comm(QObject *parent = 0);
    void run(void);
    void brocast_search(void);
    void brocast_request(int);
    void req_board(QString ip, int chMask);
    int parse(unsigned char *pData, int len);
    bool initOk(void);
    int maskValue;
    int rateValue;

private:
    SOCKET udp_socket;
    int chNum;  //通道数量

    unsigned char header;
    unsigned char headerAck;
    char *pCacheAry[2][CACHE_MAX_FRAME];
    int cacheCurr[2];
    int cacheSave[2];
    int saveLen;
    int saveIndex;
    int currCacheLen;
    int cacheCot[2];
    int cacheSn[2];
    QString dstIp;
    QString dstMac;
    int holdDev;
    pthread_mutex_t changeHold_lock;
    QString changeHold_ip;
    int changeHold_chMask;
    int changeHold_flag;

    struct sockaddr_in brocast_addr;

Q_SIGNALS:
    void submitData0(const char *, int);
    void submitData1(const char *, int);
    void flushDev(QString, int);
};

#define SOCKADDR_INIT(socketaddr,family,port,addr) \
    socketaddr.sin_family = family;    \
    socketaddr.sin_port = htons(port);   \
    socketaddr.sin_addr.s_addr = addr;    \
    socketaddr.sin_zero[0] = 0;    \
    socketaddr.sin_zero[1] = 0;    \
    socketaddr.sin_zero[2] = 0;    \
    socketaddr.sin_zero[3] = 0;    \
    socketaddr.sin_zero[4] = 0;    \
    socketaddr.sin_zero[5] = 0;    \
    socketaddr.sin_zero[6] = 0;    \
    socketaddr.sin_zero[7] = 0

#endif // UDP_COMM_H
