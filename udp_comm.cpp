#include "udp_comm.h"
#include <QDateTime>

udp_comm::udp_comm(QObject *parent) :
    QThread(parent)
{
    WSADATA wsa;
    int opt;

    // 1. 初始化互斥锁（保护线程共享变量 changeHold_flag/ip/chMask，避免线程安全问题）
    pthread_mutex_init(&changeHold_lock, nullptr);


    //2. 初始化 Winsock 网络库（Windows 特有，必须先初始化才能使用 socket）
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)// 初始化 2.2 版本（兼容主流网络功能）
    {
        qDebug("WSAStartup failed");// 初始化失败，打印日志
    }

    // 3. 创建 UDP socket（SOCK_DGRAM 表示 UDP 协议，IPPROTO_UDP 可省略）
    udp_socket = socket(AF_INET, SOCK_DGRAM, 0);

    if(udp_socket == INVALID_SOCKET)
    {
        return;
    }

    // 4. 配置 UDP socket 选项
    opt = 1;
    // 4.1 允许 socket 发送广播包（设备搜索需要广播）
    setsockopt(udp_socket, SOL_SOCKET, SO_BROADCAST, (char *)&opt, sizeof(opt));
    // 4.2 设置接收超时为 500ms（避免 recv 阻塞线程永久等待）
    opt = 500;
    setsockopt(udp_socket, SOL_SOCKET, SO_RCVTIMEO, (char *)&opt, sizeof(opt));

    // 4.3 设置接收缓冲区大小为 2MB（避免视频数据量大时缓冲区溢出）
    //opt = 1024*1024*2;
    opt = 1920*1080*3;

    // 宏功能推测：SOCKADDR_INIT(addr, family, port, ip) → 初始化地址族、端口、IP
    setsockopt(udp_socket, SOL_SOCKET, SO_RCVBUF,  (char *)&opt, sizeof(opt));


    //原有，绑定任何地址
    //SOCKADDR_INIT(brocast_addr, AF_INET, 8080, INADDR_ANY);

    // ####################### 修改后：绑定 192.168.1.111 #######################
    struct sockaddr_in local_addr;  // 定义“本地地址”结构体（存储要绑定的 IP 和端口）

    // 1. 初始化地址族（IPv4）
    local_addr.sin_family = AF_INET;

    // 2. 初始化本地端口（8080，需转换为网络字节序，用 htons() 函数）
    // 注：网络字节序是“大端序”，本地字节序可能是“小端序”，必须用 htons() 转换
    local_addr.sin_port = htons(8080);

    // 3. 初始化本地 IP（192.168.1.111，转换为网络字节序）
    // inet_addr() 函数：将点分十进制字符串 IP 转为网络字节序的 32 位整数
    local_addr.sin_addr.s_addr = inet_addr("192.168.1.111");

    // 4. 绑定 socket 到指定的“本地 IP + 端口”
    if (bind(udp_socket, (struct sockaddr *)&local_addr, sizeof(local_addr)) == SOCKET_ERROR)
    {
        closesocket(udp_socket);
        udp_socket = INVALID_SOCKET;
        qDebug("bind to port 8080 error");
    }
    qDebug("bind to port 8080 ok");

    // 6. 重新初始化广播地址（目标：所有设备，端口 8080）
    SOCKADDR_INIT(brocast_addr, AF_INET, 8080, INADDR_BROADCAST);

    qDebug("step6 重新初始化广播地址 ok");

    cacheCurr[0] = 0;
    cacheCurr[1] = 0;
    currCacheLen = 1920*1080*6;
    for(int i=0;i<CACHE_MAX_FRAME;i++)
    {
        pCacheAry[0][i] = (char *)malloc(currCacheLen);
        pCacheAry[1][i] = (char *)malloc(currCacheLen);
    }

    holdDev = 0; // 设备保活计数器（倒计时为 0 表示设备断开，通知 UI 清空）
    header = (unsigned char)rand();// 初始随机生成协议头（后续被覆盖）
    header = 0x28;// 固定协议头第 0 字节为 0x6a（自定义协议约定）
    header = header&0xfe;// 清空最低位（用于标识“请求”，应答时置 1）
    headerAck = header|0x01;// 应答包的协议头第 0 字节（请求头 + 1，标识“应答”）
    maskValue = 1;// 通道掩码（默认通道 1，暂未使用）
    rateValue = 1;// 帧率（默认 1，暂未使用）
    changeHold_flag = 0; // 切换设备/通道的标志（线程安全，需互斥锁保护）
}


/**
 * @brief udp_comm::run
 * 循环接收 UDP 数据、处理设备切换请求、调用解析函数、触发数据同步信号。
 */
void udp_comm::run()
{
    char *pChar;
    int len;

    // 1. 检查 socket 是否有效，无效则退出线程
    if(udp_socket == INVALID_SOCKET)
    {
        return;
    }

    // 2. 分配接收缓冲区（1600 字节：足够容纳“8字节协议头 + 1440字节视频数据”，避免溢出）
    pChar = (char *)malloc(1600);
    if(pChar == NULL)
    {
        return;
    }

    while(1)
    {
        // 3.1 接收 UDP 数据（阻塞，直到有数据或超时（500ms，构造函数已设置 SO_RCVTIMEO））
        // 参数：socket、接收缓冲区、缓冲区大小、0（无特殊标志）
        len = recv(udp_socket, pChar, 1600, 0);


        // 3.2 处理“设备/通道切换请求”（线程安全：用互斥锁保护共享变量）
        if(changeHold_flag)
        {
            pthread_mutex_lock(&changeHold_lock);
            changeHold_flag = 0;
            brocast_request(1);  // 发送新的视频请求（opt=1 表示“开始请求”）
            pthread_mutex_unlock(&changeHold_lock);
        }


        // 3.3 处理接收长度异常（数据过短或超时）
        if(len <= 5)
        {
            if(len <= 0)
            {
                qDebug("step3.3  定期搜索设备 ");
                brocast_search(); // 定期搜索设备，确保设备列表最新
                qDebug("step3.3  定期搜索设备 ok");
            }

            // 3.3.2 设备保活倒计时：若 holdDev>0，每次超时减 1，减到 0 表示设备断开
            if(holdDev > 0)
            {
                holdDev--;
                if(!holdDev)
                {
                    emit flushDev("", 0);
                    dstMac.clear();
                }
            }
        }

        // 3.4 数据长度正常：调用 parse() 解析数据包，返回值>0 表示解析到完整视频帧
        else if(parse((unsigned char *)pChar, len) > 0)
        {
            // 根据 saveIndex（解析函数设置）判断是哪个通道的视频帧，发送信号给 UI
            if(saveIndex == 0)
            {
                // 通道 0：发送 submitData0 信号，传递帧数据（缓存地址 + 帧长度）
                emit submitData0(pCacheAry[saveIndex][cacheSave[0]], saveLen);
            }
            else
            {
                // 通道 1：发送 submitData0 信号，传递帧数据（缓存地址 + 帧长度）
                emit submitData1(pCacheAry[saveIndex][cacheSave[1]], saveLen);
            }
            continue;
        }
    }
}

void udp_comm::brocast_search()
{
    char buffAry[6];
    qDebug("udp_comm::brocast_search() ...");

    buffAry[0] = header;

    qDebug("udp_comm::brocast_search()..." );

    memcpy(buffAry+1, "\x00\x02\x00\x01", 4);

    // 打印每个字节的16进制值
    for (int i = 0; i < 6; ++i) {
        // 转换为unsigned char避免符号扩展，然后格式化为两位16进制
        qDebug() << QString("buffAry[%1]: 0x%2").arg(i).arg(static_cast<unsigned char>(buffAry[i]), 2, 16, QLatin1Char('0')).toUpper();
    }

    sendto(udp_socket, buffAry, 5, 0, (sockaddr *)&brocast_addr, sizeof(brocast_addr));

    qDebug("udp_comm::brocast_search() ok");
}

void udp_comm::brocast_request(int opt)
{

    qDebug("udp_comm::brocast_request() ...");

    char buffAry[13];
    struct sockaddr_in dstAddr;

    // 1. 初始化目标地址：IP=changeHold_ip（外部设置的设备 IP），端口=8080
    SOCKADDR_INIT(dstAddr, AF_INET, 8080, inet_addr(changeHold_ip.toLocal8Bit().data()));


    // 2. 构造请求包（自定义协议）：
    //28 00 02 00 02 00 0A 35 00 01 02 01 01
    //   head        mac               C  F
    buffAry[0] = header;
    memcpy(buffAry+1, "\x00\x02\x00\x02", 4);
    sscanf(dstMac.toLocal8Bit().data(), "%02hhx:%02hhx:%02hhx:%02hhx:%02hhx:%02hhx",
           (unsigned char *)buffAry+5,
           (unsigned char *)buffAry+6,
           (unsigned char *)buffAry+7,
           (unsigned char *)buffAry+8,
           (unsigned char *)buffAry+9,
           (unsigned char *)buffAry+10);
    //选择通道
    buffAry[11] = changeHold_chMask;
    buffAry[12] = opt;

    qDebug("udp_comm::brocast_request()..." );
    // 打印每个字节的16进制值
    for (int i = 0; i < 13; ++i) {
        // 转换为unsigned char避免符号扩展，然后格式化为两位16进制
        qDebug() << QString("buffAry[%1]: 0x%2").arg(i).arg(static_cast<unsigned char>(buffAry[i]), 2, 16, QLatin1Char('0')).toUpper();
    }



    sendto(udp_socket, buffAry, 13, 0, (sockaddr *)&dstAddr, sizeof(dstAddr));
    cacheCot[0] = 0;
    cacheCot[1] = 0;
    if(opt == 0)
    {
        dstMac.clear();
    }
}

/**
 * @brief udp_comm::req_board
 * @param ip
 * @param chMask
 *
查询返回：
接收：
29 00 02 00 01
00 0A 35 00 01 02
C0 A8 01 0A
02


控制返回：
29 00 02 00 02
00 04 12  ->3为索引

 */
void udp_comm::req_board(QString ip, int chMask)
{
    pthread_mutex_lock(&changeHold_lock);
    changeHold_ip = ip;
    changeHold_chMask = chMask;

    // 置 1：通知 run() 线程处理请求
    changeHold_flag = 1;
    pthread_mutex_unlock(&changeHold_lock);
}

#define IMG_PACK_HEADER_LEN 8
int udp_comm::parse(unsigned char *pData, int len)
{
    if((pData[0] != headerAck)||(pData[1] != 0x00)||(pData[2] != 0x02)||(pData[3] != 0x00))
    {

        qDebug("直接拒绝了");
        return -1;
    }

    //查询应答
    if(pData[4] == 0x01)
    {
        //搜索应答
        if(len < 16)
        {
            return -1;
        }
        QString tmpMac;
        QString tmpIp;
        QString str;
        tmpMac.sprintf("%02hhX:%02hhX:%02hhX:%02hhX:%02hhX:%02hhX", pData[5], pData[6], pData[7], pData[8], pData[9], pData[10]);
        tmpIp.sprintf("%hhd.%hhd.%hhd.%hhd", pData[11], pData[12], pData[13], pData[14]);

        // 打印tmpMac和tmpIp
        qDebug() << "MAC地址:" << tmpMac;
        qDebug() << "IP地址:" << tmpIp;

        chNum   = pData[15];

        if((tmpMac != dstMac)||(tmpIp != dstIp))
        {
            dstMac = tmpMac;
            dstIp = tmpIp;
            str = tmpIp;
            emit flushDev(str, pData[15]);
        }
        holdDev = 6;
        return 0;
    }

    //控制应答
    if(pData[4] == 0x02)
    {
        //数据返回
        holdDev = 3; // 重置保活计数器（3*500ms=1.5 秒无数据则断开）
        saveLen = 0; // 初始化帧长度（解析完成后为完整帧长度）

        // 提取数据包序列号（sn）：3 字节（pData[5-7]）→ 拼接为 32 位整数
        int tmpSn = (pData[5]<<16)|(pData[6]<<8)|(pData[7]);


        // 3.1 处理新帧（序列号为 1 表示新帧的第一个包）
        if(tmpSn != cacheSn[0])  // 当前包序列号 != 通道 0 缓存的序列号 → 新帧或丢包
        {
            // 新帧的第一个包（sn=1）
            if(tmpSn == 1)
            {
                qDebug() << "当前时间（简化）：" << QDateTime::currentDateTime().toString("HH:mm:ss.zzz");
                qDebug("\r\n udp_comm::parse() 收到 sn =1 的包，新帧开始了 \r\n" );

                // 若上一帧缓存已满（>=3000 字节，足够容纳完整帧），标记为“可发送”

                if(cacheCot[0] >= 3000)
                {
                    cacheSave[0] = cacheCurr[0];    // 保存上一帧的缓存索引（供 UI 读取）
                    cacheCurr[0] = (cacheCurr[0]+1)%CACHE_MAX_FRAME;// 切换到下一缓存帧（避免覆盖）
                    saveLen = cacheCot[0];// 记录上一帧的完整长度
                    saveIndex = 0;// 标记是通道 0 的帧
                }
                cacheSn[0] = 1;// 重置通道 0 的序列号（新帧从 1 开始）
                cacheCot[0] = 0;// 重置通道 0 的缓存字节数（新帧从头开始存）
            }
             // 序列号不是 1，且与当前缓存序列号不匹配 → 丢包，放弃当前帧
            else
            {
                cacheSn[0] = 1;
                cacheCot[0] = 0;
                return -5;
            }
        }

        // 3.2 检查缓存是否溢出（当前包数据 + 已缓存数据 > 单帧缓存大小）
        if((cacheCot[0]+len-IMG_PACK_HEADER_LEN) > currCacheLen)
        {
            cacheSn[0] = 1;
            cacheCot[0] = 0;
            return -4;
        }
        // 3.3 保存视频数据到缓存（跳过 8 字节协议头，只存实际数据）
        memcpy(pCacheAry[0][cacheCurr[0]]+cacheCot[0],// 缓存目标地址（当前缓存+已存长度）
                pData+IMG_PACK_HEADER_LEN,// 源数据（跳过协议头）
                len-IMG_PACK_HEADER_LEN // 数据长度（总长度-协议头长度）
                );

        cacheCot[0] += len-IMG_PACK_HEADER_LEN;// 更新已缓存字节数
        cacheSn[0]++;// 更新序列号（下一包序列号+1）
        return saveLen;
    }

    //包类型 3：通道 1 视频数据（pData[4] == 0x03）→ 逻辑与通道 0 完全一致，仅通道索引不同
    if(pData[4] == 0x03)
    {
        //数据返回
        holdDev = 3;
        saveLen = 0;
        int tmpSn = (pData[5]<<16)|(pData[6]<<8)|(pData[7]);
//        int checksum = (pData[8]<<24)|(pData[9]<<16)|(pData[10]<<8)|(pData[11]);
//        int tmpsum = 0;
//        for(int i=12;i<len;i++)
//        {
//            tmpsum += pData[i];
//        }
//        if(checksum != tmpsum)
//        {
//            //qDebug("pack error:%d != %d", checksum, tmpsum);
//            sleep(1);
//            printf("===============%d != %d===================\n\n", tmpsum, checksum);
//            for(int row=0;row<20;row++)
//            {
//                for(int col=0;col<20;col++)
//                {
//                    printf("0x%02hhx%02hhx%02hhx ", pData[12+(row*20+col)*3], pData[13+(row*20+col)*3], pData[14+(row*20+col)*3]);
//                }
//                printf("\n");
//            }
//            printf("++++++++++++++++++++++++++++++++++\n\n");
//            sleep(1);
//        }
        if(tmpSn != cacheSn[1])
        {
            if(tmpSn == 1)
            {
                if(cacheCot[1] >= 3000)
                {
                    cacheSave[1] = cacheCurr[1];
                    cacheCurr[1] = (cacheCurr[1]+1)%CACHE_MAX_FRAME;
                    saveLen = cacheCot[1];
                    saveIndex = 1;
                }
                cacheSn[1] = 1;
                cacheCot[1] = 0;
            }
            else
            {
                cacheSn[1] = 1;
                cacheCot[1] = 0;
                return -5;
            }
        }
        if((cacheCot[1]+len-IMG_PACK_HEADER_LEN) > currCacheLen)
        {
            cacheSn[1] = 1;
            cacheCot[1] = 0;
            return -4;
        }
        memcpy(pCacheAry[1][cacheCurr[1]]+cacheCot[1], pData+IMG_PACK_HEADER_LEN, len-IMG_PACK_HEADER_LEN);
        cacheCot[1] += len-IMG_PACK_HEADER_LEN;
        cacheSn[1]++;
        return saveLen;
    }
    return -3;
}

bool udp_comm::initOk()
{
    if(udp_socket == INVALID_SOCKET)
    {
        return false;
    }
    else
    {
        return true;
    }
}
