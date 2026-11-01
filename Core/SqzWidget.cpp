// SqzWidget.cpp
#include "SqzWidget.h"
#include "SqzViewOps.h"   // 视图操作统一实现（消除与 SqzMainWindow 的逐行重复）
#include "SqzApplication.h"

namespace Sqz {
SqzWidget::SqzWidget(QWidget* parent) : QWidget(parent) {

}
SqzWidget::~SqzWidget() {}

// ---------- 通用单例操作（转发至 SqzViewOps 统一实现） ----------
void SqzWidget::OpenView(const QString& className)             { SqzViewOps::OpenView(className); }
void SqzWidget::CloseView(const QString& className)           { SqzViewOps::CloseView(className); }
void SqzWidget::ShowView(const QString &className)              { SqzViewOps::ShowView(className); }
void SqzWidget::HideView(const QString &className)              { SqzViewOps::HideView(className); }
void SqzWidget::CloseViewLater(const QString& className)      { SqzViewOps::CloseViewLater(className); }
void SqzWidget::RestartView(const QString& className)         { SqzViewOps::RestartView(className); }
bool SqzWidget::HasView(const QString& className) const        { return SqzViewOps::HasView(className); }


void SqzWidget::OpenService(const QString& className) {
    SqzApp->OpenService(className);
}

void SqzWidget::CloseService(const QString& className) {
    SqzApp->CloseService(className);
}

void SqzWidget::CloseServiceLater(const QString& className) {
    SqzApp->CloseServiceLater(className);
}

void SqzWidget::RestartService(const QString& className) {
    SqzApp->RestartService(className);
}

bool SqzWidget::HasService(const QString& className) const {
    return  SqzApp->HasObject(className);
}


}
