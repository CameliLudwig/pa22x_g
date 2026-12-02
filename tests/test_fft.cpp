#include <QtTest>
#include "fft.h"

class TestFft : public QObject
{
    Q_OBJECT

private slots:
    void testIsPowerOfTwo_data()
    {
        QTest::addColumn<int>("input");
        QTest::addColumn<bool>("expected");

        QTest::newRow("zero")  << 0 << false;
        QTest::newRow("one")   << 1 << false;
        QTest::newRow("two")   << 2 << true;
        QTest::newRow("three") << 3 << false;
        QTest::newRow("four")  << 4 << true;
        QTest::newRow("eight") << 8 << true;
        QTest::newRow("1024")  << 1024 << true;
        QTest::newRow("1080")  << 1080 << false;
    }

    void testIsPowerOfTwo()
    {
        QFETCH(int, input);
        QFETCH(bool, expected);

        fft f;
        QCOMPARE(f.is_power_of_two(input), expected);
    }

    void testGetComputationLayers()
    {
        fft f;
        QCOMPARE(f.get_computation_layers(2), 1);
        QCOMPARE(f.get_computation_layers(4), 2);
        QCOMPARE(f.get_computation_layers(8), 3);
        QCOMPARE(f.get_computation_layers(16), 4);
        QCOMPARE(f.get_computation_layers(1024), 10);
        // 输入0应返回-1 (非2的幂)
        QCOMPARE(f.get_computation_layers(3), -1);
    }

    void testFftIfftRoundtrip()
    {
        fft f;

        // 构造已知信号: 直流 + 1 个正弦
        const int N = 256;
        QVector<Complex> inVec(N);
        for (int i = 0; i < N; ++i) {
            inVec[i].rl = 10.0 + 5.0 * qCos(2.0 * M_PI * 4.0 * i / N);
            inVec[i].im = 0.0;
        }

        QVector<Complex> outVec(N);
        bool ok = f.fft1(inVec, N, outVec);
        QVERIFY(ok);

        // 验证直流分量 (频率0)
        double dcMagnitude = qSqrt(outVec[0].rl * outVec[0].rl + outVec[0].im * outVec[0].im);
        QVERIFY(dcMagnitude > 1000.0); // 直流分量应很大

        // IFFT 还原
        QVector<Complex> recovered(N);
        ok = f.ifft(outVec, recovered);
        QVERIFY(ok);

        // 验证还原精度 (允许1e-6的相对误差)
        for (int i = 0; i < N; ++i) {
            QVERIFY(qAbs(recovered[i].rl - inVec[i].rl) < 1e-6);
        }
    }

    void testFftLengthNotPowerOfTwo()
    {
        fft f;
        QVector<Complex> inVec(100);
        QVector<Complex> outVec(100);
        bool ok = f.fft1(inVec, 100, outVec);
        QVERIFY(!ok); // 100不是2的幂, 应返回false
    }

    void testFftEmpty()
    {
        fft f;
        QVector<Complex> inVec;
        QVector<Complex> outVec(10);
        bool ok = f.fft1(inVec, 0, outVec);
        QVERIFY(!ok);
    }
};

QTEST_APPLESS_MAIN(TestFft)
#include "test_fft.moc"
