#include "spidermonkey_runtime.h"

#include <QByteArray>

#include <js/CompilationAndEvaluation.h>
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

} // namespace Iguana
