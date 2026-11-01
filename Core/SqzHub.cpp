#include "SqzHub.h"
#include <QWriteLocker>   // 显式包含
#include <QThread>
#include <QCoreApplication>
#include <QTimer>
#include "SqzService.h"
#include "SqzQuick.h"
#include "SqzWidget.h"
#include "SqzMainWindow.h"
namespace Sqz {
QString         SqzHub::s_prefix;
QReadWriteLock  SqzHub::s_prefixLock;

namespace {
void fillDefaultDeleters(Sqz::ClassMeta& meta, std::function<void(void*)> userDeleter)
{
    if (userDeleter) {
        meta.deleter          = userDeleter;
        meta.immediateDeleter = std::move(userDeleter);
    } else {
        meta.deleter          = [](void* p){ static_cast<QObject*>(p)->deleteLater(); };
        meta.immediateDeleter = [](void* p){ delete static_cast<QObject*>(p); };
    }
}
}


SqzHub::SqzHub(QObject *parent) : QObject(parent)
{

}

SqzHub::~SqzHub()
{
    CloseAll();
}

ClassMeta SqzHub::getMetaForClass(const QString &fullname) const
{
    QReadLocker locker(&GetFactoryLock());
    return m_classTable.value(fullname, ClassMeta{});   // 未注册返回空 meta
}
bool SqzHub::IsAsyncService(const QString &ClassName) const
{
    const QString fullname = maybeAddThreadPrefix(ClassName);
    QReadLocker locker(&GetFactoryLock());
    return m_serviceThreads.contains(fullname);
}

void SqzHub::invokeOnClose(QObject *obj)
{
    if (!obj) return;
    auto call = [obj]() {
        if (auto* v = qobject_cast<SqzWidget*>(obj))         v->onClose();
        else if (auto* s = qobject_cast<SqzService*>(obj))   s->onClose();
        else if (auto* q = qobject_cast<SqzQuick*>(obj))     q->onClose();
        else if (auto* m = qobject_cast<SqzMainWindow*>(obj)) m->onClose();
    };
    if (QThread::currentThread() == obj->thread()) {
        call();                                  // 同线程：直接调用，避免死锁
    } else {
        QMetaObject::invokeMethod(obj, call, Qt::BlockingQueuedConnection);
    }
}


void SqzHub::destroyAsync(const QString &fullname, QThread *thread, QObject *obj, const ClassMeta &meta)
{
    // ---- 分支 A：无线程信息（同步对象 / 兜底） ----
    if (!thread) {
        invokeOnClose(obj);
        if (obj) {
            if (meta.immediateDeleter) meta.immediateDeleter(obj);
            else SafeDelete(obj, meta.isQObject, true);
        }
        return;
    }

    // ---- 分支 B：线程已死（防御性分支，正常不会走到） ----
    if (!thread->isRunning()) {
        invokeOnClose(obj);
        if (meta.immediateDeleter) meta.immediateDeleter(obj);
        else SafeDelete(obj, meta.isQObject, true);
        delete thread;
        return;
    }

    // ---- 分支 C：线程活着 ----
    if (obj) {
        invokeOnClose(obj);

        // 注意：obj 已经 take 出池，destroyed 回调会因 m_singlePool 不含它而空转
        if (QThread::currentThread() == obj->thread()) {
            delete obj;                          // 极端情况：自己在自己线程调 CloseObj
        } else {
            QMetaObject::invokeMethod(obj, [obj]() { delete obj; },
            Qt::BlockingQueuedConnection);
        }
    }

    thread->quit();
    if (!thread->wait(5000)) {
        logwarn << "线程退出超时，强制终止：" << fullname
                << " | Thread:" << thread->objectName();
        thread->terminate();
        thread->wait(1000);
    }
    delete thread;
}

void *SqzHub::createInternal(const QString &ClassName, CreateMode mode, const QVariantMap &props)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);

    const bool isUi = (mode == CreateMode::Widget || mode == CreateMode::Quick);
    if (isUi && QThread::currentThread() != QCoreApplication::instance()->thread()) {
        logwarn << "禁止子线程操作UI：" << fullname;
        return nullptr;
    }

    void* raw = nullptr;
    ClassMeta meta;

    // ===== 阶段 1：创建锁内 =====
    {
        static QMutex s_createMutex;
        QMutexLocker createLk(&s_createMutex);

        // 检查 1：池中已存在
        {
            void* existing = nullptr;
            {
                QReadLocker locker(&GetFactoryLock());
                auto it = m_singlePool.constFind(fullname);
                if (it != m_singlePool.constEnd()) existing = it.value();
            }
            if (existing) {
                activateObject(existing, mode);
                return existing;
            }
        }

        // 检查 2：类是否注册 + 取 meta
        {
            QReadLocker locker(&GetFactoryLock());
            auto it = m_classTable.constFind(fullname);
            if (it == m_classTable.constEnd()) {
                logwarn << "未注册类：" << fullname;
                return nullptr;
            }
            meta = it.value();
        }

        // 模式与 kind 匹配
        if (!matchMode(meta.kind, mode)) {
            logwarn << "创建模式不匹配：" << fullname
                    << " | kind:" << int(meta.kind) << " | mode:" << int(mode);
            return nullptr;
        }

        // 构造
        raw = meta.create();
        if (!raw) {
            logwarn << "创建对象失败：" << fullname;
            return nullptr;
        }

        // 类型验证
        if (!validateObject(raw, mode)) {
            if (meta.immediateDeleter) meta.immediateDeleter(raw);
            else SafeDelete(raw, meta.isQObject, true);
            logwarn << "类型转换失败：" << fullname;
            return nullptr;
        }

        // 写池 + destroyed 清理
        {
            QWriteLocker locker(&GetFactoryLock());
            m_singlePool.insert(fullname, raw);
            if (meta.isQObject) {
                QObject* obj = static_cast<QObject*>(raw);
                connect(obj, &QObject::destroyed, this, [this, fullname, raw]() {
                    QWriteLocker locker(&GetFactoryLock());
                    if (m_singlePool.value(fullname) == raw)
                        m_singlePool.remove(fullname);
                });
            }
        }
    }

    // ===== 阶段 2：锁外 =====
    if (meta.isQObject) {
        QObject* obj = static_cast<QObject*>(raw);
        ApplyPropsToObject(obj, props);
        dispatchInit(obj, mode);
    }

    activateObject(raw, mode);
    return raw;
}

void SqzHub::ApplyPropsToObject(QObject *obj, const QVariantMap &props)
{
    if(!obj || props.isEmpty()) return;
    //    const QMetaObject* meta = obj->metaObject();
    for(auto it = props.begin();it != props.end();it++){
        const QString& propName = it.key();
        const QVariant& value = it.value();

        obj->setProperty(propName.toUtf8().constData(), value);

        //        int propIdx = meta->indexOfProperty(propName.toUtf8().constData());
        //        if (propIdx < 0)
        //        {
        //            logwarn << "[SqzApp] 属性不存在,作为动态属性设置" << propName
        //                    << " | 对象类:" << meta->className();
        //            obj->setProperty(propName.toUtf8().constData(), value);
        //            continue;
        //        }
    }
}

void SqzHub::SetThreadPrefix(const QString &prefix)
{
    QWriteLocker lk(&s_prefixLock);
    s_prefix = prefix;
}

QString SqzHub::ThreadPrefix()
{
    QReadLocker lk(&s_prefixLock);
    return s_prefix;    // 读锁内拷贝，返回后锁自动释放
}

QString SqzHub::maybeAddThreadPrefix(const QString &className)
{
    // className 已包含 "::" 视为已带前缀，直接返回（避免重复加前缀）
    if (className.contains("::")) return className;

    QReadLocker lk(&s_prefixLock);
    if (s_prefix.isEmpty()) return className;
    return s_prefix + "::" + className;
}

// 注册无参类
void SqzHub::RegisterNoArg(const QString& ClassName,
                           std::function<void*()> Creator,
                           std::function<void(void*)> Deleter,
                           bool isQObject)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);
    QWriteLocker locker(&GetFactoryLock());
    if (m_classTable.contains(fullname)) {
        logwarn << "重复注册类：" << fullname;
        return;
    }
    if (!isQObject && !Deleter) {
        logerror << "非 QObject 类必须提供 Deleter，拒绝注册：" << fullname;
        return;
    }
    ClassMeta meta;
    meta.kind       = ClassMeta::Kind::NoArg;
    meta.creator    = std::move(Creator);
    meta.isQObject  = isQObject;
    fillDefaultDeleters(meta, Deleter);
    m_classTable.insert(fullname, std::move(meta));}

// 注册带参类
void SqzHub::RegisterWithArg(const QString& ClassName, CreatorWithArg Func,
                             bool isQObject,
                             std::function<void(void*)> Deleter)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);
    QWriteLocker locker(&GetFactoryLock());
    if (m_classTable.contains(fullname)) {
        logwarn << "重复注册带参类：" << fullname;
        return;
    }
    if (!isQObject && !Deleter) {
        logerror << "非 QObject 带参类必须提供 Deleter，拒绝注册：" << fullname;
        return;
    }
    ClassMeta meta;
    meta.kind       = ClassMeta::Kind::WithArg;
    meta.argCreator = std::move(Func);
    meta.isQObject  = isQObject;
    fillDefaultDeleters(meta, std::move(Deleter));
    m_classTable.insert(fullname, std::move(meta));
}

void SqzHub::RegisterQuickClass(const QString &ClassName, std::function<void *()> Creator, std::function<void (void *)> Deleter)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);
    QWriteLocker locker(&GetFactoryLock());
    if (m_classTable.contains(fullname)) {
        logwarn << "重复注册 QML 类：" << fullname;
        return;
    }
    ClassMeta meta;
    meta.kind      = ClassMeta::Kind::Quick;
    meta.creator   = std::move(Creator);
    meta.isQObject = true;
    if (Deleter) {
        meta.deleter          = Deleter;
        meta.immediateDeleter = std::move(Deleter);
    } else {
        // Quick 默认立即 delete，避免窗口残留
        meta.deleter          = [](void* p){ delete static_cast<QObject*>(p); };
        meta.immediateDeleter = [](void* p){ delete static_cast<QObject*>(p); };
    }
    m_classTable.insert(fullname, std::move(meta));
}

// 创建窗口单例（主线程专用）
QWidget* SqzHub::CreateWidget(const QString& ClassName, const QVariantMap &props)
{
    return static_cast<QWidget*>(createInternal(ClassName, CreateMode::Widget, props));
}

QObject *SqzHub::CreateQuick(const QString &ClassName, const QVariantMap &props)
{
    return static_cast<QObject*>(createInternal(ClassName, CreateMode::Quick, props));
}

// 创建QObject单例
QObject* SqzHub::CreateObject(const QString& ClassName, const QVariantMap &props)
{
    return static_cast<QObject*>(createInternal(ClassName, CreateMode::Object, props));
}

QObject *SqzHub::GetQuickObject(const QString &ClassName)const
{
    QString fullname = maybeAddThreadPrefix(ClassName);
    QReadLocker locker(&GetFactoryLock());
    if (m_singlePool.contains(fullname)) {
        return static_cast<QObject*>(m_singlePool[fullname]);
    }
    return nullptr;
}


QObject *SqzHub::CreateObjectAsync(const QString &ClassName, const QVariantMap &props)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);

    // 主线程校验（异步创建虽然内部移线程，但对象仍在主线程构造）
    if (QThread::currentThread() != QCoreApplication::instance()->thread()) {
        logwarn << "异步服务必须在主线程创建：" << fullname;
        return nullptr;
    }

    // 1. 已存在则直接返回
    {
        QReadLocker locker(&GetFactoryLock());
        if (m_singlePool.contains(fullname)) {
            return static_cast<QObject*>(m_singlePool[fullname]);
        }
    }

    // 2. 取元数据
    ClassMeta meta;
    {
        QReadLocker locker(&GetFactoryLock());
        auto it = m_classTable.constFind(fullname);
        if (it == m_classTable.constEnd() || it.value().kind != ClassMeta::Kind::NoArg) {
            logwarn << "未注册类（异步）：" << fullname;
            return nullptr;
        }
        meta = it.value();
    }

    // 3. 主线程构造（构造期间对象仍属于主线程，可以在 setter 里访问主线程资源）
    void* raw = meta.creator();
    if (!raw) {
        logwarn << "异步对象创建失败：" << fullname;
        return nullptr;
    }

    QObject* obj = qobject_cast<QObject*>(static_cast<QObject*>(raw));
    if (!obj) {
        if (meta.immediateDeleter) meta.immediateDeleter(raw);
        else SafeDelete(raw, meta.isQObject, true);
        logwarn << "异步服务必须是 QObject：" << fullname;
        return nullptr;
    }

    // 4. 主线程应用属性（避免 setter 跨线程访问其它主线程资源）
    ApplyPropsToObject(obj, props);

    // 5. 创建专属线程并移入
    QThread* thread = new QThread(this);
    thread->setObjectName(QStringLiteral("SqzSvc-") + fullname);

    obj->moveToThread(thread);

    // 6. 启动线程
    thread->start();

    // 7. 入池 + 记录线程
    {
        QWriteLocker locker(&GetFactoryLock());
        if (m_singlePool.contains(fullname)) {
            // 竞态兜底：极端情况下其它线程抢先创建
            thread->quit();
            thread->wait(3000);
            delete thread;
            if (meta.immediateDeleter) meta.immediateDeleter(raw);
            else SafeDelete(raw, meta.isQObject, true);
            return static_cast<QObject*>(m_singlePool[fullname]);
        }
        m_singlePool[fullname]     = obj;
        m_serviceThreads[fullname] = thread;
    }

    // 8. 通知基类自己已异步 + 派发 onInit 到服务线程
    if (auto* svc = qobject_cast<SqzService*>(obj)) {
        svc->setAsync(true);
        QMetaObject::invokeMethod(svc, "onInit", Qt::QueuedConnection);
    }

    // 9. 对象被外部 delete 时，联动清理线程（destroyAllObjects 已显式 quit，会走到这里再 take 为空）
    connect(obj, &QObject::destroyed, this, [this, fullname, obj]() {
        QThread* t = nullptr;
        {
            QWriteLocker locker(&GetFactoryLock());
            if (m_singlePool.value(fullname) == obj)
                m_singlePool.remove(fullname);
            t = m_serviceThreads.take(fullname);
        }
        if (t) {
            if (t->isRunning()) {
                t->quit();
                t->wait(3000);
            }
            t->deleteLater();
        }
    });

    loginfo << "异步服务已启动：" << fullname
            << " | Thread:" << thread->objectName();
    return obj;
}

// 判断对象是否存在
bool SqzHub::IsExist(const QString& ClassName) const
{
    QString fullname = maybeAddThreadPrefix(ClassName);
    QReadLocker locker(&GetFactoryLock());
    return m_singlePool.contains(fullname);
}

void SqzHub::ShowObj(const QString &ClassName)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);

    QReadLocker locker(&GetFactoryLock());
    if(!m_singlePool.contains(fullname)){
        logwarn << "实例不存在"<<fullname;
        return;
    }
    QObject* obj = static_cast<QObject*>(m_singlePool[fullname]);

    if(QThread::currentThread() != QCoreApplication::instance()->thread()){
        logwarn << "禁止子线程操作UI: " <<fullname;
        return;
    }

    if(auto* w = qobject_cast<QWidget*>(obj)){
        w->show();
        w->raise();
        w->activateWindow();
    }else if(auto* q = qobject_cast<SqzQuick*>(obj)){
        if(QQuickWindow* win = q->window()){
            win->show();
            win->raise();
            win->requestActivate();
        }else {
            logwarn << "SqzQuick 窗口无效: "<<fullname;
        }
    }else{
        logwarn << "该类不是窗口视图，无法显示: "<<fullname;
    }
}

void SqzHub::HideObj(const QString &ClassName)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);

    QReadLocker locker(&GetFactoryLock());
    if(!m_singlePool.contains(fullname)){
        logwarn << "实例不存在"<<fullname;
        return;
    }
    QObject* obj = static_cast<QObject*>(m_singlePool[fullname]);

    if(QThread::currentThread() != QCoreApplication::instance()->thread()){
        logwarn << "禁止子线程操作UI: " <<fullname;
        return;
    }

    if(auto* w = qobject_cast<QWidget*>(obj)){
        w->hide();
    }else if(auto* q = qobject_cast<SqzQuick*>(obj)){
        if(QQuickWindow* win = q->window()){
            win->hide();
        }else {
            logwarn << "SqzQuick 窗口无效: "<<fullname;
        }
    }else{
        logwarn << "该类不是窗口视图，无法显示: "<<fullname;
    }
}


// 立即销毁对象
void SqzHub::CloseObj(const QString& ClassName)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);

    ClassMeta meta;
    void* ptr = nullptr;
    QThread* thread = nullptr;
    {
        QWriteLocker locker(&GetFactoryLock());
        if (!m_singlePool.contains(fullname)) return;
        ptr    = m_singlePool.take(fullname);
        meta   = m_classTable.value(fullname);   // ← 直接查，不调 getMetaForClass
        thread = m_serviceThreads.take(fullname);
    }

    QObject* obj = static_cast<QObject*>(ptr);
    destroyAsync(fullname, thread, obj, meta);
}

// 延迟销毁对象
void SqzHub::CloseObjLater(const QString& ClassName)
{
    QString fullname = maybeAddThreadPrefix(ClassName);

    QMetaObject::invokeMethod(this, [=](){ CloseObj(fullname); }, Qt::QueuedConnection);
}

void SqzHub::DeleteTemp(const QString &ClassName, void *ptr)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);
    QReadLocker locker(&GetFactoryLock());
    auto it = m_classTable.constFind(fullname);
    if (it == m_classTable.constEnd()) {
        logwarn << "DeleteTemp：未注册类" << fullname;
        return;
    }
    const ClassMeta& meta = it.value();
    if (meta.immediateDeleter) meta.immediateDeleter(ptr);
    else SafeDelete(ptr, meta.isQObject);
}

// 重置对象（销毁+重建）
void SqzHub::ResetObj(const QString& ClassName)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);

    CreateMode mode = CreateMode::Object;
    {
        QReadLocker locker(&GetFactoryLock());
        auto it = m_singlePool.constFind(fullname);
        if (it == m_singlePool.constEnd()) return;
        QObject* obj = static_cast<QObject*>(it.value());
        if (qobject_cast<SqzQuick*>(obj))       mode = CreateMode::Quick;
        else if (qobject_cast<QWidget*>(obj))   mode = CreateMode::Widget;
        else                                    mode = CreateMode::Object;
    }
    CloseObj(fullname);
    createInternal(fullname, mode);
}

// 创建临时对象（不入池）
void* SqzHub::CreateTemp(const QString& ClassName)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);
    ClassMeta meta;
    {
        QReadLocker locker(&GetFactoryLock());
        auto it = m_classTable.constFind(fullname);
        if (it == m_classTable.constEnd()) return nullptr;
        meta = it.value();
    }
    return meta.creator ? meta.creator() : nullptr;
}

// 安全释放裸指针
void SqzHub::SafeDelete(void* Ptr, bool isQObject, bool immediate)
{
    if (!Ptr) return;
    if (isQObject) {
        QObject* obj = static_cast<QObject*>(Ptr);
        if (immediate) delete obj;
        else           obj->deleteLater();
        return;
    }
    // 非 QObject：必须通过 ClassMeta 的 deleter 释放，此处不应被调用
    Q_ASSERT_X(false, "SqzHub::SafeDelete",
               "non-QObject pointer reached SafeDelete; "
               "it must be released via ClassMeta.deleter");
    logerror << "SafeDelete 收到非 QObject 指针但无 deleter，"
             << "拒绝释放（可能内存泄漏，请检查注册逻辑）";
}


// 判断类是否已注册
bool SqzHub::IsClassReg(const QString& ClassName)
{
    QString fullname = maybeAddThreadPrefix(ClassName);

    QReadLocker locker(&GetFactoryLock());
    return m_classTable.contains(fullname);
}

// 判断实例是否为窗口
bool SqzHub::IsWidgetObj(const QString& ClassName)
{
    QString fullname = maybeAddThreadPrefix(ClassName);

    QReadLocker locker(&GetFactoryLock());
    if (!m_singlePool.contains(fullname)) return false;
    return qobject_cast<QWidget*>(static_cast<QObject*>(m_singlePool[fullname])) != nullptr;
}

// 判断实例是否为QObject
bool SqzHub::IsQObject(const QString& ClassName)
{
    QString fullname = maybeAddThreadPrefix(ClassName);

    QReadLocker locker(&GetFactoryLock());
    if (!m_singlePool.contains(fullname)) return false;
    return qobject_cast<QObject*>(static_cast<QObject*>(m_singlePool[fullname])) != nullptr;
}

// 获取所有实例类名列表
QStringList SqzHub::GetExistClassList()
{
    QReadLocker locker(&GetFactoryLock());
    return m_singlePool.keys();
}

// 获取实例总数
int SqzHub::GetInstanceCount()
{
    QReadLocker locker(&GetFactoryLock());
    return m_singlePool.size();
}

void *SqzHub::GetObject(const QString &ClassName) const
{
    const  QString fullname = maybeAddThreadPrefix(ClassName);
    QReadLocker locker(&GetFactoryLock());
    return m_singlePool.value(fullname,nullptr);
}

// 打印已注册类名
void SqzHub::PrintRegClass()
{
    QReadLocker locker(&GetFactoryLock());
    logdebug << "===== 已注册类列表 =====";
    for (auto it = m_classTable.constBegin(); it != m_classTable.constEnd(); ++it) {
        const char* kindStr = "NoArg";
        if (it.value().kind == ClassMeta::Kind::WithArg) kindStr = "WithArg";
        else if (it.value().kind == ClassMeta::Kind::Quick) kindStr = "Quick";
        logdebug << it.key() << " | Kind:" << kindStr;
    }
}

// 销毁所有单例
void SqzHub::CloseAll()
{
    QHash<QString, void*>    pool;
    QHash<QString, QThread*> threads;
    {
        QWriteLocker locker(&GetFactoryLock());
        if (m_singlePool.isEmpty() && m_serviceThreads.isEmpty())
            return;
        pool.swap(m_singlePool);
        threads.swap(m_serviceThreads);

    }

    // 排序：Service → Widget → Quick
    QStringList keys = pool.keys();
    std::sort(keys.begin(), keys.end(), [&](const QString& a, const QString& b){
        auto rank = [&](const QString& k) {
            QObject* o = static_cast<QObject*>(pool.value(k));
            if (qobject_cast<SqzService*>(o))  return 0;
            if (qobject_cast<SqzWidget*>(o))   return 1;
            if (qobject_cast<SqzQuick*>(o))    return 2;
            return 1;
        };
        int ra = rank(a), rb = rank(b);
        return ra != rb ? ra < rb : a < b;
    });

    for (const QString& fullname : keys) {
        void* p = pool.value(fullname, nullptr);
        if (!p) continue;
        ClassMeta meta = getMetaForClass(fullname);
        QObject* obj = static_cast<QObject*>(p);
        QThread* thread = threads.value(fullname, nullptr);
        destroyAsync(fullname, thread, obj, meta);
    }
}

// 带参创建临时QObject
QObject* SqzHub::CreateObjectByArg(const QString& ClassName, const QVariantList& Args)
{
    const QString fullname = maybeAddThreadPrefix(ClassName);

    ClassMeta meta;
    {
        QReadLocker locker(&GetFactoryLock());
        auto it = m_classTable.constFind(fullname);
        if (it == m_classTable.constEnd() || !it.value().isArg())
            return nullptr;
        meta = it.value();
    }

    void* raw = meta.argCreator(Args);
    QObject* obj = qobject_cast<QObject*>(static_cast<QObject*>(raw));
    if (!obj) {
        if (meta.immediateDeleter) meta.immediateDeleter(raw);
        else logerror << "带参类创建非 QObject 且无 Deleter，拒绝：" << fullname;    }
    return obj;
}

QQmlEngine *SqzHub::qmlEngine()
{
    if (!m_qmlEngine) {
        if (!qApp) {
            logwarn << "No QApplication instance! Cannot create QML engine.";
            return nullptr;
        }
        m_qmlEngine.reset(new QQmlEngine());

        // 引擎级错误处理：QML 加载/运行期错误统一落日志
        connect(m_qmlEngine.get(), &QQmlEngine::warnings,
                this, [](const QList<QQmlError>& warnings) {
            for (const auto& w : warnings)
                logwarn << "[QML]" << w.toString();
        });
    }
    return m_qmlEngine.get();
}


SqzHub::PrefixScope::PrefixScope(const QString &prefix)
{
    QWriteLocker lk(&s_prefixLock);
    m_oldPrefix = s_prefix;
    s_prefix    = prefix;
}

SqzHub::PrefixScope::~PrefixScope()
{
    QWriteLocker lk(&s_prefixLock);
    s_prefix = m_oldPrefix;
}


bool Sqz::SqzHub::findMeta(const QString &fullname, Sqz::ClassMeta &out) const
{
    QReadLocker locker(&GetFactoryLock());
    auto it = m_classTable.constFind(fullname);
    if (it == m_classTable.constEnd()) return false;
    out = it.value();
    return true;
}

bool Sqz::SqzHub::matchMode(Sqz::ClassMeta::Kind kind, Sqz::SqzHub::CreateMode mode)
{
    switch (mode) {
    case CreateMode::Widget: return kind == ClassMeta::Kind::NoArg;
    case CreateMode::Object: return kind == ClassMeta::Kind::NoArg;
    case CreateMode::Quick:  return kind == ClassMeta::Kind::Quick;
    }
    return false;
}

bool Sqz::SqzHub::validateObject(void *raw, Sqz::SqzHub::CreateMode mode)
{
    auto* obj = qobject_cast<QObject*>(static_cast<QObject*>(raw));
    if (!obj) return false;
    switch (mode) {
    case CreateMode::Widget: return qobject_cast<QWidget*>(obj) != nullptr;
    case CreateMode::Object: return true;
    case CreateMode::Quick:  return qobject_cast<SqzQuick*>(obj) != nullptr;
    }
    return false;
}

void Sqz::SqzHub::dispatchInit(QObject *obj, Sqz::SqzHub::CreateMode mode)
{
    if (mode == CreateMode::Quick) {
        if (auto* q = qobject_cast<SqzQuick*>(obj)) q->init();
        return;
    }
    if (auto* v = qobject_cast<SqzWidget*>(obj))       v->onInit();
    else if (auto* s = qobject_cast<SqzService*>(obj)) s->onInit();
}

void Sqz::SqzHub::activateObject(void *raw, Sqz::SqzHub::CreateMode mode)
{
    if (!raw) return;
    switch (mode) {
    case CreateMode::Widget: {
        auto* w = static_cast<QWidget*>(raw);
        w->show(); w->raise(); w->activateWindow();
        break;
    }
    case CreateMode::Quick: {
        auto* q = qobject_cast<SqzQuick*>(static_cast<QObject*>(raw));
        if (q && q->window()) {
            q->window()->show();
            q->window()->raise();
            q->window()->requestActivate();
        }
        break;
    }
    case CreateMode::Object:
        break;
    }
}

}
