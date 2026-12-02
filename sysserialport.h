#ifndef SYSSERIALPORT_H
#define SYSSERIALPORT_H
#include <QSerialPort>
#include <QDebug>
#include <QString>
#include <QObject>
#include <QFile>
#include "DAM3000M.h"
#include <QMutex>
#include "QDir"

class SYSserialport : public QObject
{
    Q_OBJECT
public:
    SYSserialport(double spb_histime, int spb_time);
    ~SYSserialport();
    void Check(double outputCurrent, bool filterEnabled = true);
    void setHistoryTime(double value);
    void setDetectionInterval(int value);
    USHORT differentialOperation(USHORT val);
    void InitSerial();
    void CloseSerial();
    void ClearSeria();

signals:
    void toerror(QString error);
    void UpdateSerialData(QByteArray data);

public slots:
    void SendSerialData(QString data);
    void ReceviceSerialData();
private:
    QSerialPort *mSerial;
    QMutex mSerialMutex;  // 创建一个互斥锁
    //IO处理粘包的帧头和帧长
    QByteArray  m_FrameHead;
    int m_Recv_Length = 0;
    QByteArray  m_rxBuffer;  // 接收缓冲区(替代static局部变量)
    double spb_histime_ = 0.0;
    int spb_time_ = 0;
    USHORT lastUvalue_ = 0;
    bool hasPositiveCurrent_ = false;
};

#endif // SYSSERIALPORT_H
