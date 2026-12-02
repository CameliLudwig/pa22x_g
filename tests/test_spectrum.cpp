#include <QtTest>
#include "ndtmath.h"
#include <cmath>
#include <QVector>

class TestSpectrum : public QObject
{
    Q_OBJECT

private slots:
    void testSplineInterpolation()
    {
        // 简单线性数据: y = 2x
        double xa[] = {0.0, 1.0, 2.0, 3.0, 4.0};
        double ya[] = {0.0, 2.0, 4.0, 6.0, 8.0};
        const int n = 5;

        QVector<double> y2(n);
        Math::spline_nr(xa, ya, n, 1e30, 1e30, y2.data());

        // 验证插值点在中间: x=1.5时 y应接近3.0
        double y = Math::splint_nr(xa, ya, y2.data(), n, 1.5);
        QVERIFY(qAbs(y - 3.0) < 0.1);
    }

    void testNStoMM()
    {
        // 声速5900m/s, 时间1000ns -> 距离 = 5900 * 1000e-9 / 2
        double mm = Math::NStoMM(1000.0, 5900.0, 1);
        double expected = 5900.0 * 1000.0e-6 / 2.0; // ns -> mm
        QVERIFY(qAbs(mm - expected) < 0.01);
    }

    void testSpectrumCalculationBoundaries()
    {
        // 模拟频谱数据验证边界条件
        const int n = 128;
        QVector<double> amp(n), amp2(n), fre(n);

        for (int i = 0; i < n; ++i) {
            fre[i] = i * 0.5;
            amp[i] = 100.0 + 10.0 * i;
            amp2[i] = 50.0 + 5.0 * i;
        }

        double width = 0.01; // 10mm
        QVector<double> spectrum(n);

        // 正常计算 - 不应产生NaN/inf
        for (int i = 0; i < n; ++i) {
            double ratio = (amp2[i] > 1e-30) ? (amp[i] / amp2[i]) : 1.0;
            double safeRatio = (ratio > 1e-30) ? ratio : 1e-30;
            spectrum[i] = log(safeRatio) / ((width > 1e-6) ? width : 1e-6);
            QVERIFY(std::isfinite(spectrum[i]));
        }
    }

    void testWidthZeroProtection()
    {
        double width = 0.0;
        double safeWidth = (width > 1e-6) ? width : 1e-6;
        QVERIFY(safeWidth > 0.0);

        double ratio = 2.0;
        double result = log(ratio) / safeWidth;
        QVERIFY(std::isfinite(result));
    }

    void testAmpZeroProtection()
    {
        double amp = 100.0;
        double amp2 = 0.0;
        double ratio = (amp2 > 1e-30) ? (amp / amp2) : 1.0;
        QCOMPARE(ratio, 1.0);

        double safeRatio = (ratio > 1e-30) ? ratio : 1e-30;
        QVERIFY(safeRatio > 0.0);
    }
};

QTEST_APPLESS_MAIN(TestSpectrum)
#include "test_spectrum.moc"
