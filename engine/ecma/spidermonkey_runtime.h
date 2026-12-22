/*
 * SpiderMonkey runtime owned by an Iguana scripting context.
 * The KHTML DOM and generated binding layer remain engine-owned.
 */
#ifndef IGUANA_SPIDERMONKEY_RUNTIME_H
#define IGUANA_SPIDERMONKEY_RUNTIME_H

#include <QString>
#include <QVariant>
#include <memory>

#include <js/RootingAPI.h>

struct JSContext;

namespace JS { class RealmOptions; }

namespace Iguana {

class SpiderMonkeyRuntime
{
public:
    SpiderMonkeyRuntime();
    ~SpiderMonkeyRuntime();

    SpiderMonkeyRuntime(const SpiderMonkeyRuntime &) = delete;
    SpiderMonkeyRuntime &operator=(const SpiderMonkeyRuntime &) = delete;

    bool isValid() const { return m_context && m_global; }
    bool evaluate(const QString &source, const QString &filename = QString());
    QVariant evaluateToVariant(const QString &source,
                               const QString &filename = QString(),
                               QString *error = nullptr);

private:
    JSContext *m_context;
    JS::PersistentRootedObject m_global;
};

} // namespace Iguana

#endif
