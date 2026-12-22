#include "spidermonkey_runtime.h"

#include <QByteArray>

#include <js/CompilationAndEvaluation.h>
#include <js/CharacterEncoding.h>
#include <js/Conversions.h>
#include <js/Exception.h>
#include <js/Context.h>
#include <js/GlobalObject.h>
#include <js/Initialization.h>
#include <js/Realm.h>
#include <js/SourceText.h>

namespace {

const JSClass IguanaGlobalClass = {
    "IguanaGlobal",
    JSCLASS_GLOBAL_FLAGS,
    &JS::DefaultGlobalClassOps
};

bool initializeSpiderMonkey()
{
    static const bool initialized = JS_Init();
    return initialized;
}

} // namespace

namespace Iguana {

SpiderMonkeyRuntime::SpiderMonkeyRuntime()
    : m_context(nullptr)
    , m_global()
{
    if (!initializeSpiderMonkey()) {
        return;
    }

    m_context = JS_NewContext(32 * 1024 * 1024);
    if (!m_context) {
        return;
    }

    JS::RealmOptions options;
    JSObject *global = JS_NewGlobalObject(m_context, &IguanaGlobalClass,
                                          nullptr, JS::FireOnNewGlobalHook,
                                          options);
    if (!global) {
        JS_DestroyContext(m_context);
        m_context = nullptr;
        return;
    }

    m_global.init(m_context, global);
    JSAutoRealm realm(m_context, global);
    if (!JS::InitRealmStandardClasses(m_context)) {
        m_global.reset();
        JS_DestroyContext(m_context);
        m_context = nullptr;
    }
}

SpiderMonkeyRuntime::~SpiderMonkeyRuntime()
{
    if (m_context) {
        m_global.reset();
        JS_DestroyContext(m_context);
    }
}

bool SpiderMonkeyRuntime::evaluate(const QString &source, const QString &filename)
{
    if (!isValid()) {
        return false;
    }

    const QByteArray utf8 = source.toUtf8();
    JS::CompileOptions options(m_context);
    const QByteArray fileName = filename.toUtf8();
    options.setFileAndLine(filename.isEmpty() ? "<iguana>" : fileName.constData(), 1);

    JS::SourceText<mozilla::Utf8Unit> text;
    if (!text.init(m_context,
                   reinterpret_cast<const mozilla::Utf8Unit *>(utf8.constData()),
                   static_cast<size_t>(utf8.size()),
                   JS::SourceOwnership::Borrowed)) {
        return false;
    }

    JSAutoRealm realm(m_context, m_global);
    JS::RootedValue result(m_context);
    return JS::Evaluate(m_context, options, text, &result);
}

QVariant SpiderMonkeyRuntime::evaluateToVariant(const QString &source,
                                                const QString &filename,
                                                QString *error)
{
    if (error) {
        error->clear();
    }
    if (!isValid()) {
        if (error) {
            *error = QStringLiteral("SpiderMonkey runtime is not initialized");
        }
        return QVariant();
    }

    const QByteArray utf8 = source.toUtf8();
    const QByteArray fileName = filename.toUtf8();
    JS::CompileOptions options(m_context);
    options.setFileAndLine(filename.isEmpty() ? "<iguana>" : fileName.constData(), 1);

    JS::SourceText<mozilla::Utf8Unit> text;
    if (!text.init(m_context,
                   reinterpret_cast<const mozilla::Utf8Unit *>(utf8.constData()),
                   static_cast<size_t>(utf8.size()),
                   JS::SourceOwnership::Borrowed)) {
        if (error) {
            *error = QStringLiteral("Unable to prepare JavaScript source");
        }
        return QVariant();
    }

    JSAutoRealm realm(m_context, m_global);
    JS::RootedValue result(m_context);
    if (!JS::Evaluate(m_context, options, text, &result)) {
        if (error) {
            JS::RootedValue exception(m_context);
            if (JS_GetPendingException(m_context, &exception)) {
                JS_ClearPendingException(m_context);
                JS::RootedString message(m_context, JS::ToString(m_context, exception));
                if (message) {
                    JS::UniqueChars encoded = JS_EncodeStringToUTF8(m_context, message);
                    if (encoded) {
                        *error = QString::fromUtf8(encoded.get());
                    }
                }
            }
            if (error->isEmpty()) {
                *error = QStringLiteral("JavaScript execution failed");
            }
        } else {
            JS_ClearPendingException(m_context);
        }
        return QVariant();
    }

    if (result.isUndefined() || result.isNull()) {
        return QVariant();
    }
    if (result.isBoolean()) {
        return QVariant(result.toBoolean());
    }
    if (result.isInt32()) {
        return QVariant(result.toInt32());
    }
    if (result.isDouble()) {
        return QVariant(result.toDouble());
    }
    if (result.isString()) {
        JS::RootedString value(m_context, result.toString());
        JS::UniqueChars encoded = JS_EncodeStringToUTF8(m_context, value);
        if (encoded) {
            return QVariant(QString::fromUtf8(encoded.get()));
        }
    }

    JS::RootedString value(m_context, JS::ToString(m_context, result));
    if (value) {
        JS::UniqueChars encoded = JS_EncodeStringToUTF8(m_context, value);
        if (encoded) {
            return QVariant(QString::fromUtf8(encoded.get()));
        }
    }

    if (error) {
        *error = QStringLiteral("Unable to convert JavaScript result");
    }
    JS_ClearPendingException(m_context);
    return QVariant();
}

} // namespace Iguana
