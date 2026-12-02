#include <QtTest>
#include "inversion.h"
#include <cmath>

class TestInversion : public QObject
{
    Q_OBJECT

private:
    inversion* createInversion(const QString& workDir)
    {
        return new inversion(workDir);
    }

private slots:
    void testUniform1NormalCase()
    {
        double input[] = {1.0, 2.0, 3.0, 4.0};
        double output[4] = {0};
        inversion inv(".");
        inv.Uniform1(input, output, 4);

        double sum = 0;
        for (int i = 0; i < 4; ++i) sum += output[i];
        QVERIFY(qAbs(sum - 1.0) < 1e-10);
        QVERIFY(qAbs(output[0] - 0.1) < 1e-10);
        QVERIFY(qAbs(output[1] - 0.2) < 1e-10);
    }

    void testUniform1AllZeros()
    {
        double input[] = {0.0, 0.0, 0.0, 0.0};
        double output[4] = {1.0, 1.0, 1.0, 1.0};
        inversion inv(".");
        inv.Uniform1(input, output, 4);

        // 不应崩溃, 应返回全零
        double sum = 0;
        for (int i = 0; i < 4; ++i) sum += output[i];
        QVERIFY(qAbs(sum) < 1e-10);
    }

    void testNormal()
    {
        double xin[] = {2.0, 4.0, 6.0, 8.0};
        inversion inv(".");
        inv.normal(xin, 4);

        double sum = 0;
        for (int i = 0; i < 4; ++i) sum += xin[i];
        QVERIFY(qAbs(sum - 1.0) < 1e-10);
    }

    void testNormalAllZeros()
    {
        double xin[] = {0.0, 0.0, 0.0};
        inversion inv(".");
        inv.normal(xin, 3);

        // 全零输入不应修改
        QCOMPARE(xin[0], 0.0);
        QCOMPARE(xin[1], 0.0);
        QCOMPARE(xin[2], 0.0);
    }

    void testParticleInfo2Basic()
    {
        double diameter[] = {1.0, 2.0, 3.0};
        double distribution[] = {0.2, 0.5, 0.3};
        double d21 = 0, d32 = 0, d43 = 0;

        inversion inv(".");
        inv.ParticleInfo2(diameter, distribution, 3, &d21, &d32, &d43);

        // 验证计算出的特征尺寸为正
        QVERIFY(d21 > 0.0);
        QVERIFY(d32 > 0.0);
        QVERIFY(d43 > 0.0);
        // D43 >= D32 >= D21 (对于正分布)
        QVERIFY(d43 >= d32);
        QVERIFY(d32 >= d21);
    }

    void testParticleInfo2AllZeroDistribution()
    {
        double diameter[] = {1.0, 2.0, 3.0};
        double distribution[] = {0.0, 0.0, 0.0};
        double d21 = -1, d32 = -1, d43 = -1;

        inversion inv(".");
        inv.ParticleInfo2(diameter, distribution, 3, &d21, &d32, &d43);

        // 全零分布不应崩溃, 结果应为0
        QCOMPARE(d21, 0.0);
        QCOMPARE(d32, 0.0);
        QCOMPARE(d43, 0.0);
    }

    void testRR()
    {
        inversion inv(".");
        double result = inv.RR(1.0, 2.0, 3.0);
        QVERIFY(std::isfinite(result));
        QVERIFY(result >= 0.0);
    }
};

QTEST_APPLESS_MAIN(TestInversion)
#include "test_inversion.moc"
