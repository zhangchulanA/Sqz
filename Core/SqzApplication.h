#ifndef SQZAPPLICATION_H
#define SQZAPPLICATION_H

#include <QObject>
#include <QEventLoop>
#include <QJsonDocument>
#include <QFile>
#include <QTimer>
#include <memory>
#include <QApplication>
#include <QSet>
#include "SqzGlobal.h"
#include "SqzHub.h"
#include "SqzBus.h"
#include "SqzState.h"
#include "Logger.h"

class QEvent;

//APP_PRO_VERSION

namespace Sqz
{
struct SQZ_FRAMEWORK_API AppConfig
{
    QString AppName;
    QString Version;

    struct ServiceItem
    {
        QString ClassName;
        bool AutoStart = false;
        int  StartOrder = 99;
        bool Async = false;
        QVariantMap Props;
    };
    QList<ServiceItem> ServiceList;

    enum class ViewType { Widget, Quick };   // ← 新增枚举

    struct ViewItem
    {
        ViewType    Type = ViewType::Widget;   // ← 替换 QString ViewType
        QString     ClassName;
        bool        IsMain = false;
        bool        AutoStart = true;
        QVariantMap Props;

        // 兼容旧 API：仍能拿到字符串形式（日志/序列化用）
        QString viewTypeName() const {
            return Type == ViewType::Quick ? QStringLiteral("SqzQuick")
                                           : QStringLiteral("SqzWidget");
        }
    };
    QList<ViewItem> ViewList;
};

class SQZ_FRAMEWORK_API SqzApplication : public QObject
{
    Q_OBJECT
public:
    // 构造接管程序入口参数，自动创建Core/Gui底层App
    explicit SqzApplication();
    ~SqzApplication() override;

    static SqzApplication* instance();
    // 完整初始化流程：加载配置→注册类→启动组件
    bool Init();

    // 触发延迟安全退出
    void QuitApp();

    //打印全部已注册类
    void LogRegClass();

    // 辅助函数：获取视图类型
    QString getViewType(const QString& className) const;

    // 提供访问 Hub 的接口
    SqzHub& hub() { return m_hub; }
public:
    //打开视图（不存在则创建，存在则激活）
    void OpenView(const QString& className);

    //关闭视图（立即销毁）
    void CloseView(const QString& className);

    //延迟关闭视图（下一事件循环安全销毁）
    void CloseViewLater(const QString& className);

    //重启视图（关闭后重新打开）
    void RestartView(const QString& className);

    //显示视图
    void ShowView(const QString& className);

    //显示视图
    void HideView(const QString& className);

    // ========== 通用单例操作（与 SqzView 同名但后缀为 Service） ==========

    //打开服务（不存在则创建，存在则激活）
    void OpenService(const QString& className);

    //关闭服务（立即销毁）
    void CloseService(const QString& className);

    //延迟关闭服务（下一事件循环安全销毁，推荐使用）
    void CloseServiceLater(const QString& className);

    //重启服务（关闭后重新打开）
    void RestartService(const QString& className);

    //带类型转换的便捷版本（T必须是QObject派生
    template<typename T>
    T* GetObjectAs(const QString& ClassName) const{
        static_assert (std::is_base_of_v<QObject,T>,
                        "GetObjectAs<T>: T必须是 QObject 派生类");
        return qobject_cast<T*>(static_cast<QObject*>(GetObject(ClassName)));
    };

    //检查对象是否存在
    bool HasObject(const QString& className) const;

    //=====================临时对象操作=====================

    //带类型转换的临时对象创建 （T必须是 QObject派生）
    template<typename T>
    T* CreateTempAs(const QString& className){
        static_assert (std::is_base_of_v<QObject,T>,"CreateTempAs<T>: T必须是 QObject 派生类");
        return qobject_cast<T*>(static_cast<QObject*>(CreateTemp(className)));
    }

    template<typename T>
    void DeleteTempAs(const QString& className,T* ptr){
        static_assert (std::is_base_of_v<QObject,T>,"DeleteTempAs<T>: T必须是 QObject 派生类");
        DeleteTemp(className,static_cast<void*>(ptr));
    }

private:
    // 读取本地 AppConfig.json
    bool LoadConfig();

    // 新增：解析拆分
    bool parseAppMeta(const QJsonObject& root);
    bool parseServices(const QJsonObject& root);
    bool parseViews(const QJsonObject& root);
    bool validateMainView();
    void dumpConfig() const;

    // 解析Json文档到配置结构体
    bool ParseJson(const QJsonDocument &doc);

    // 批量把全局注册类灌入SqzHub工厂
    bool BatchRegisterClass();

    // 创建全部后台服务
    void CreateServices();

    // 统一创建Widget/Quick所有视图
    void CreateViews();

    //通过类名获取已创建的单例对象
    void* GetObject(const QString& ClassName) const;

    //创建临时对象（不入池，辅助函数）
    void* CreateTemp(const QString& className);

    //销毁临时对象
    void DeleteTemp(const QString& className,void* ptr);

private slots:
    // 主窗口关闭触发退出流程
    void OnMainWindowClose();

private:

    AppConfig m_Cfg;

    bool m_InitFailed = false;   //主窗口创建失败标志，Init 中检查后返回 false 中止启动

    static SqzApplication* m_s_instance;

    SqzHub m_hub;

    std::atomic<bool> m_quitting{false};
};
#define SqzApp SqzApplication::instance()

}
#endif
