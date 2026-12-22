#include "spidermonkey_runtime.h"

#include <QTest>

class SpiderMonkeyRuntimeTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void evaluatesPrimitiveValues();
    void preservesGlobalStateBetweenEvaluations();
    void reportsExceptionsAndRecovers();
    void isolatesSeparateRuntimes();
};

void SpiderMonkeyRuntimeTest::evaluatesPrimitiveValues()
{
    Iguana::SpiderMonkeyRuntime runtime;
    QVERIFY(runtime.isValid());

    QString error;
    QCOMPARE(runtime.evaluateToVariant(QStringLiteral("6 * 7"), QString(), &error).toInt(), 42);
    QVERIFY2(error.isEmpty(), qPrintable(error));

    QCOMPARE(runtime.evaluateToVariant(QStringLiteral("'iguana'"), QString(), &error).toString(),
             QStringLiteral("iguana"));
    QVERIFY2(error.isEmpty(), qPrintable(error));

    QCOMPARE(runtime.evaluateToVariant(QStringLiteral("true"), QString(), &error).toBool(), true);
    QVERIFY2(error.isEmpty(), qPrintable(error));

    QCOMPARE(runtime.evaluateToVariant(QStringLiteral("1.25 + 1.5"), QString(), &error).toDouble(),
             2.75);
    QVERIFY2(error.isEmpty(), qPrintable(error));
}

void SpiderMonkeyRuntimeTest::preservesGlobalStateBetweenEvaluations()
{
    Iguana::SpiderMonkeyRuntime runtime;
    QVERIFY(runtime.isValid());

    QString error;
    runtime.evaluateToVariant(QStringLiteral("var iguanaCounter = 40;"), QString(), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));

    QCOMPARE(runtime.evaluateToVariant(QStringLiteral("++iguanaCounter"), QString(), &error).toInt(),
             41);
    QVERIFY2(error.isEmpty(), qPrintable(error));
}

void SpiderMonkeyRuntimeTest::reportsExceptionsAndRecovers()
{
    Iguana::SpiderMonkeyRuntime runtime;
    QVERIFY(runtime.isValid());

    QString error;
    runtime.evaluateToVariant(QStringLiteral("throw new Error('runtime-test-error')"),
                              QStringLiteral("exception-test.js"), &error);
    QVERIFY(error.contains(QStringLiteral("runtime-test-error")));

    error.clear();
    QCOMPARE(runtime.evaluateToVariant(QStringLiteral("21 * 2"), QString(), &error).toInt(), 42);
    QVERIFY2(error.isEmpty(), qPrintable(error));
}

void SpiderMonkeyRuntimeTest::isolatesSeparateRuntimes()
{
    Iguana::SpiderMonkeyRuntime first;
    Iguana::SpiderMonkeyRuntime second;
    QVERIFY(first.isValid());
    QVERIFY(second.isValid());

    QString error;
    first.evaluateToVariant(QStringLiteral("var privateValue = 17;"), QString(), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));

    second.evaluateToVariant(QStringLiteral("typeof privateValue"), QString(), &error);
    QVERIFY2(error.isEmpty(), qPrintable(error));
    QCOMPARE(second.evaluateToVariant(QStringLiteral("typeof privateValue")).toString(),
             QStringLiteral("undefined"));
}

QTEST_GUILESS_MAIN(SpiderMonkeyRuntimeTest)

#include "spidermonkeyruntimetest.moc"
