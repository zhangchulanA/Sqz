// SqzMainWindow.cpp
#include "SqzMainWindow.h"
#include "SqzViewOps.h"   // 视图操作统一实现（与 SqzWidget 共享同一份转发逻辑）
namespace Sqz {
SqzMainWindow::SqzMainWindow(QWidget *parent) : QMainWindow(parent) {

}
SqzMainWindow::~SqzMainWindow() {}

// ---------- 通用单例操作（转发至 SqzViewOps 统一实现） ----------
void SqzMainWindow::OpenView(const QString& className)             { SqzViewOps::OpenView(className); }
void SqzMainWindow::CloseView(const QString& className)           { SqzViewOps::CloseView(className); }
void SqzMainWindow::ShowView(const QString &className)              { SqzViewOps::ShowView(className); }
void SqzMainWindow::HideView(const QString &className)              { SqzViewOps::HideView(className); }
void SqzMainWindow::CloseViewLater(const QString& className)      { SqzViewOps::CloseViewLater(className); }
void SqzMainWindow::RestartView(const QString& className)         { SqzViewOps::RestartView(className); }
bool SqzMainWindow::HasView(const QString& className) const       { return SqzViewOps::HasView(className); }

void SqzMainWindow::OpenService(const QString& className) {
    SqzApp->OpenService(className);
}

void SqzMainWindow::CloseService(const QString& className) {
    SqzApp->CloseService(className);
}

void SqzMainWindow::CloseServiceLater(const QString& className) {
    SqzApp->CloseServiceLater(className);
}

void SqzMainWindow::RestartService(const QString& className) {
    SqzApp->RestartService(className);
}

bool SqzMainWindow::HasService(const QString& className) const {
    return  SqzApp->HasObject(className);
}


}

