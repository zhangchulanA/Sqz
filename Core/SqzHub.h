// SqzHub.h
#ifndef SqzHub_H
#define SqzHub_H

#include <functional>
#include <QVariantList>
#include <QWidget>
#include <QWriteLocker>     // 同上

#include <QQmlApplicationEngine>
#include <memory>
#include <QQmlEngine>
#include <QtQuick/QQuickView>
#include <QThread>
#include "SqzGlobal.h"

namespace Sqz {

//全局读写锁（线程安全，避免静态初始化顺序问题
inline QReadWriteLock& GetFactoryLock()
{
    static QReadWriteLock factoryLock;
    return factoryLock;
}

//带参构造函数类型：接收 QVariantList 参数
using CreatorWithArg = std::function<void*(const QVariantList& args)>;

//类元数据：存储创建/销毁函数及类型信息
struct SQZ_FRAMEWORK_API ClassMeta
{
    enum class Kind { NoArg, WithArg, Quick};
    Kind kind = Kind::NoArg;
    std::function<void*()>                creator;           // NoArg / Quick 用
    CreatorWithArg                        argCreator;        // WithArg 用
    std::function<void(void*)>            deleter;           // 延迟销毁（deleteLater）
    std::function<void(void*)>            immediateDeleter;  // 立即销毁（delete）
    bool isQObject = true;
    bool isQuick() const   { return kind == Kind::Quick; }
    bool isArg()   const   { return kind == Kind::WithArg; }
    // 统一入口：无参/带参都能创建一个裸指针
    void* create(const QVariantList& args = {}) const {
        if (isArg()) return argCreator ? argCreator(args) : nullptr;
        return creator ? creator() : nullptr;
    }
};

/**
 * @brief 通用单例工厂，通过类名字符串创建/管理 QWidget、QObject、QML 对象。
 *        支持线程前缀隔离，读写锁保证线程安全。
 */
class SQZ_FRAMEWORK_API SqzHub : public QObject
{
    Q_OBJECT
public:
    friend class SqzQuick;
    explicit SqzHub(QObject *parent = nullptr);
    ~SqzHub();
public:
    class PrefixScope {
    public:
        explicit PrefixScope(const QString& prefix);
        ~PrefixScope();
    private:
        QString m_oldPrefix;
    };

    static void SetThreadPrefix(const QString& prefix);
    static QString ThreadPrefix();

private:
    static QString          s_prefix;       // 全局前缀
    static QReadWriteLock   s_prefixLock;   // 保护 s_prefix
    static QString maybeAddThreadPrefix(const QString& className);

public:
    // =============================== 注册接口 =====================================
    //注册无参构造类
    void RegisterNoArg(const QString& ClassName,
                       std::function<void*()> Creator,
                       std::function<void(void*)> Deleter = nullptr,
                       bool isQObject = false);

    //注册带参构造类（接收 QVariantList）
    //isQObject 标记是否为 QObject 派生（决定销毁方式 deleteLater/delete）
    //Deleter 自定义销毁函数，为空时按 isQObject 自动选择默认销毁器
    void RegisterWithArg(const QString& ClassName, CreatorWithArg Func,
                         bool isQObject = true,
                         std::function<void(void*)> Deleter = nullptr);

    //注册 QML/Quick 类（无参构造）
    void RegisterQuickClass(const QString& ClassName,
                            std::function<void*()> Creator,
                            std::function<void(void*)> Deleter = nullptr);

    // =============================== 核心创建 ===================================

    //创建/获取 QWidget 单例（主线程）
    QWidget* CreateWidget(const QString& ClassName,const QVariantMap& props = {});

    // 创建/获取 QML Quick 窗口单例（主线程）
    QObject* CreateQuick(const QString& ClassName, const QVariantMap& props = {});

    //创建/获取 QObject 单例
    QObject* CreateObject(const QString& ClassName,const QVariantMap& props = {});

    //创建异步对象
    QObject* CreateObjectAsync(const QString& ClassName, const QVariantMap& props);

    // ================================= 生命周期管理 =================================

    //判断单例是否已存在
    bool IsExist(const QString& ClassName) const;

    //显示单例
    void ShowObj(const QString& ClassName);

    //隐藏单例
    void HideObj(const QString& ClassName);

    //立即销毁单例
    void CloseObj(const QString& ClassName);

    //延迟销毁单例（下一事件循环）
    void CloseObjLater(const QString& ClassName);

    //删除临时对象（不入池）
    void DeleteTemp(const QString& ClassName, void* ptr);

    //重置单例（销毁后重建）
    void ResetObj(const QString& ClassName);

    //创建临时对象（不入池，需手动释放）
    void* CreateTemp(const QString& ClassName);

    //============================== 工具 =================================

    //检查类是否已注册
    bool IsClassReg(const QString& ClassName);

    //判断实例是否为 QWidget
    bool IsWidgetObj(const QString& ClassName);

    //判断实例是否为 QObject
    bool IsQObject(const QString& ClassName);

    //获取所有已创建实例的类名列表
    QStringList GetExistClassList();

    //获取当前实例总数
    int GetInstanceCount();

    //通过类名获取已创建的单例对象
    void* GetObject(const QString& ClassName) const;

    //带类型转换的便捷版本（T必须是QObject派生
    template<typename T>
    T* GetObjectAs(const QString& ClassName) const{
        static_assert (std::is_base_of_v<QObject,T>,
                "GetObjectAs<T>: T必须是 QObject 派生类");
        return qobject_cast<T*>(static_cast<QObject*>(GetObject(ClassName)));
    };

    // ========================= 批量操作 =========================

    //打印所有已注册类名（调试）
    void PrintRegClass();

    //销毁所有单例
    void CloseAll();

    //创建带参临时 QObject
    QObject* CreateObjectByArg(const QString& ClassName, const QVariantList& Args);

    //获取 QML 引擎指针
    QQmlEngine* qmlEngine();

private:

    //统一创建入口
    enum class CreateMode { Widget, Object, Quick };
    //安全释放裸指针（静态）
    static void SafeDelete(void* Ptr, bool isQObject = false, bool immediate = false);

    //内部创建核心函数
    void* createInternal(const QString& ClassName,CreateMode mode,const QVariantMap& props={});

    //辅助函数 给对象应用属性
    static void ApplyPropsToObject(QObject* obj,const QVariantMap& props);

    //获取 Quick 对象指针（内部）
    QObject* GetQuickObject(const QString& ClassName) const;

    //获取类的元数据
    ClassMeta getMetaForClass(const QString& fullname) const;

    bool IsAsyncService(const QString& ClassName) const;
    // 安全派发 onClose：同线程直接调，跨线程用 BlockingQueuedConnection
    void invokeOnClose(QObject* obj);
    // 统一的异步对象销毁：onClose 派发 + 对象回收 + 线程回收
    void destroyAsync(const QString& fullname,QThread* thread, QObject* obj,const ClassMeta& meta);

    //查表辅助
    bool findMeta(const QString& fullname, ClassMeta& out) const;

    //抽出的辅助
    static bool matchMode(ClassMeta::Kind kind, CreateMode mode);
    static bool validateObject(void* raw, CreateMode mode);
    void dispatchInit(QObject* obj, CreateMode mode);
    void activateObject(void* raw, CreateMode mode);

private:
    std::unique_ptr<QQmlEngine> m_qmlEngine;
    QHash<QString, void*>       m_singlePool;           // 单例对象池
    QHash<QString, ClassMeta>   m_classTable;           // 唯一注册表
    QHash<QString, QThread*>    m_serviceThreads;       // 每个类的异步线程
};

}
#endif // SqzHub_H
